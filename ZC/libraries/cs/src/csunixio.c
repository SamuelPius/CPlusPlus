/* CSUNIXIO.C - Unix I/O support routines. */

#define SIGNALS_NORMALLY_BLOCKED

#if defined(__linux__)

//#define _BSD_SOURCE
//#define _POSIX_C_SOURCE 200112L
//#define _XOPEN_SOURCE 600
#include <sys/select.h>
#endif

#include "cs.h"
#include "csintrnl.h"
#include "csdib.h"

#define CompId CS

#include <unistd.h>
#include <errno.h>
#if defined(SYSV_IPC)
#include <sys/ipc.h>
#endif
#include <signal.h>

#if defined(__QNX4__)
#define _POSIX_SOURCE 1
#include <sys/dev.h>
#include <sys/proxy.h>
#include <sys/kernel.h>
#include <sys/io_msg.h>
#include <sys/fd.h>
#include <ctype.h>
#endif /* QNX */

#include <sys/wait.h>           /* waitpid() */

#if defined(__linux__)
#include <sys/stat.h>
#include <ctype.h>
#include <string.h>
#include <termios.h>
#endif
/*
 * TCP/IP sockets include files.
 */
#if defined(__QNX4__)
#include <ioctl.h>

static BOOLEAN bCSUSingleEventDispatch = FALSE ;

#else
#include <sys/ioctl.h>
#endif
#include <netinet/in.h>
#include <netdb.h>
#include <sys/socket.h>

#if defined(__QNX4__) || defined(__linux__)
#include <arpa/inet.h>
#endif

#define INVALID_SOCKET  (-1)
#define NetError errno
#define CSU_PIPE_BUFFER_SIZE 4096
#define CSU_MIN_IOBUFFER_SIZE 128

static CSU_EVENT_MSG ResolveEvent ;
static int iDebugLevel = 0 ;
#define CSUDBG_1        1
#define CSUDBG_2        2
#define CSUDBG_COMMENTS 4
#define CSUDBG_RESOLVE  8
#define CSUDBG_DBG      16
#define CSUDBG_TIMERS   32

#define EINTR_CHECK(_syscall)   \
    while ((_syscall) == -1) {  \
        if (errno == EINTR)  {  \
            continue ;          \
        }                       \
        break ;                 \
    }                           \

#if defined(__linux__)

extern CS_CVT *pCsCvt ;
sigset_t SigAllSet ;      /* for use with pselect to enable all signals */

/*
 * on Linux with the "arcsio.c" DIO driver, everything in /dev/dio/ is
 * actually a link to /dev/arcsio.  in order to do the appropriate thing
 * with CSIOCTL_IMMEDIATE, we need to know if a given handle is open to
 * a DIO device.  the way we test this is to get the major/minor device
 * numbers of /dev/arcsio and compare them with the major/minor device
 * numbers of a newly opened device.  if they match, then the newly opened
 * device is a DIO device.
 */
#define LINUX_DIO_DEVNAME  "/dev/arcsio"

static unsigned long
ulCSUGetRdev(
    char *sName
){
    struct stat st ;

    memset(&st,0,sizeof st) ;
    while (stat(sName,&st) == -1)  {
        if (errno == EINTR)  {
            continue ;
        }
        CS_CLPRINTF("stat on %s errno %lu\n",sName,(long)errno) ;
        return(0) ;
    }
    if (S_ISCHR(st.st_mode))  {
        return((unsigned long)st.st_rdev) ;
    }
    return(0) ;
}

static BOOLEAN
bCSUIsDioDevice(
    char *sName
){
    if (pCsCvt->ulDioRdev == 0)  {
        pCsCvt->ulDioRdev = ulCSUGetRdev(LINUX_DIO_DEVNAME) ;
        if (pCsCvt->ulDioRdev == 0)  {
            return(FALSE) ;
        }
    }
    return(ulCSUGetRdev(sName) == pCsCvt->ulDioRdev) ;
}

#endif  /* defined(__linux__) */


void
vCsUnixNonBlockingTCPOpenDone(
    IO_CONTROL  *pIoControl,
    RETCODE     rc
) ;
/*
 * forward references.
 */
static void vCsUnixRead(IO_CONTROL *) ;
static void vCsUnixWrite(IO_CONTROL *) ;
static RETCODE rCsUnixReadResolvePipe(void) ;

/*
 * requirements:
 * 
 * in order to understand the code presented here, you must be familiar with
 * SYSV IPC semaphores, signals, select(), and non-blocking I/O concepts.
 * if you are not familiar with these, there are a number of fine textbooks
 * which discuss them in great detail, and now would be a good time to go
 * read them.  additionally, for QNX, the manuals are quite fine, and you
 * need to understand the concept of proxys, and the following entities:
 *
 *      dev_read(), dev_arm(), Receive(), Trigger(), SIGIO,
 *      ioctl(f,SIOCSPGRP...)
 * 
 * this file contains the primitives required to implement the CS-style I/O
 * paradigm on a Unix system.  there are several capabilities which must be
 * provided by the system in order for this package to function properly:
 *
 * 1)  the select() system call
 *     select() is used to provide the primary means of blocking the task
 *     in response to a call to rCsWaitEvents().  the select masks are
 *     manipulated through calls to routines in this package.
 * 
 * 2)  POSIX.1 signals
 *     signals are used primarily by the message handler as a mechanism for
 *     waking up task(s) to which a message has been delivered.  specifically
 *     we want the SIGUSR1 signal that is mentioned in P1003.1a.
 *
 * 3)  Non-blocking I/O (O_NONBLOCK)
 *     All I/O to devices (as opposed to disk files) is done in a non-blocking
 *     mode.  the general tack is to perform the I/O requests non-blocking and
 *     to use select() to determine when data is available for reading, or
 *     when previously written data has been transmitted.
 *
 * 4)  SIGIO - raised whenever a socket is read-ready or write-ready.  used
 *     for QNX sockets (presently).  when the QNX people get their shit
 *     together and INTEGRATE their TCP/IP implementation with their own
 *     operating system, we'll have proxy delivery in place of the
 *     impoverished SIGIO.  when we get a SIGIO, we set a flag that tells
 *     us to use select() next time we hit WaitEvents - testing for
 *     read/write readiness on our open sockets.
 *
 * 5)  Any other system-specific adjuncts to the above routines.
 * 
 * The goal is to faithfully emulate VMS-style I/O functionality as it is
 * used in ARCS.  the basic concepts of blocking and non-blocking device I/O,
 * timers, and event flags are preserved intact.  further, the record
 * oriented nature of socket I/O is preserved (by default), like DECnet
 * sockets do.
 * 
 * and now for the strategy.
 * 
 * When the waitevents function is called, we have the following information
 * available:
 * 
 *   event wait mask (bit set for each event of interest)
 *   event bit mask (one bit corresponding to each event)
 *   read, write file descriptor masks for select ("except" masks are not used)
 *   per-CS_FILE I/O structures (containing read/write handler info)
 * 
 * the actions are:
 * 
 *   forever
 *       if any of the requested events are set, exitforever
 *       do the select() (the masks are already set up)
 *       if select() returns a value > 0 (some file(s) are read/write ready)
 *           for each file descriptor
 *               if read-ready is set, call read handler
 *               if write-ready is set, call write handler
 *           endfor
 *       endif
 *   endforever
 *
 * more about read and write handlers:
 * 
 *   read and write handlers are called in response to the detection (via
 *   select()) of a read-ready or write-ready condition on a particular file
 *   descriptor (ie, device).  the basic notion is that of a "mini device
 *   driver" encapsulated within CS, fed from (read) or feeding to (write)
 *   the hardware devices via the use of the read() and write() system calls.
 *
 * ------------------     QNX       -----------------------
 * 
 *  for QNX, we use a truly event-driven approach.  QNX provides the ability
 *  to trigger an event for read-ready, write completion, and timer
 *  expiration.  these events take the form of messages delivered to the QNX
 *  message input queue of the process.  the messages are demultiplexed
 *  and an action routine associated with each event type is called.
 *  unfortunately this does not hold for sockets.  for sockets we enable SIGIO
 *  and have a SIGIO handler which generates the event-based message we'd have
 *  expected.  the action routine associated with this event uses select() to
 *  test sockets for readiness, and calls the appropriate read/write handlers.
 */

extern CS_CVT *pCsCvt ;

#if defined(ARCS_POSIX_1) || defined(__QNX4__)

void
vCsUnixSetSignals(
    BOOLEAN bState                  /* FALSE - block, TRUE unblock */
) {
/*
 * this function blocks or unblocks the reception of signals for the process.
 * all signals used in this package are blocked or unblocked by this routine.
 */
    sigset_t Set ;
    
    sigemptyset(&Set) ;             /* signal set containing no signals */
    sigaddset(&Set,SIGIO) ;         /* block SIGIO */
#if defined(MH_NOTIFY_SIGNAL)
    sigaddset(&Set,MH_NOTIFY_SIGNAL) ;
#endif
    while (sigprocmask((bState ? SIG_UNBLOCK : SIG_BLOCK),&Set,NULL) == -1)  {
        if (errno == EINTR)  {
            continue ;
        }
        perror("cs sigprocmask") ;
        exit(10) ;
    }
}

#endif

#if defined(__QNX4__)
/*
 * for QNX, SigIoEvent is the PID of a proxy which is conditionally triggered
 * (based on bSigIoTrigger) whenever the SIGIO handler is called.  the
 * logic is to avoid unnecessary queueing of redundant proxies.  redundant
 * proxies would be those queued between the time the first trigger was done,
 * and when the message was actually processed.  whenever we process a
 * SigIoEvent, we set the flag TRUE again.
 */
static pid_t SigIoEvent ;       /* proxy triggered when SIGIO is delivered */
static BOOLEAN bSigIoTrigger = TRUE ;   /* TRUE when trigger is needed */

static void
vSigIoHandler(
    int     SigNum
){
    int iTemp;

    iTemp = SigNum;             /* Quiet the Compiler Warnings */

    if (bSigIoTrigger)  {
if (iDebugLevel & CSUDBG_1)  {
        write(fileno(stderr),"\n**SIGIO**\n",11) ;
}
        while (Trigger(SigIoEvent) == -1)  {
            if (errno == EINTR)  {
                continue ;
            }
            break ;
        }
        bSigIoTrigger = FALSE ;
    }
}

#else   /* !QNX */

static struct timeval GSelTimeout ;

static void
vCsUnixAbortEventWait(
    void
){
    GSelTimeout.tv_sec = 0 ;
    GSelTimeout.tv_usec = 0 ;
}

void
vCsUnixQueueWaitAction(
    CS_ACTION *pAction,
    void (*vRoutine)(void *),
    void *pvParam
) {
/*
 * insert the specified action at the tail of the wait action queue.  this
 * function is intended to be used only by signal handlers, so it is not
 * interlocked (removal from the queue IS).  it is used to queue an action
 * which is to be performed the next time vCsUnixWaitEvents() is called.
 */
    if (!pAction->bPending)   {              /* if not already pending */
        pAction->vRoutine = vRoutine ;       /* store routine pointer */
        pAction->pvParam = pvParam ;         /*  and parameter */
        pAction->bPending = TRUE ;           /* mark entry as pending */
        Q_INSERT_FIFO_TAIL(&pCsCvt->WaitActions,pAction) ;
    }
    vCsUnixAbortEventWait() ;
}

#endif  /* defined(__QNX4__) */

static void
vCsUnixDoSelect(
    struct timeval *pTimeout
){
/*
 * this routine uses select() to determine which files on the select list
 * have pending read/write ready conditions.  for each such condition, the
 * appropriate handler is called.
 */
    IO_CONTROL *pIoControl ;
    SELECT_MASKS SelectMasks ;
    int n ;

    SelectMasks = pCsCvt->SelectMasks ;   /* copy select masks */
/*
 * under QNX, select(0,x,x,x,&Timeout == {0,0}) causes a SIGSEGV!  so don't
 * make the call if MaxDevFd is < 0.  That will be the case whenever we
 * don't have any open files, but we are processing a queued SIGIO.  this
 * can happen when the only open socket is closed between the time the SIGIO
 * handler did the Trigger() call, and when we actually processed the
 * message that the Trigger() queued.
 */
    if (pCsCvt->MaxDevFd >= 0)  {
if (iDebugLevel & CSUDBG_COMMENTS)  {
        CS_CLPRINTF("select(%d,%08lX,%08lX)\n",pCsCvt->MaxDevFd+1,
        *((unsigned long *)&SelectMasks.Mask[CS_UIO_HANDLER_READ].FdSet),
        *((unsigned long *)&SelectMasks.Mask[CS_UIO_HANDLER_WRITE].FdSet)) ;
}
#if !defined(USE_PSELECT)
        while ((n = select(pCsCvt->MaxDevFd+1,
            &SelectMasks.Mask[CS_UIO_HANDLER_READ].FdSet,
            &SelectMasks.Mask[CS_UIO_HANDLER_WRITE].FdSet,
            (fd_set *)NULL,pTimeout
#else
        /*
         * hack.  only on QNX can pTimeout be non-NULL - so don't bother converting
         * to a timespec conditionally.
         */
        while ((n = pselect(pCsCvt->MaxDevFd+1,
            &SelectMasks.Mask[CS_UIO_HANDLER_READ].FdSet,
            &SelectMasks.Mask[CS_UIO_HANDLER_WRITE].FdSet,
            (fd_set *)NULL,NULL,&SigAllSet
#endif
            )) == -1)  {
#if defined(__QNX4__)
            if (errno == EINTR)  {
                continue ;
            }
            CS_LPRINTF("select() error %d\n",errno) ;
            exit(99) ;
#else
            if (errno != EINTR)  {
                CS_LPRINTF("select() error %d\n",errno) ;
                exit(99) ;
            }
            break ;
#endif
        }
    }
    else  {
        n = 0 ;
    }
if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"select returns %d\n",n) ;
}
    if (n > 0)   {
        for (pIoControl = pCsCvt->pSelectList ; pIoControl != NULL ;
            pIoControl=pIoControl->pLowNextFile) {
if (iDebugLevel & CSUDBG_COMMENTS)  {
        CS_CLPRINTF("fd %d rhand %p whand %p\n",
            pIoControl->Fd,
            _IOBUF[CS_UIO_HANDLER_READ].ppIoHandler,
            _IOBUF[CS_UIO_HANDLER_WRITE].ppIoHandler) ;
}
            /*
             * do not test for a ready condition on a file that does not
             * have an I/O handler associated with that condition.  this
             * is important for a duplicated file handle where more than
             * one I/O control block points to the same device.
             */
            if ((_IOBUF[CS_UIO_HANDLER_READ].ppIoHandler != NULL) &&
                FD_ISSET(pIoControl->Fd,
                &SelectMasks.Mask[CS_UIO_HANDLER_READ].FdSet))   {
                (*_IOBUF[CS_UIO_HANDLER_READ].ppIoHandler)(pIoControl) ;
            }
            if ((_IOBUF[CS_UIO_HANDLER_WRITE].ppIoHandler != NULL) &&
                FD_ISSET(pIoControl->Fd,
                &SelectMasks.Mask[CS_UIO_HANDLER_WRITE].FdSet))   {
                (*_IOBUF[CS_UIO_HANDLER_WRITE].ppIoHandler)(pIoControl) ;
            }
        }
    }
}

#if defined(__QNX4__)

void
vCsUnixWaitEvents(
    __CS_EVENT_T *EventMask
) {
/*
 * for QNX, loop reading messages from the task receive queue, and demux to
 * registered handlers.  exit the loop as soon as an event of interest is
 * set.  note - we allow for the non-optimal situation where one of the
 * events specified is always set.  we still continue to receive messages
 * each time we are called, so that at least we can set OTHER events.
 */
    pid_t pid ;
    CSU_EVENT_MSG Msg ;
    int i ;
        
if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"Wait Events mask %08lX %08lX\n",
        EventMask[0],EventMask[1]) ;
}

    vCsUnixSetSignals(TRUE) ;       /* enable signals */
    /*
     * this loop only trips once unless we need to restart the Creceive
     * due to a signal.
     */
    do  {

if (iDebugLevel & CSUDBG_1)  {
        fprintf(stderr,"Wait Events flags %08lX %08lX\n",
            pCsCvt->EventFlags[0],pCsCvt->EventFlags[1]) ;
}

        pid = Creceive((pid_t)0,&Msg,sizeof Msg) ;

if (iDebugLevel & CSUDBG_2)  {
        fprintf(stderr,"Creceive status %d errno %d\n",pid,errno) ;
}

        if (pid == (pid_t)(-1))  {  /* some sort of problem */
            if (errno == ENOMSG)  { /* no more messages - this is cool */
                break ;
            }
            else if (errno == EINTR)  { /* interrupted system call */
                continue ;
            }
            goto fatal_receive ;
        }
        if (Msg.Id < pCsCvt->uwNumEvents)   {   /* id in range */

if (iDebugLevel & CSUDBG_2)  {
            fprintf(stderr,"%lu: got msg id %u\n",(long)getpid(),
                Msg.Id) ;
}
            if (pCsCvt->Event[Msg.Id].vHandler != NULL)  {
                (*pCsCvt->Event[Msg.Id].vHandler)(&pid,&Msg) ;  /* dispatch */
            }
            else  {
                CS_LPRINTF("No handler for msg id %u from pid %lu\n",
                    Msg.Id,pid) ;
            }
        }
        else   {
            CS_LPRINTF("Invalid msg id %u from pid %lu\n",Msg.Id,pid) ;
        }
    } while (!bCSUSingleEventDispatch) ;

    for (;;)  {
        /*
         * if any of the requested events are set, then bail out.
         */
if (iDebugLevel & CSUDBG_1)  {
        fprintf(stderr,"Wait Events flags %08lX %08lX\n",
            pCsCvt->EventFlags[0],pCsCvt->EventFlags[1]) ;
        fprintf(stderr,"Wait Events mask %08lX %08lX\n",
            EventMask[0],EventMask[1]) ;
}

        for (i=0 ; i<__CS_NEVA ; i++)  {
            if (pCsCvt->EventFlags[i] & EventMask[i])  {
                break ;
            }
        }
        if (i < __CS_NEVA)  {          /* wait is satisfied */
            break ;
        }


if (iDebugLevel & CSUDBG_1)  {
        fprintf(stderr,"Doing Receive()\n") ;
}

        pid = Receive((pid_t)0,&Msg,sizeof Msg) ;  /* await message */

if (iDebugLevel & CSUDBG_2)  {
        fprintf(stderr,"Receive status %d\n",pid) ;
}

        if (pid == (pid_t)(-1))  {      /* something went wrong */
            if (errno == EINTR)  {      /* if it was a signal */
                continue ;              /* keep on going */
            }

fatal_receive: ;
            CS_LPRINTF("Receive() errno = %d - ABORTING!\n",errno) ;
            exit(10) ;
        }
        else if (Msg.Id < pCsCvt->uwNumEvents)   {   /* id in range */

if (iDebugLevel & CSUDBG_2)  {
                fprintf(stderr,"%lu: got msg id %u\n",(long)getpid(),
                    Msg.Id) ;
}
            if (pCsCvt->Event[Msg.Id].vHandler != NULL)  {
                (*pCsCvt->Event[Msg.Id].vHandler)(&pid,&Msg) ;  /* dispatch */
            }
            else  {
                CS_LPRINTF("No handler for msg id %u from pid %lu\n",
                    Msg.Id,pid) ;
            }
        }
        else   {
            CS_LPRINTF("Invalid msg id %u from pid %lu\n",Msg.Id,pid) ;
        }
    }
#if defined(SIGNALS_NORMALLY_BLOCKED)
    vCsUnixSetSignals(FALSE) ;
#endif
}

#endif  /* QNX */


#if !defined(__QNX4__)

void
vCsUnixWaitEvents(
    __CS_EVENT_T *EventMask
) {
/*
 * this is the hub of the CS-defined I/O subsystem for Unixes other than QNX.
 */
    CS_ACTION *pAction ;
    unsigned i ;

#if !defined(SIGNALS_NORMALLY_BLOCKED)
    /*
     * if signals aren't blocked in the application, then we need to block them
     * here while we're processing the action queue.
     */

    vCsUnixSetSignals(FALSE) ;
#endif
    for (;;)   {
        /*
         * drain any pending wait actions from the action queue.  make sure to
         * interlock the queue - which is intended to be filled by signal
         * handlers.
         */
        while (Q_REMOVE_FIFO_HEAD(&pCsCvt->WaitActions,&pAction))  {
            pAction->bPending = FALSE ;     /* mark entry not pending */
            (*pAction->vRoutine)(pAction->pvParam) ;
        }
        /*
         * if any of the requested events is already set, then bail out now.
         */
        for (i=0 ; i<__CS_NEVA ; i++)  {
            if ((pCsCvt->EventFlags[i] & EventMask[i]) != 0)   {
                goto got_event ;
            }
        }
        /*
         * set the timeout for an hour.  we cannot use NULL for an infinite timeout
         * otherwise the trick of zeroing the timeout cannot be used.
         */
        GSelTimeout.tv_sec = 3600 ;         /* an hour */
        GSelTimeout.tv_usec = 0 ;           /*  timeout */
        /*
         * now enable signals - anything pending will be delivered immediately, and
         * possibly a handler can fire just before the select call, in which case
         * the abort routine will be called and that will cause the select() to
         * timeout immediately.  this clever trick was first suggested by Linus
         * himself - or at least he's the first one I saw write about it.
         */
        vCsUnixSetSignals(TRUE) ;           /* enable signals */

        vCsUnixDoSelect(&GSelTimeout) ;     /* wait for activity */

        vCsUnixSetSignals(FALSE) ;          /* signals off */

    }
got_event: ;

#if !defined(SIGNALS_NORMALLY_BLOCKED)

    vCsUnixSetSignals(TRUE) ;

#endif

}

#endif  /* !QNX */

#if defined(__QNX4__)

static void
vQnxDrainMsgPid(
    pid_t      MsgPid
) {
/*
 * this routine drains the message queue of any messages from the specified
 * Pid.  the messages are not dispatched, they are thrown on the floor.  this
 * routine never blocks.
 * 
 * assumes MsgPid != 0
 */
    CSU_EVENT_MSG Msg ;

    if (MsgPid != 0)  {
        while (Creceive(MsgPid,&Msg,sizeof Msg) == MsgPid) ;
    }
    else  {
        fprintf(stderr,"%lu: fatal CSUIO MsgPid == 0 in DrainMsgPid!\n",
            (long)getpid()) ;
        exit(22) ;
    }
}

void
vSelectHandler(
    pid_t         *pPid,
    CSU_EVENT_MSG *pMsg
){
/*
 * this is a Receive() message handling routine called as the result of
 * delivery of a SIGIO signal.  the primary SIGIO handler triggers a proxy
 * which (when received in vCsUnixWaitEvents) results in a call to this
 * routine.
 */
    struct timeval Timeout = { 0, 0 } ; /* immediate timeout */
    pid_t *pidTemp;
    CSU_EVENT_MSG *pTempMsg;

    pidTemp = pPid; pTempMsg = pMsg;    /* Quiet the Compiler Warnings */

    bSigIoTrigger = TRUE ;              /* next SIGIO should do trigger */
if (iDebugLevel & CSUDBG_2)  {
    fprintf(stderr,"Doing select.\n") ;
}
    vCsUnixDoSelect(&Timeout) ;         /* do select */
}

#endif

static void
vCsUnixAwaitEvent(
    int        iHandlerType,
    IO_CONTROL *pIoControl,
    void       (*vHandler)(IO_CONTROL *)
) {
/*
 * this is an internal routine used by I/O handlers to set up (or tear down)
 * a handler for an I/O event.
 */
if (iDebugLevel & CSUDBG_2)  {
    fprintf(stderr,"ppiohandler(%p,%d) = %p\n",pIoControl,iHandlerType,
        vHandler) ;
}
    _IOBUF[iHandlerType].ppIoHandler = vHandler ; /* set handler */
    if (iHandlerType == CS_UIO_HANDLER_WRITE)   {
        if (vHandler != NULL)   {
#if defined(__QNX4__)
            if (pIoControl->Flags.bUseSelect)  {    /*  if uses select */
#endif
if (iDebugLevel & CSUDBG_2)  {
                fprintf(stderr,"setting write mask for file # %d\n",
                    pIoControl->Fd) ;
}
                FD_SET(pIoControl->Fd,&pCsCvt->SelectMasks.
                    Mask[iHandlerType].FdSet) ;
#if defined(__QNX4__)
            }
            else if (_IOPB(pIoControl).Flags.bOutputDoneProxy)  {
                if (dev_arm(pIoControl->Fd,pIoControl->WritePid,
                    _DEV_EVENT_DRAIN) == 0)   {
                    pIoControl->iWriteArmed = TRUE ;
                }
                else  {
                    fprintf(stderr,"dev_arm returns errno = %d\n",errno) ;
                    exit(20) ;
                }
            }
#endif
        }
        else   {
#if defined(__QNX4__)
            if (pIoControl->Flags.bUseSelect)  {    /* if uses select */
#endif
if (iDebugLevel & CSUDBG_1)  {
                fprintf(stderr,"clearing write mask for file # %d\n",
                    pIoControl->Fd) ;
}
                FD_CLR(pIoControl->Fd,&pCsCvt->SelectMasks.
                    Mask[iHandlerType].FdSet) ;
#if defined(__QNX4__)
            }
            else if (_IOPB(pIoControl).Flags.bOutputDoneProxy)  {
                dev_arm(pIoControl->Fd,_DEV_DISARM,_DEV_EVENT_DRAIN) ;
            }
#endif
        }
    }
    else  {                             /* read handler */
        if (vHandler != NULL)  {        /* enabling handler */
#if defined(__QNX4__)
            if (pIoControl->Flags.bUseSelect)  {    /* if using select */
#endif
if (iDebugLevel & CSUDBG_1)  {
                fprintf(stderr,"setting read mask for file # %d\n",
                    pIoControl->Fd) ;
}
                FD_SET(pIoControl->Fd,&pCsCvt->SelectMasks.
                    Mask[iHandlerType].FdSet) ;
#if defined(__QNX4__)
            }
#endif
        }
        else  {                         /* disabling handler */
#if defined(__QNX4__)
            if (pIoControl->Flags.bUseSelect)  {    /* if using select */
#endif
if (iDebugLevel & CSUDBG_1)  {
                fprintf(stderr,"clearing read mask for file # %d\n",
                    pIoControl->Fd) ;
}
                FD_CLR(pIoControl->Fd,&pCsCvt->SelectMasks.
                    Mask[iHandlerType].FdSet) ;
#if defined(__QNX4__)
            }
#endif
        }
    }
}

static BOOLEAN
bPacketFinishIo(
    IO_CONTROL  *pIoControl,
    int         iHandlerType
){
/*
 * this routine is called whenever a FinishIo call is made for a packet-mode
 * file.  it worrys about which phase (count word or data) of the operation
 * is being finished.  when we've just done the count word, we post a read
 * or write for the data portion.  otherwise we finish the I/O.
 */
    IO_BUFFER   *pIoBuf = &_IOBUF[iHandlerType] ;   /* -> I/O buffer */
    P_IOPB      pIOPB = &_IOPB(pIoControl) ;

    if (!CS_SUCCESS(pIoBuf->rStatus))  {    /* if we had an I/O error */
        pIoControl->Flags.bFailAllIo = TRUE ;   /* fail future I/O */
        return(TRUE) ;                      /* finish this I/O */
    }
    if (iHandlerType == CS_UIO_HANDLER_READ)  {    /* finishing a read */
        if (pIoBuf->Flags.bUserPktData)  {  /* if got user packet data */
            /*
             * we just finished reading the user packet data.  we need to
             * make sure that the packet fit into the user buffer.  if it
             * didn't, we have a problem because the next two bytes in the
             * stream are not the count word.  in order to compensate for
             * this "truncated packet" situation, we set the "ignore count"
             * equal to the number of bytes that did not fit into the user
             * buffer.  this way, next time we read data, the bytes between
             * the end of the user read and the start of the next count word
             * will be thrown on the floor - and we'll remain in sync.
             *
             * in practice, this will be a very rare occurrance.
             */
            if (pIoBuf->uwIndex < pIOPB->uwPacketSize)  {   /* if truncated */
                pIOPB->pReadBuf->uwIgnoreCount =
                    pIOPB->uwPacketSize-pIoBuf->uwIndex ;
                /* we need a "data truncated" status!!! */
                /* pIoBuf->rStatus = ERROR_DATA_TRUNCATED ; */
            }
            pIoBuf->Flags.bUserPktData = FALSE ;  /* do count next time */
            return(TRUE) ;                  /* finish the I/O now */
        }
        /*
         * here, we know we've just finished reading the count word.  we
         * need to condition the user read buffer for the data portion of the
         * packet.  recall that we have stashed the user buffer parameters
         * into IOPB members pvBuffer and uwLength.  load those parameters
         * into the read buffer and continue the read by calling vCsUnixRead.
         * note that in this case we never finish the I/O here, and in fact
         * vCsUnixRead might immediately call this routine
         * back to finish the I/O in the case where the CS-internal read
         * buffer already contained the required packet data!
         *
         * note that the length of the impending read is the user buffer
         * length, or the packet length - whichever is smaller.  if the
         * packet is truncated (small user buffer w/larger packet) then the
         * ignore count will be set when the packet data read is done.
         */
        pIoBuf->pcBuffer = pIOPB->pvBuffer ;
        pIoBuf->uwAllocated = min(pIOPB->uwLength,
            pIOPB->uwPacketSize) ;      /* read user length or pkt length */
        pIoBuf->uwIndex = 0 ;           /* reset read index */
        if (pIoBuf->uwAllocated != 0)  {    /* if there is data to get */
            pIoBuf->Flags.bUserPktData = TRUE ; /* doing pkt data now */
            vCsUnixRead(pIoControl) ;       /* handle read data */
            return(FALSE) ;             /* don't finish I/O */
        }
        else  {
            return(TRUE) ;              /* finish the I/O now */
        }
    }
    else  {                                 /* finishing a write */
        if (pIoBuf->Flags.bUserPktData)  {  /* just wrote packet data */
            pIoBuf->Flags.bUserPktData = FALSE ;    /* do count next time */
            return(TRUE) ;                  /* finish I/O now */
        }
        pIoBuf->pcBuffer = pIOPB->pvBuffer ;        /* set buffer to write */
        pIoBuf->uwAllocated = pIOPB->uwLength ;     /*  user packet data */
        pIoBuf->uwIndex = 0 ;           /* write from the start */
        pIoBuf->Flags.bUserPktData = TRUE ; /* remember doing packet data */
        vCsUnixWrite(pIoControl) ;      /* go do the write */
        return(FALSE) ;                 /* don't finish I/O */
    }
}

static void
vCsUnixFinishIo(
    int         iHandlerType,
    IO_CONTROL  *pIoControl
) {
/*
 * this function handles the I/O completion activity.  this consists of
 * storing status, setting the event flag, and clearing bits in the appropriate
 * select masks.  there is a slight twist related to read-after-write
 * processing.  the expected behaviour is that a read-after-write request is
 * not complete until both the read and write have been performed.  resulting
 * I/O status is that of the read portion of the operation.
 */
    IO_BUFFER   *pIoBuf = &_IOBUF[iHandlerType] ;   /* -> I/O buffer */
    BOOLEAN     bFinishIo ;

    vCsUnixAwaitEvent(iHandlerType,pIoControl,NULL) ;  /* get rid of handler */
    _IOBUF[iHandlerType].pcBuffer = NULL ;      /* release the resource */
    if (pIoControl->Flags.bPacket)  {           /* if packet mode */
        bFinishIo = bPacketFinishIo(pIoControl,iHandlerType) ;
    }
    else  {
        bFinishIo = TRUE ;
        if (_IOPB(pIoControl).Flags.bReadAfterWrite)   { /* if read-after-write */
            if (iHandlerType == CS_UIO_HANDLER_WRITE)  { /* if finishing a write */
                if (_IOBUF[CS_UIO_HANDLER_READ].pcBuffer
                    != NULL)   {            /* with read still pending */
                    bFinishIo = FALSE ;     /* don't finish I/O yet */
                }
                else  {
                    iHandlerType = CS_UIO_HANDLER_READ ; /* finish read */
                    pIoBuf = &_IOBUF[iHandlerType] ;    /* adjust buf. ptr */
                }
            }
            else if (iHandlerType == CS_UIO_HANDLER_READ)  { /* finishing read */
                if (_IOBUF[CS_UIO_HANDLER_WRITE].pcBuffer
                    != NULL)   {            /* with write still pending */
                    bFinishIo = FALSE ;     /* await write completion */
                }
            }
        }
    }
    if (bFinishIo)  {                   /* if we want to finish I/O */
        _IOPB(pIoControl).rIoStatus = pIoBuf->rStatus ; /* store status */
        _IOPB(pIoControl).puwIoStatus[IOS_TRANSFER_COUNT] =
            pIoBuf->uwIndex ;           /* set byte count */
if (iDebugLevel & CSUDBG_2)  {
        fprintf(stderr,"Finish I/O type %d status %d reason %d count %d event %d\n",
            iHandlerType,STATUS(pIoBuf->rStatus),REASON(pIoBuf->rStatus),
            pIoBuf->uwIndex,_IOPB(pIoControl).uwEventFlag) ;
}
        if (_IOPB(pIoControl).vIoComplete != NULL)  {
if (iDebugLevel & CSUDBG_2)  {
            fprintf(stderr,"I/O completion routine %p\n",
                _IOPB(pIoControl).vIoComplete) ;
}
            (_IOPB(pIoControl).vIoComplete)(pIoControl) ;
        }
        else  {
if (iDebugLevel & CSUDBG_2)  {
            fprintf(stderr,"Setting event %d\n",_IOPB(pIoControl).uwEventFlag) ;
}
            rCsSetEvent(_IOPB(pIoControl).uwEventFlag) ; /* set the event */
        }
    }
}

static void
vCsUnixWrite(
    IO_CONTROL *pIoControl                    /* IO -> I/O control block */
){
/*
 * this routine performs a write of the current write buffer attached to the
 * device implied by the specified I/O control information.
 * 
 * the file implied by the Fd member of the I/O control block is assumed to 
 * have been opened in non-blocking (O_NONBLOCK), or async (FIOASYNC) mode.
 * 
 * if we issue the write() and receive an EWOULDBLOCK errno value,
 * then this routine should be called again to reattempt the write.  it is
 * expected that such a call would not be made until a future call to
 * select() indicates that the file associated with this I/O control block
 * is write-ready.
 * 
 * for QNX, once all data is written we arm the device for delivery of an
 * "output drained" proxy message.  vCsUnixFinishIo is not called for the
 * original write request until this proxy message has been received.  this
 * technique ensures that the user will not be notified of write completion
 * until data has actually been transmitted to the physical device.
 */
    int n ;                 /* number of bytes written */
    IO_BUFFER *pIoBuf ;     /* -> write I/O buffer */

    pIoBuf = &_IOBUF[CS_UIO_HANDLER_WRITE] ;
    if (pIoBuf->pcBuffer == NULL)   {    /* if I/O was cancelled */
        return ;
    }
    /*
     * the logic here looks strange, but it is intentional.  checking for
     * a completed I/O twice allows this routine to be called when an
     * output drained signal is received - and that would result in finishing
     * the I/O.
     */
    if (pIoBuf->uwIndex >= pIoBuf->uwAllocated)  {  /* if write is finished */
        vCsUnixFinishIo(CS_UIO_HANDLER_WRITE,pIoControl) ;
        return ;                                    /* we're done */
    }
    while (pIoBuf->uwIndex < pIoBuf->uwAllocated)   {  /* more to write */
        /*
         * try to write everything remaining in the buffer.
         */
if (iDebugLevel & CSUDBG_1)  {
        fprintf(stderr,"write(%p) @ index %d\n",pIoControl,
            pIoBuf->uwIndex) ;
}
        n = write(pIoControl->Fd,&pIoBuf->pcBuffer[pIoBuf->uwIndex],
            pIoBuf->uwAllocated-pIoBuf->uwIndex) ;
        if (n > 0)   {
if (iDebugLevel & CSUDBG_2)  {
            fprintf(stderr,"wrote %d bytes\n",n) ;
}
            pIoBuf->uwIndex += n ;          /* accumulate bytes written */
            if (pIoControl->Flags.bIgnoreWriteEcho)  {  /* if need to ignore */
if (iDebugLevel & CSUDBG_2)  {
                fprintf(stderr,"Bumping ignore count by %d\n",n) ;
}
                _IOPB(pIoControl).ReadBuf.uwIgnoreCount += n ;
            }
        }
        else if (n < 0)  {
            if (errno == EWOULDBLOCK)  {    /* need to wait */
                vCsUnixAwaitEvent(CS_UIO_HANDLER_WRITE,pIoControl,
                    vCsUnixWrite) ;
                return ;
            }
            else if (errno == EPIPE)  {     /* broken pipe (link disco) */
                pIoBuf->rStatus = RETURN_CODE(CS_STATUS_ERROR,
                    CS_REASON_LINKDISCONNECT) ;
                break ;
            }
            if (errno != EINTR)   {         /* unexpected error - bad */
if (iDebugLevel & CSUDBG_1)  {
                fprintf(stderr,"write failed errno = %d\n",errno) ;
}
                pIoBuf->rStatus = SERVSTAT_TO_RETCODE(errno) ;
                break ;                     /* finish I/O now */
            }
        }
        else  {                             /* zero-byte write */
            pIoBuf->rStatus = CS_IOERR_EOF ;
            break ;                         /* fail w/EOF status */
        }
    }
/*
 * for QNX, either finish the I/O now, or use AwaitEvent to wait for it to
 * finish.  presently only terminal-class devices support the dev_arm and
 * dev_state complement of functions.
 */
#if defined(__QNX4__)
    if (_IOPB(pIoControl).Flags.bOutputDoneProxy)  { /* "output done" proxy */
        vCsUnixAwaitEvent(CS_UIO_HANDLER_WRITE,pIoControl,vCsUnixWrite) ;
    }
    else  {                     /* terminal - arm output drained proxy */
        vCsUnixFinishIo(CS_UIO_HANDLER_WRITE,pIoControl) ;  /* finish I/O */
    }
#else
    vCsUnixFinishIo(CS_UIO_HANDLER_WRITE,pIoControl) ;  /* finish I/O */
#endif

}

static int
ioc_read(
    IO_CONTROL *pIoControl,
    char *sBuffer,
    int iLen
){
#if defined(__QNX4__)
    if (pIoControl->ResManPid != 0)  {      /* using _IO_SELECT */
        char msg[sizeof (struct _io_select)+sizeof (struct _select_set)] ;
        struct _io_select *p = (void *)msg ;
        struct _io_select_reply *r = (void *)msg ;

        memset(p,0,sizeof *p) ;
        p->type = _IO_SELECT ;
        p->mode = _SEL_ARM ;
        p->proxy = pIoControl->ReadPid ;
        p->nfds = 1 ;
        p->set[0].flag = _SEL_INPUT ;
        p->set[0].fd = pIoControl->Fd ;
        if (Send(pIoControl->ResManPid,
            p,r,sizeof msg,sizeof msg) != 0)  {
            return(-1) ;
        }
        /*
         * now do the Big Spoof.  if the ARMED flag is not set, then it
         * means a read will get us some data.  otherwise it means the
         * read would block, and that the proxy will be triggered when
         * data is available.  trump this up to look like we did a read
         * on a non-blocking file descriptor.
         */
if (iDebugLevel & CSUDBG_1)  {
        fprintf(stderr,"fd %d flags from select %04X\n",pIoControl->Fd,
            r->set[0].flag) ;
}
        if ((r->set[0].flag&_SEL_ARMED) == 0)  {
            return(read(pIoControl->Fd,sBuffer,iLen)) ;
        }
        else  {
            errno = EWOULDBLOCK ;
            pIoControl->iReadArmed = 1 ;
            return(-1) ;
        }
    }
    else  {
        return(read(pIoControl->Fd,sBuffer,iLen)) ;
    }
#else
    return(read(pIoControl->Fd,sBuffer,iLen)) ;
#endif

}

static void
vCsUnixRead(
    IO_CONTROL *pIoControl                    /* IO -> I/O control block */
){
/*
 * this routine is called to initiate or continue a read operation.  the read
 * operation deals with a stream of bytes obtained either from a CS-internal
 * buffer, or from the operating system (via the read() system call).  the
 * objective is to copy this data into the user specified buffer until a
 * termination condition is reached.  termination occurs in one of the
 * following ways:
 * 
 * 1)  the buffer fills
 * 2)  a character specified in the read-terminator bitmap is encountered
 * 3)  an error occurs
 * 
 * principles:
 *
 *  the read() syscall reads into a CS-owned buffer in the IOPB.  a read() is
 *  never performed unless this buffer is empty.
 */
    int i ;                     /* loop control */
    int n ;                     /* number of bytes read */
    IO_BUFFER *pIoBuf ;         /* -> user I/O buffer info */
    IO_BUFFER *pReadBuf ;       /* -> CS-internal buffer info */
    char *pcUserBuf ;           /* -> user data buffer */
    char *pcReadBuf ;           /* -> CS data buffer */
    TERM_TABLE *pTermTable ;    /* -> terminator table or NULL if none */
    static TERM_TABLE EmptyTermTable = DEF_TERMTABLE(0,(unsigned char*)"") ;
    UCHAR c ;
    BOOLEAN bIoFinished ;
    
    pIoBuf = &_IOBUF[CS_UIO_HANDLER_READ] ;
    if (pIoBuf->pcBuffer == NULL)   {    /* if I/O was cancelled */
        return ;
    }
    pReadBuf = _IOPB(pIoControl).pReadBuf ;
    pcUserBuf = pIoBuf->pcBuffer ;
    pcReadBuf = pReadBuf->pcBuffer ;
    pTermTable = _IOPB(pIoControl).pTermTable ;
if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"iocontrol %p pcreadbuf %p\n",pIoControl,
        pcReadBuf) ;
}
    /*
     * in order to optimize the code, if the user has not specified a
     * terminator table, point to a default table - one with no terminators
     * defined.  also, if we are in packet mode, ignore any terminator table
     * that might have been specified by the user.  a terminator table in
     * packet mode doesn't make much sense.
     */
    if (pTermTable == NULL || pIoControl->Flags.bPacket)   {
        pTermTable = &EmptyTermTable ;   /* use default (empty) table */
    }
    bIoFinished = FALSE ;               /* I/O not yet finished */
    while (!bIoFinished)   {            /* while I/O not finished */
        /*
         * copy pending read data into user buffer until we run out or until
         * we finish the I/O.  worry about ignore count (packet mode).
         */
        while (pReadBuf->uwIndex < pReadBuf->uwUsed)   {
            c = pcReadBuf[pReadBuf->uwIndex++] ;   /* fetch next char */
            if (pReadBuf->uwIgnoreCount > 0)  { /* if need to ignore */
                pReadBuf->uwIgnoreCount-- ;     /* ignore */
                continue ;          /* do next byte */
            }
            /*
             * we need to add code here to check for the POSIX.1 terminal
             * driver standard embedded sequences for data overrun and
             * parity/framing errors.  these are multi-byte sequences so we
             * need a state machine that survives across reads.
             */
            pcUserBuf[pIoBuf->uwIndex++] = c ;     /* store in user buffer */
            i = c>>3 ;                  /* compute terminator table index */
            if ((i < pTermTable->uwLength) &&
                ((pTermTable->pucTermMasks[i]&(1<<(c&7))) != 0))   {
                pIoBuf->uwIndex-- ;     /* adjust read byte count */
                _IOPB(pIoControl).puwIoStatus[IOS_TERMINATOR_SIZE] = 1 ;
                bIoFinished = TRUE ;    /* I/O is finished */
                break ;
            }
            if (pIoBuf->uwIndex >= pIoBuf->uwAllocated)   { /* buffer full */
                bIoFinished = TRUE ;
                break ;
            }
        }
        /*
         * if bIoFinished is TRUE, we're going to finish this I/O now.
         * otherwise post a read for the next batch of data.  if we don't
         * get any, then bail to await more, otherwise process it.
         */
        if (bIoFinished)   {            /* I/O finished */
            break ;                     /* so bail */
        }
        /*
         * if we're in immediate mode and we've got something in the user
         * buffer, then finish the I/O now.  we don't want to issue another
         * read because if we were to get an error there'd be a major
         * ambiguity between wanting to return a failed I/O status, and also
         * having some "good" data in the user buffer.
         */
        if (_IOPB(pIoControl).bImmediate && (pIoBuf->uwIndex > 0))  {
            break ;                     /* get out with anything we have */
        }
#if defined(__QNX4__)
/*
 * for QNX, distinguish between socket and terminal I/O.  really this should
 * be terminal I/O, or NOT terminal I/O - must fix !!!!!!!! (bIsTTY)
 */
        if (!pIoControl->Flags.bIsSocket &&
            !pIoControl->Flags.bIsPipe)  {
if (iDebugLevel & CSUDBG_1)  {
            fprintf(stderr,"%lu: reading %d...\n",(long)getpid(),
                min(pReadBuf->uwAllocated,
                pIoBuf->uwAllocated-pIoBuf->uwIndex)) ;
}
            /*
             * note that for digital I/O, the bImmediate flag is passed in
             * the timeout parameter.  for terminals, CSIOCTL_IMMEDIATE is
             * not documented as being supported, but even if it is set it
             * will not make much difference.
             */
            n = dev_read(pIoControl->Fd,pcReadBuf,
                min(pReadBuf->uwAllocated,
                pIoBuf->uwAllocated-pIoBuf->uwIndex),1,0,
                _IOPB(pIoControl).bImmediate,
                pIoControl->ReadPid,
                &pIoControl->iReadArmed) ;
if (iDebugLevel & CSUDBG_1)  {
                fprintf(stderr,"arming state on proxy %lu is %d\n",
                    pIoControl->ReadPid,pIoControl->iReadArmed) ;
}
        }
        else  {
            n = pReadBuf->uwAllocated ;         /* socket - fill read buf */
#else   /* !QNX */
            if (pIoControl->Flags.bIsSocket     /* socket */
#if defined(__linux__)
                || pIoControl->Flags.bIsDio     /* dio */
#endif
                )  {
                n = pReadBuf->uwAllocated ;     /*  entire read buf */
            }
            else  {             /* not socket, get what's needed */
if (iDebugLevel & CSUDBG_1)  {
            fprintf(stderr,"readbuf alloc %d iobuf alloc %d index %d\n",
                pReadBuf->uwAllocated,pIoBuf->uwAllocated,pIoBuf->uwIndex) ;
}
                n = min(pReadBuf->uwAllocated,
                    pIoBuf->uwAllocated-pIoBuf->uwIndex) ;
            }
#endif  /* QNX */
if (iDebugLevel & CSUDBG_1)  {
            fprintf(stderr,"%lu: reading %d...\n",(long)getpid(),n) ;
}
            n = ioc_read(pIoControl,pcReadBuf,n) ;
#if defined(__QNX4__)
        }
#endif

if (iDebugLevel & CSUDBG_1)  {
        fprintf(stderr,"%lu: read returns %d errno = %d\n",
            (long)getpid(),n,errno) ;
}
        if (n > 0)   {              /* if we got some data */
            pReadBuf->uwUsed = n ;  /* adjust amount of data in buffer */
            pReadBuf->uwIndex = 0 ; /*  and reset index */
            if (_IOPB(pIoControl).bImmediate)  {    /* immediate I/O */
                pIoBuf->uwAllocated = min(n,
                    pIoBuf->uwAllocated-pIoBuf->uwIndex) ;
            }
            continue ;              /* process read data */
        }
        else if (n < 0)  {          /* if something went wrong */
            if (errno == EINTR)   { /* if interrupted system call */
                continue ;          /* do read again */
            }
            if (errno != EWOULDBLOCK)  {    /* if not "no data" */
                pIoBuf->rStatus =
                    SERVSTAT_TO_RETCODE(errno) ;    /* set status */
                break ;             /*  and finish the I/O w/error */
            }
        }
        else  {                     /* zero-byte read */
            if (pIoControl->Flags.bUseSelect)  {
                pIoBuf->rStatus = RETURN_CODE(CS_STATUS_ERROR,
                    pIoControl->Flags.bIsSocket ?
                    CS_REASON_LINKDISCONNECT :
                    CS_IOERR_EOF) ;
                break ;             /* finish w/appropriate error */
            }
        }
        vCsUnixAwaitEvent(CS_UIO_HANDLER_READ,pIoControl,vCsUnixRead) ;
        return ;                    /* wait for more data */
    }
if (iDebugLevel & CSUDBG_2)  {
    fprintf(stderr,"internal read request done.\n") ;
}
    vCsUnixFinishIo(CS_UIO_HANDLER_READ,pIoControl) ;
}

#if defined(ARCS_TIMER_FORKSEL)

static void
vCsUnixTimer(
    IO_CONTROL *pIoControl               /* IO -> I/O control block */
){
/*
 * this routine is called whenever the timer reply pipe descriptor shows a
 * read-ready condition.  notice that although the event in the Reply is
 * the same as the one in the CSU_TIMER entry, we use the CSU_TIMER entry
 * because it helps separate the timer request/reply logic from the timer/
 * event binding.  in the future, pTimer->uwEvent might not be the same.
 */
    CSU_TIMER_REPLY Reply ;
    CSU_TIMER *pTimer ;
    int n ;

if (iDebugLevel & CSUDBG_TIMERS)  {
    fprintf(stderr,"%lu: reading reply\n",(long)getpid()) ;
}
    while ((n=read(pIoControl->Fd,(void *)&Reply,sizeof Reply)) != sizeof Reply)   {
        if (n < 0 && errno == EINTR)  {
            continue ;
        }
        fprintf(stderr,"%lu: bad timer reply errno %d\n",
            (long)getpid(),errno) ;
        exit(10) ;
    }
    pTimer = &pCsCvt->TimerInfo[Reply.uwEvent] ;   /* -> timer entry */
    if (Reply.uwSequence == pTimer->TimerRequest.Info.uwSequence)   {
if (iDebugLevel & CSUDBG_TIMERS)  {
        fprintf(stderr,"Setting event %d\n",(int)pTimer->uwEvent) ;
}
        rCsSetEvent(pTimer->uwEvent) ;   /* set the event */
    }
}

static void
vCsUnixTimerServer(
    int RequestFd,
    int ReplyFd
) {
/*
 * this is the timer server.  requests come from RequestFd and replys are
 * written to ReplyFd.
 */
    CSU_TIMER_REQUEST Request ;
    fd_set ReadFds, ExceptFds ;
    struct timeval *Timeout ;
    int n ;

if (iDebugLevel & CSUDBG_TIMERS)  {
    fprintf(stderr,"%lu timer server ready\n",(long)getpid()) ;
}
    Timeout = NULL ;
    for (;;)   {
        FD_ZERO(&ReadFds) ;
        FD_ZERO(&ExceptFds) ;
        FD_SET(RequestFd,&ReadFds) ;
        FD_SET(RequestFd,&ExceptFds) ;
        if ((n=select(RequestFd+1,&ReadFds,NULL,&ExceptFds,Timeout)) < 0)   {
            if (errno == EINTR)  {      /* interrupted system call */
                continue ;              /* do select again */
            }
            break ;
        }
if (iDebugLevel & CSUDBG_TIMERS)  {
        printf("Select finished.\n") ;
}
        if (n == 0)   {   /* timeout */
if (iDebugLevel & CSUDBG_TIMERS)  {
            printf("%lu: writing reply seq %d\n",(long)getpid(),
                Request.Info.uwSequence) ;
}
            while ((n=write(ReplyFd,(void *)&Request.Info,
                sizeof Request.Info)) != sizeof Request.Info)   {
                if (n == -1 && errno == EINTR)  {
                    continue ;
                }
                fprintf(stderr,"Timer reply failure errno = %d\n",errno) ;
                return ;
            }
            Timeout = NULL ;     /* no timer active now */
if (iDebugLevel & CSUDBG_TIMERS)  {
            printf("%lu: reply written for id %d\n",(long)getpid(),
                Request.Info.uwEvent) ;
}
        }
        else   {          /* no timeout - its a request or an exception. */
            if (FD_ISSET(RequestFd,&ExceptFds))   {
if (iDebugLevel & CSUDBG_TIMERS)  {
                printf("%lu: Timer server exception - bailing.\n",
                    (long)getpid()) ;
}
                return ;
            }
            while ((n=read(RequestFd,(void *)&Request,sizeof Request)) !=
                sizeof Request)   {
                if (n == -1 && errno == EINTR)  {
                    continue ;
                }
if (iDebugLevel & CSUDBG_TIMERS)  {
                fprintf(stderr,
                    "Timer request read fail errno = %d\n",errno) ;
}
                return ;
            }
if (iDebugLevel & CSUDBG_TIMERS)  {
            printf("Request for %lu.%06lu seconds\n",Request.Timer.tv_sec,
                Request.Timer.tv_usec) ;
}
            Timeout = &Request.Timer ;    /* prepare for next select call */
        }
if (iDebugLevel & CSUDBG_TIMERS)  {
        printf("Selecting w/%stimeout...\n",Timeout!=NULL ? "":"o ") ;
}
    }
}
#endif

static IO_CONTROL *
pEventIoControl(
    CSU_EVENT_MSG *pMsg
){
/*
 * this routine returns a pointer to the I/O control block associated with
 * the event implied by the specified message.  the iArg member of the
 * message is checked for being a valid CS_FILE for the current open file
 * environment, if it is, and if a valid I/O control pointer is associated
 * with that file number, it is returned.
 */
    if (pMsg->iArg >= 0 && pMsg->iArg<pCsCvt->wFileCount)  {    /* in table */
        return(pCsCvt->pArcsFiles[pMsg->iArg].pIoControl) ;
    }
    return(NULL) ;
}

#if defined(__QNX4__)

int
iCsQnxRegisterHandler(
    void (*vHandler)(pid_t *,CSU_EVENT_MSG *)
) {
/*
 * this routine allocates an event code, registers the specified handler for
 * that event, and returns the event code to the caller.  if there are no
 * events available, a value of -1 is returned.
 */
    int iEvent ;
    
    if (pCsCvt->uwNumEvents < CSU_MAX_EVENTS)   { /* an event is available */
        iEvent = pCsCvt->uwNumEvents++ ;    /* allocate and assign event */
        pCsCvt->Event[iEvent].vHandler = vHandler ;  /* register the handler */
    }
    else   {
        iEvent = -1 ;
    }
    return(iEvent) ;                /* yield event (or error indication) */
}

BOOLEAN
bCsQnxCreateEvent(
    CSU_EVENT_MSG *pMsg,            /* -> message */
    pid_t *pPid                     /* -> resulting PID */
) {
/*
 * this routine creates a proxy which in the future will serve as the
 * mechanism for delivering notification that an event has occurred.  the
 * specified message will be delivered to the (previously registered) event
 * handler (for the event implied by the message) when the event occurs.
 */
    if ((*pPid = qnx_proxy_attach(0,pMsg,sizeof *pMsg,-1)) == -1)   {
        return(FALSE) ;
    }
    else   {
        return(TRUE) ;
    }
}

BOOLEAN
bCsQnxDeleteEvent(
    pid_t  *pPid
) {
/*
 * this routine deletes a previously created proxy.
 */
    if (qnx_proxy_detach(*pPid) == -1)   {
        return(FALSE) ;
    }
    else   {
        return(TRUE) ;
    }
}

void
vCsQnxReadReady(
    pid_t         *pPid,
    CSU_EVENT_MSG *pMsg
) {
/*
 * this routine is called whenever a read-ready condition exists for a file.
 * the specified message contains the ARCS file number of the file for which
 * the read-ready condition exists.
 */
    int iWasArmed ;
    IO_CONTROL  *pIoControl ;

    if ((pIoControl=pEventIoControl(pMsg)) == NULL)  {  /* no I/O control */
        return ;                                /*  block so bail */
    }
    if (*pPid == pIoControl->ReadPid)   {       /* if proxy PID matches */
        iWasArmed = pIoControl->iReadArmed ;    /* get current arming state */
        pIoControl->iReadArmed = 0 ;            /* mark not armed */
        if (iWasArmed)   {
if (iDebugLevel & CSUDBG_1)  {
            fprintf(stderr,"%lu, read ready fd %u\n",(long)getpid(),
                pIoControl->Fd) ;
}
            if (_IOBUF[CS_UIO_HANDLER_READ].ppIoHandler != NULL)  {
                (*(_IOBUF[CS_UIO_HANDLER_READ].ppIoHandler))(pIoControl) ;
            }
            else  {
                vCsUnixRead(pIoControl) ;
            }
        }
    }
}

void
vCsQnxWriteDone(
    pid_t         *pPid,
    CSU_EVENT_MSG *pMsg
) {
/*
 * this routine is called whenever a write-done condition exists for a file.
 * the specified message contains the ARCS file number of the file for which
 * the write-done condition exists.
 */
    int iWasArmed ;
    IO_CONTROL  *pIoControl ;

    if ((pIoControl=pEventIoControl(pMsg)) == NULL)  {  /* no I/O control */
        return ;                                /*  block so bail */
    }
    if (*pPid == pIoControl->WritePid)   {      /* if proxy PID matches */
        iWasArmed = pIoControl->iWriteArmed ;   /* get current arming state */
        pIoControl->iWriteArmed = 0 ;           /* mark not armed */
        if (iWasArmed)   {
            vCsUnixWrite(pIoControl) ;          /* propagate write */
        }
    }
}

void
vCsQnxTimerExpired(
    pid_t         *pPid,
    CSU_EVENT_MSG *pMsg
) {
/*
 * this routine is called when a timer expires.  its job is to set the
 * appropriate event flag.
 */
    pid_t *pTempPid;
    pTempPid = pPid; /* Quiet the Compiler Warnings */

    rCsSetEvent(((CSU_TIMER *)pMsg->pArg)->uwEvent) ;    /* set the event */
}

#endif /* QNX */

static void
vAddSelectList(
    IO_CONTROL  *pIoControl
){
/*
 * this routine adds the specified I/O control block to the select list.
 */
#if defined(__QNX4__)
    int     iOnOff = 1 ;
#endif

if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"AddSelectList(%p)\n",pIoControl) ;
}
    pIoControl->pLowNextFile = pCsCvt->pSelectList ; /* link into select */
    pCsCvt->pSelectList = pIoControl ;          /*  file list LIFO */
    if (pIoControl->Fd > pCsCvt->MaxDevFd)   {  /* if above max fd */
        pCsCvt->MaxDevFd = pIoControl->Fd ;     /*  then update max */
    }
    pIoControl->Flags.bUseSelect = TRUE ;       /* remember to use select */
#if defined(__QNX4__)
    /*
     * for QNX, turn on SIGIO signals for this socket, because we never do a
     * select on QNX unless we get a SIGIO.  if we start using select in the
     * future for things not prompted by a SIGIO, we'll need to change the
     * logic.
     */
    while (ioctl(pIoControl->Fd,FIOASYNC,&iOnOff) < 0)  { /* alter SIGIO */
        if (errno == EINTR)  {
            continue ;
        }
        fprintf(stderr,"*** FIOASYNC failed on file %d ***\n",
            pIoControl->FileNo) ;
        /* should probably do an exit(99) or something. */
        break ;
    }
#endif
}

static void
vRemoveSelectList(
    IO_CONTROL  *pIoControl
){
/*
 * this routine removes the specified I/O control block from the select
 * list.
 */
    IO_CONTROL *pIocCur ;
    IO_CONTROL *pIocPrev ;
    int MaxFd ;
    
    pIocPrev = NULL ;
    MaxFd = -1 ;
if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"RemoveSelectList(%p)\n",pIoControl) ;
}
    for (pIocCur=pCsCvt->pSelectList ; pIocCur != NULL ;
        pIocCur=pIocCur->pLowNextFile)   {
        if (pIocCur == pIoControl)   {
if (iDebugLevel & CSUDBG_1)  {
        fprintf(stderr,"RemoveSelectList(%p) worked.\n",pIoControl) ;
}
            if (pIocPrev == NULL)   {
                pCsCvt->pSelectList = pIoControl->pLowNextFile ;
            }
            else   {
                pIocPrev->pLowNextFile = pIoControl->pLowNextFile ;
            }
        }
        else   {
            if (pIocCur->Fd > MaxFd)   {
                MaxFd = pIocCur->Fd ;
            }
        }
        pIocPrev = pIocCur ;
    }
    pCsCvt->MaxDevFd = MaxFd ;
}

void
vCsUnixFreeIoc(
    IO_CONTROL *pIoControl
){
/*
 * this function is called whenever an I/O control block for a device is
 * about to be freed.  it searches the select list for the specified I/O
 * control block and unlinks it from the list.  it removes any event
 * handlers associated with the file and clears the associated bits in the
 * select masks.  it updates the value of pCsCvt->MaxDevFd to reflect
 * the max value for the remaining device I/O control blocks.
 * 
 * for QNX, this function deletes the appropriate I/O completion events.
 */
    P_IOPB  pIOPB = &_IOPB(pIoControl) ;

    vCsUnixAwaitEvent(CS_UIO_HANDLER_READ,pIoControl,NULL) ;
    vCsUnixAwaitEvent(CS_UIO_HANDLER_WRITE,pIoControl,NULL) ;
#if defined(__QNX4__)
    if (pIoControl->ReadPid != 0)   {
        bCsQnxDeleteEvent(&pIoControl->ReadPid) ;
    }
    if (pIoControl->WritePid != 0)   {
        bCsQnxDeleteEvent(&pIoControl->WritePid) ;
    }
#endif
    if (pIoControl->ResolvePid != 0)  { /* name resolution pending */
        EINTR_CHECK(kill(pIoControl->ResolvePid,SIGKILL)) ;
        EINTR_CHECK(waitpid(pIoControl->ResolvePid,NULL,0)) ;
    }
    vRemoveSelectList(pIoControl) ;     /* remove from select list */
    if (pIoControl->pDupIoControl == NULL)  {   /* if not a duplicate */
if (iDebugLevel & CSUDBG_1)  {
        fprintf(stderr,"Closing fd %d\n",pIoControl->Fd) ;
}
        if (pIoControl->Fd != 0)  {     /* if we had a valid handle */
#if 0
            int     Off = 0 ;
            while (ioctl(pIoControl->Fd,FIONBIO,&Off) < 0)  {
                if (errno == EINTR)  {
                    continue ;
                }
                fprintf(stderr,"FIONBIO off socket %d errno %d\n",
                    pIoControl->Fd,errno) ;
                break ;
            }
#endif
            while (close(pIoControl->Fd) < 0)  {
                if (errno == EINTR)  {
                    continue ;
                }
                fprintf(stderr,"close socket %d errno %d\n",
                    pIoControl->Fd,errno) ;
                break ;
            }
        }
        if (pIoControl->AuxFd != 0)  {
            EINTR_CHECK(close(pIoControl->AuxFd)) ;
        }
    }
    if (pIOPB->ReadBuf.pcBuffer != NULL)  { /* if we had a read buffer */
        CS_FREE(pIOPB->ReadBuf.pcBuffer) ;  /* drop it */
    }
    if (pIOPB->Flags.bFreeEventOnClose)  {  /* if should free the event */
        rCsFreeEventNumber(pIOPB->uwEventFlag) ;    /* do so */
    }
}

#if defined(__QNX4__)

static BOOLEAN
bCsQnxSetupReadProxy(
    IO_CONTROL *pIoControl
){
    CSU_EVENT_MSG Msg ;
    pid_t Pid ;

    Msg.Id = pCsCvt->iQnxReadEvent ;
    Msg.iArg = pIoControl->FileNo ;
    if (bCsQnxCreateEvent(&Msg,&Pid))   {
        pIoControl->ReadPid = Pid ;
if (iDebugLevel & CSUDBG_1)  {
        fprintf(stderr,"Read proxy for IOC %p (file %d) is %lu\n",
            pIoControl,pIoControl->Fd,pIoControl->ReadPid) ;
}
        return(TRUE) ;
    }
    return(FALSE) ;
}

#endif

void
vCsUnixStartIo(
    int iHandlerType,                      /* I -  read/write */
    IO_CONTROL *pIoControl,                /* I -> I/O control block */
    void *pvBuffer,                        /* I -> I/O buffer */
    UWORD uwLength                         /* I -  I/O length */
){
/*
 * this routine initiates the specified I/O.  it records the I/O buffer
 * information, resets the I/O status block, creates any required
 * resources, and finally calls the handler for the specified I/O type
 * to begin the operation.
 */
    IO_BUFFER *pIoBuf ;
    
    pIoBuf = &_IOBUF[iHandlerType] ;       /* select appropriate buf. info */
    pIoBuf->pcBuffer = pvBuffer ;          /* store user buffer pointer */
    pIoBuf->uwAllocated = uwLength ;       /*  and user buffer length */
    pIoBuf->uwIndex = 0 ;                  /*   and reset user buffer index */
    pIoBuf->rStatus = CS_RETCODE_SUCCESS ; /* assume I/O will fly */
    _IOPB(pIoControl).puwIoStatus[IOS_STATUS] =    /* reset I/O status info */
        _IOPB(pIoControl).puwIoStatus[IOS_TRANSFER_COUNT] =
        _IOPB(pIoControl).puwIoStatus[IOS_DEVICE_SPECIFIC] =
        _IOPB(pIoControl).puwIoStatus[IOS_TERMINATOR_SIZE] = 0 ;
    switch (iHandlerType)   {
    case CS_UIO_HANDLER_READ:   {
#if defined(__QNX4__)
        if (pIoControl->ReadPid == 0)   {
            if (!bCsQnxSetupReadProxy(pIoControl))  {
                /* !!!! handle I/O status */
                vCsUnixFinishIo(iHandlerType,pIoControl) ;
                return ;
            }
        }
#endif
        vCsUnixRead(pIoControl) ;
        break ;
    }
    case CS_UIO_HANDLER_WRITE: {
#if defined(__QNX4__)
        CSU_EVENT_MSG Msg ;
        /*
         * for QNX, make sure the required proxy exists.
         */
        if (pIoControl->WritePid == 0)   {
            pid_t Pid ;

            Msg.Id = pCsCvt->iQnxWriteEvent ;
            Msg.iArg = (long)pIoControl->FileNo ;
            if (!bCsQnxCreateEvent(&Msg,&Pid))   {
                /* !!!! handle I/O status */
                vCsUnixFinishIo(iHandlerType,pIoControl) ;
                return ;
            }
            pIoControl->WritePid = Pid ;
        }
#endif
        vCsUnixWrite(pIoControl) ;
        break ;
    }
    default:   {
        fprintf(stderr,"CsUnixStartIo bad handler type %d\n",
        iHandlerType) ;
        exit(10) ;
    }
    }
}

SERVSTAT
CsUnixQueueIo(
    int iHandlerType,                      /* I -  read/write */
    IO_CONTROL *pIoControl,                /* I -> I/O control block */
    void *pvBuffer,                        /* I -> I/O buffer */
    UWORD uwLength                         /* I -  I/O length */
){
/*
 * this function is the main I/O initiator for Unix-based read and write
 * requests.  its job is to verify that the requested I/O operation can
 * be initiated at this time.  if so, the operation is started.  if not, the
 * operation fails with an appropriate error indication.  also, if the I/O
 * operation is to be performed in a blocking mode, this function performs
 * the necessary event wait operation (after I/O is initiated).  the measure
 * of whether a read or write resource is available is the pcBuffer member
 * of the associated IO_BUFFER structure in the IOPB attached to the specified
 * I/O control block.  a value of NULL means the resource is available.
 */
    P_IOPB pIOPB = &_IOPB(pIoControl) ;
    IO_BUFFER   *pIoBuf = &_IOBUF[iHandlerType] ;
    
    if (pIoBuf->pcBuffer != NULL)   {       /* if I/O is active */
        return(EBUSY) ;                     /* sorry - we're busy */
    }
    rCsClearEvent(pIOPB->uwEventFlag) ;     /* clear the event */

/////////// PACKET MODE -- always do LSB,MSB regardless of whether or not
/////////// we are on a BIG endian machine!!  TODO!!-endian

    if (iHandlerType == CS_UIO_HANDLER_READ)  { /* if reading */
        if (!pIoControl->Flags.bPacket)  {      /* if raw byte stream */
            if (pIOPB->uwLength != 0)   {       /* if read-after-write */
                if (_IOBUF[CS_UIO_HANDLER_WRITE].pcBuffer != NULL)   {
                    return(EBUSY) ;             /* sorry - we're busy */
                }
                pIOPB->Flags.bReadAfterWrite = TRUE ;
                vCsUnixStartIo(CS_UIO_HANDLER_WRITE,pIoControl,
                    pIOPB->pvBuffer,pIOPB->uwLength) ;
            }
            else   {
                pIOPB->Flags.bReadAfterWrite = FALSE ;
            }
        }
        else  {                             /* packet mode */
            pIOPB->pvBuffer = pvBuffer ;    /* remember user */
            pIOPB->uwLength = uwLength ;    /*  buffer and length */
            pvBuffer = &pIOPB->uwPacketSize ;   /* set buffer pointer */
            uwLength = sizeof pIOPB->uwPacketSize ; /*  and length */
        }
    }
    else  {                                 /* starting a write */
        if (pIoControl->Flags.bPacket)  {   /* if packet mode write */
            pIOPB->pvBuffer = pvBuffer ;    /* remember user */
            pIOPB->uwLength = uwLength ;    /*  buffer and length */
            pvBuffer = &pIOPB->uwLength ;   /* set buffer to write */
            uwLength = sizeof pIOPB->uwLength ; /*  the length word */
        }
    }
if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"\nstarting I/O type %d, event %d, blocking %d\n",
        iHandlerType,pIOPB->uwEventFlag,pIOPB->bBlocking) ;
}
    vCsUnixStartIo(iHandlerType,pIoControl,pvBuffer,uwLength) ;
    if (pIOPB->bBlocking)   {
        __CS_EVENT_T EventMask[__CS_NEVA] ;
        memset(EventMask,0,sizeof EventMask) ;
        __CS_EVENT_SET(EventMask,pIOPB->uwEventFlag) ;
        vCsUnixWaitEvents(EventMask) ;
    }
    return(CS_UNIX_SUCCESS) ;
}

RETCODE
rCsUnixCancelIo(
    IO_CONTROL *pIoControl
) {
/*
 * this function cancels any I/O active or pending on the device associated
 * with the specified I/O control block.  active I/O is finished with an
 * abort status.  if there is no active I/O, this function is a no-op.
 */
    if (_IOBUF[CS_UIO_HANDLER_WRITE].pcBuffer != NULL)   {
        _IOBUF[CS_UIO_HANDLER_WRITE].rStatus =
            RETURN_CODE(CS_STATUS_ERROR,CS_REASON_ABORT) ;
if (iDebugLevel & CSUDBG_1)  {
        fprintf(stderr,"Cancel write(%p)\n",pIoControl) ;
}
        vCsUnixFinishIo(CS_UIO_HANDLER_WRITE,pIoControl) ;
    }
    if (_IOBUF[CS_UIO_HANDLER_READ].pcBuffer != NULL)   {
        _IOBUF[CS_UIO_HANDLER_READ].rStatus =
            RETURN_CODE(CS_STATUS_ERROR,CS_REASON_ABORT) ;
if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"Cancel read(%p)\n",pIoControl) ;
}
        vCsUnixFinishIo(CS_UIO_HANDLER_READ,pIoControl) ;
    }
    return(CS_RETCODE_SUCCESS) ;
}

void
vCsUnixForkSetup(
    void
){
    /*
     * flush all open files.
     */
    while (fflush(NULL) == -1)  {
        if (errno == EINTR)  {
            continue ;
        }
        break ;
    }
}

void
vCsUnixCloseOnExec(
    void
){
    CS_FILE arcsnum ;
    IO_CONTROL *pIoControl ;
    int iFlags ;

    for (arcsnum = IO_ARCS_LOW; arcsnum < pCsCvt->wFileCount; arcsnum++) {
        pIoControl = pCsCvt->pArcsFiles[arcsnum].pIoControl ;
        if (pIoControl != NULL)  {
            if (pIoControl->Fd > 2)  {
                iFlags = fcntl(pIoControl->Fd,F_GETFD) ;
                if (iFlags >= 0 && ((iFlags&FD_CLOEXEC) != 0))  {
                      rCsIoClose(arcsnum) ;
                }
            }
        }
    }

}

RETCODE
rCsUnixCreateTimer(
    CSU_TIMER *pTimer                    /* -> timer info */
) {
/*
 * this routine allocates the necessary resources for processing a timer.
 */
#if defined(ARCS_POSIX_4)
    struct sigevent event ;
#if defined(__QNX4__)
    pid_t proxy ;
    CSU_EVENT_MSG Msg ;
#endif

#if defined(__QNX4__)

    Msg.Id = pCsCvt->iQnxTimerEvent ;
    Msg.pArg = (void *)pTimer ;
    if ((proxy = qnx_proxy_attach(0,&Msg,sizeof Msg,-1)) == -1)   {
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    event.sigev_signo = -proxy ;
    pTimer->Pid = proxy ;   /* remember timer expiration proxy pid for cancel */

#else
    /*
     * select signal number, signal notification, and pointer to be passed
     * with the extended signal information.
     */
    event.sigev_signo = CS_SIGNUM_TIMER ;
    event.sigev_notify = SIGEV_SIGNAL ;
    event.sigev_ptr = (void *)pTimer ;
    
#endif
    
    if ((pTimer->TimerId=timer_create(CLOCK_REALTIME,&event)) < 0)   {
#if defined(__QNX4__)
        qnx_proxy_detach(proxy) ;          /* kill the proxy */
#endif
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    pTimer->bTimerCreated = TRUE ;         /* mark timer was created */
#endif

#if defined(ARCS_TIMER_FORKSEL)
    int PipeFds[2] ;
    pid_t pid ;
/*
 * this implementation uses a separate process per timer.  if we have not
 * yet created a reply pipe, then do so (only one pipe is ever created for
 * reply purposes).  then, for each additional process, create the request
 * pipe, and fork the server.
 */
    if (pCsCvt->TimerReplyFile == 0)   {   /* if reply pipe not yet created */
        if (pipe(PipeFds) == -1)   {       /* if we couldn't create the pipe */
            return(SERVSTAT_TO_RETCODE(errno)) ; /* we lose */
        }
    /*
     * we have the pipe.  now open a dummy file on "/dev/null" to build all
     * the required I/O control information, and then overwrite the Fd
     * member of the I/O control block with the read fd for the reply pipe.
     * finally, set the handler for the read-ready event on this file to
     * generate a call to vCsUnixTimer when read data is ready in the pipe.
     */
        if ((pCsCvt->TimerReplyFile=CsIoOpen("/dev/null",Read,CSIO_DEVICE)) !=
            0)   {
            IO_CONTROL *pIoControl ;
        
            pIoControl = pCsCvt->pArcsFiles[pCsCvt->TimerReplyFile]
                .pIoControl ;
            close(pIoControl->Fd) ;       /* close /dev/null */
            pIoControl->Fd = PipeFds[0] ; /* set descriptor for read end */
            vCsSetFileInheritance(PipeFds[0],FALSE) ;   /* because CS didn't open it */

            vCsUnixAwaitEvent(CS_UIO_HANDLER_READ,pIoControl,vCsUnixTimer) ;
            pCsCvt->ReplyPipeWriteFd = PipeFds[1] ; /* remember write fd */
        }
        else   {              /* this is a bad problem */
            fprintf(stderr,"%lu: timers can't CsIoOpen /dev/null\n",
                (long)getpid()) ;
            exit(10) ;
        }
    }
/*
 * create the request pipe, and fork the server.
 */
    if (pipe(PipeFds) == -1)   {        /* if can't create request pipe */
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }

    vCsUnixForkSetup() ;

    vCsSetFileInheritance(PipeFds[1],FALSE) ;

    while ((pid=fork()) == -1)   {      /* if can't fork */
        int ierrno ;
        ierrno = errno ;                /* save errno across close calls */
        if (errno == EINTR)  {
            continue ;
        }
        close(PipeFds[0]) ;
        close(PipeFds[1]) ;
        return(SERVSTAT_TO_RETCODE(ierrno)) ;
    }
    if (pid == 0)   {                   /* fork worked and we're the child */
        vCsUnixCloseOnExec() ;

#if !defined(_CSU_MAXFD)
#define _CSU_MAXFD 64
#endif
        {
            int i ;
            int iFlags ;

            for (i=3 ; i <= _CSU_MAXFD ; i++)  {
                iFlags = fcntl(i,F_GETFD) ;
                if (iFlags >= 0 && ((iFlags&FD_CLOEXEC) != 0))  {
                    while (close(i) < 0)  {
                        if (errno != EINTR)  {
                            break ;
                        }
                    }
                }
            }
        }
        vCsUnixTimerServer(PipeFds[0],pCsCvt->ReplyPipeWriteFd) ;
        exit(0) ;
    }
    /*
     * parent process.
     */
    close(PipeFds[0]) ;                 /* close read end of request pipe */
    pTimer->RequestFd = PipeFds[1] ;    /* save request fd for SetTimer */
    pTimer->bTimerCreated = TRUE ;      /* mark timer was created */

#endif /* ARCS_TIMER_FORKSEL */

    return(CS_RETCODE_SUCCESS) ;
}

static RETCODE
rCsUnixInternalSetTimer(
    UWORD     uwEvent,
    ULONGWORD ulNumTicks,
    CS_HIGHRES_TIME_T *pTime,
    ULONGWORD ulCsTimerId,
    int     iFlags
) {
/*
 * this routine sets the specified timer.  if the event number is invalid,
 * the request fails with an error indication.
 * 
 * with POSIX.4, timers are created as needed.  if a timer cannot be created,
 * the request fails with an error indication.
 * 
 * with QNX, proxies are created in parallel with POSIX.4 timer creation.
 * if a proxy cannot be created, the request fails with an error indication.
 * 
 * for POSIX.1+select (ARCS_TIMER_FORKSEL), a timer is represented by a
 * process doing a select().  these processes are created as needed and each
 * has a unique request pipe.  there is a single reply pipe shared by all
 * of these processes.
 */
    RETCODE rc ;
    CSU_TIMER *pTimer ;
#if defined(ARCS_POSIX_4)
    struct itimerspec Timer ;
#endif
#if CS_MIN_EVENT_NUMBER != 0
#define _MINTEST (uwEvent<CS_MIN_EVENT_NUMBER)||
#else
#define _MINTEST
#endif
    if (_MINTEST (uwEvent > CS_MAX_EVENT_NUMBER))   {
#undef _MINTEST
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INVALID_EVENT)) ;
    }
    pTimer = &pCsCvt->TimerInfo[uwEvent-CS_MIN_EVENT_NUMBER] ;  /* -> info */
    pTimer->uwEvent = uwEvent ;             /* store event number */
    pTimer->ulCsTimerId = ulCsTimerId ;     /*  and timer id */
    if (!pTimer->bTimerCreated)   {         /* if timer not yet created */
        if (!CS_SUCCESS(rc=rCsUnixCreateTimer(pTimer)))   { /* create failed */
            return(rc) ;
        }
    }
    /*
     * at this point, we have selected the appropriate timer info, and
     * the necessary resources are available.  clear the associated event
     * and start the timer.
     */
    rCsClearEvent(uwEvent) ;                /* clear the event */
#if defined(ARCS_POSIX_4)
    if (pTime != NULL)  {
        Timer.it_value.tv_sec = pTime->Seconds ;
        Timer.it_value.tv_nsec = pTime->NanoSeconds ;
    }
    else  {
        Timer.it_value.tv_sec = ulNumTicks/CS_TPS ;  /* seconds */
        Timer.it_value.tv_nsec = (ulNumTicks%CS_TPS)*(1000000000L/CS_TPS) ;
    }
    Timer.it_interval.tv_sec = 0 ;          /* timer fires */
    Timer.it_interval.tv_nsec = 0 ;         /*  only once */
    if (timer_settime(pTimer->TimerId,
        ((iFlags&CS_TIME_ABSOLUTE) ? TIMER_ABSTIME : 0),
        &Timer,NULL) == -1)   {
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
#endif

#if defined(ARCS_TIMER_FORKSEL)

    pTimer->TimerRequest.Info.uwEvent = uwEvent ;
    pTimer->TimerRequest.Info.uwSequence++ ;     /* bump sequence number */
    if (pTime != NULL)  {
        CS_HIGHRES_TIME_T TimeNow ;
        if (iFlags & CS_TIME_ABSOLUTE)  {
            vCsGetHighResTime(&TimeNow) ;
            if (pTime->Seconds < TimeNow.Seconds)  {   /* already passed */
                rCsSetEvent(uwEvent) ;
                return(CS_RETCODE_SUCCESS) ;
            }
            else if (pTime->Seconds == TimeNow.Seconds &&
                pTime->NanoSeconds <= TimeNow.NanoSeconds)  {
                rCsSetEvent(uwEvent) ;
                return(CS_RETCODE_SUCCESS) ;
            }
            /*
             * the requested time is in the future, compute the
             * normalized delta.
             */
            TimeNow.Seconds = pTime->Seconds-TimeNow.Seconds ;
            if (pTime->NanoSeconds < TimeNow.NanoSeconds)  {
                TimeNow.Seconds-- ;         /* move into the prev. second */
                TimeNow.NanoSeconds = 1000000000L-
                    (TimeNow.NanoSeconds-pTime->NanoSeconds) ;
            }
            else  {
                TimeNow.NanoSeconds = pTime->NanoSeconds-
                    TimeNow.NanoSeconds ;
            }
            pTime = &TimeNow ;
        }
        pTimer->TimerRequest.Timer.tv_sec = pTime->Seconds ;
        pTimer->TimerRequest.Timer.tv_usec = pTime->NanoSeconds/1000L ;
        if (pTimer->TimerRequest.Timer.tv_usec == 0 &&
            pTimer->TimerRequest.Timer.tv_sec == 0)  {
            rCsSetEvent(uwEvent) ;
            return(CS_RETCODE_SUCCESS) ;
        }
    }
    else  {
        pTimer->TimerRequest.Timer.tv_sec = ulNumTicks/CS_TPS ; /* seconds */
        pTimer->TimerRequest.Timer.tv_usec = (ulNumTicks%CS_TPS)*
            (1000000L/CS_TPS) ;                 /* microseconds */
    }
if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"%lu: writing request seq %d\n",(long)getpid(),
        pTimer->TimerRequest.Info.uwSequence) ;
}
    while (write(pTimer->RequestFd,(void *)&pTimer->TimerRequest,
        sizeof pTimer->TimerRequest) != sizeof pTimer->TimerRequest)   {
        if (errno == EINTR)  {
            continue ;
        }
        fprintf(stderr,
            "%lu: can't write to timer server pid %lu\n",(long)getpid(),
            (long)pTimer->ServerPid) ;
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_UNSPECIFIED)) ;
    }
if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"%lu: back from timer request write\n",(long)getpid()) ;
}
          
#endif /* ARCS_TIMER_FORKSEL */

    return(CS_RETCODE_SUCCESS) ;
}

RETCODE
rCsUnixSetTimer(
    UWORD     uwEvent,
    ULONGWORD ulNumTicks,
    ULONGWORD ulCsTimerId
){
    return(rCsUnixInternalSetTimer(uwEvent,ulNumTicks,NULL,ulCsTimerId,
        CS_TIME_RELATIVE)) ;
}

#if defined(ARCS_POSIX_4) || defined(__linux__)

RETCODE
rCsUnixSetHighResTimer(
    UWORD       uwEvent,                        /* I  - event  */
    CS_HIGHRES_TIME_T *pTime,                   /* I -> time information */
    ULONGWORD   ulTimerId,                      /* I  - timer ID */
    int         iFlags
){
    return(rCsUnixInternalSetTimer(uwEvent,0L,pTime,ulTimerId,iFlags)) ;
}

#endif

RETCODE
rCsUnixCancelTimer(
    ULONGWORD ulCsTimerId
) {
/*
 * this routine cancels the specified timer.
 */
    int uwEvent ;
    CSU_TIMER *pTimer ;
#if defined(ARCS_POSIX_4)
    struct itimerspec Timer ;
    
    Timer.it_value.tv_sec = 0 ;
    Timer.it_value.tv_nsec = 0 ;
    Timer.it_interval.tv_sec = 0 ;
    Timer.it_interval.tv_nsec = 0 ;
#endif    
    /*
     * loop through the timer list looking for a timer with matching timer
     * ID, or all active timers if ulCsTimerId is zero.
     */
    pTimer = pCsCvt->TimerInfo ;
    for (uwEvent=CS_MIN_EVENT_NUMBER ; uwEvent<=CS_MAX_EVENT_NUMBER ;
        uwEvent++,pTimer++)   {
        if (pTimer->bTimerCreated)  {
            if ((ulCsTimerId == 0) || (pTimer->ulCsTimerId == ulCsTimerId)) {
#if defined(ARCS_POSIX_4)
                if (timer_settime(pTimer->TimerId,0,&Timer,NULL) == -1)   {
                    fprintf(stderr,"%lu: timer_settime errno=%d\n",
                        getpid(),errno) ;
                    exit(10) ;
                }
#if defined(__QNX4__)
                vQnxDrainMsgPid(pTimer->Pid) ;
#endif
#endif /* ARCS_POSIX_4 */

#if defined(ARCS_TIMER_FORKSEL)
                pTimer->TimerRequest.Info.uwSequence++ ;  /* "cancel" it */
#endif
                if (ulCsTimerId != 0)   {  /* if cancelling a specific timer */
                    break ;
                }
            }
        }
    }
    return(CS_RETCODE_SUCCESS) ;
}    

static RETCODE
rCsUnixSetupSocket(
    int     iSocket
){
/*
 * condition the socket for operation with the remainder of this module.
 * the key being to put it in non-blocking (and for QNX, async) mode.
 */
    int     On = 1 ;

/*
 * set the socket non-blocking.
 */
    while (ioctl(iSocket,FIONBIO,&On) < 0)  {   /* if can't do NBIO */
        if (errno == EINTR)  {
            continue ;
        }
        { int ierrno = errno ;
if (iDebugLevel & CSUDBG_1)  {
        fprintf(stderr,"handle %d FIONBIO errno %d\n",iSocket,ierrno) ;
}
        return(SERVSTAT_TO_RETCODE(ierrno)) ;    /* bail w/error */
        }
    }
#if defined(__QNX4__)
/*
 * for QNX, condition the socket to generate SIGIO signals.
 */
    {
        pid_t Pid = getpid() ;          /* my pid */

        while (ioctl(iSocket,SIOCSPGRP,&Pid) < 0)  {    /* set process group */
            if (errno == EINTR)  {
                continue ;
            }
            return(SERVSTAT_TO_RETCODE(errno)) ;
        }
    }
#endif
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)) ;
}

RETCODE
rCsUnixOpenHandle(
    IO_CONTROL  *pIoControl,
    int     Handle
){
/*
 * this routine binds the specified handle to the specified I/O control
 * block, and sets up any ancilliary data structures.
 */
    P_IOPB  pIOPB = &_IOPB(pIoControl) ;
    struct stat stat ;

    if (Handle >= 0)  {
        pIoControl->Fd = Handle ;
    }
    else  {
        pIoControl->Fd = pIoControl->ReadFd ;
    }

    vCsSetFileInheritance(pIoControl->Fd,FALSE) ;

#if !defined(__QNX4__)
    {
    RETCODE rc ;
    if (!CS_SUCCESS(rc=rCsUnixSetupSocket(pIoControl->Fd)))  {
        return(rc) ;
    }
    }
#endif
    pIoControl->vFreeIoc = vCsUnixFreeIoc ;     /* set IOCB free routine */
#if defined(__QNX4__)
/*
 * for QNX, use dev_state() call to determine whether future attemps to use
 * dev_arm() will work.  if dev_state() is successful, we assume output
 * proxies will work.  if it fails with an ENOSYS indication, we assume they
 * won't.  anything else is a fatal error.
 */
if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"testing %s\n",pIoControl->pFileInfo->sFileName) ;
}
    if (dev_state(Handle,0,_DEV_EVENT_INPUT|_DEV_EVENT_DRAIN) != -1)  {
        pIOPB->Flags.bOutputDoneProxy = TRUE ;
if (iDebugLevel & CSUDBG_1)  {
        fprintf(stderr,"dev_state worked on file %d\n",Handle) ;
}
    }
    else  {

        if (fstat(pIoControl->Fd,&stat) != 0)  {
if (iDebugLevel & CSUDBG_1)  {
            fprintf(stderr,"stat(%s) error:\n",
                pIoControl->pFileInfo->sFileName) ;
}
            return(SERVSTAT_TO_RETCODE(errno)) ;
        }
        /*
         * if this is a pipe, then find out the associated resource
         * manager's PID.  we need this for sending _IO_SELECT messages
         * later on.
         */
        if (S_ISFIFO(stat.st_mode))  {
            struct _fd_entry fd_info ;

            pIoControl->Flags.bIsPipe = TRUE ;
if (iDebugLevel & CSUDBG_1)  {
            fprintf(stderr,"%s is a pipe - finding RM pid\n",
                pIoControl->pFileInfo->sFileName) ;
}
            if (qnx_fd_query(0,0,pIoControl->Fd,&fd_info) == -1)  {
                return(SERVSTAT_TO_RETCODE(errno)) ;
            }
            pIoControl->ResManPid = fd_info.pid ;
            pIOPB->ReadBuf.uwAllocated = CSU_PIPE_BUFFER_SIZE ;

if (iDebugLevel & CSUDBG_1)  {
            fprintf(stderr,"%s: resource manager pid = %lu\n",
                pIoControl->pFileInfo->sFileName,pIoControl->ResManPid) ;
}

        }
        pIOPB->Flags.bOutputDoneProxy = FALSE ;
    }
#else   /* not qnx */
        if (fstat(pIoControl->Fd,&stat) != 0)  {
if (iDebugLevel & CSUDBG_1)  {
            fprintf(stderr,"stat(%s) fd %d error:\n",
                pIoControl->pFileInfo->sFileName,pIoControl->Fd) ;
}
            return(SERVSTAT_TO_RETCODE(errno)) ;
        }
        /*
         * if this is a pipe, then find out the associated resource
         * manager's PID.  we need this for sending _IO_SELECT messages
         * later on.
         */
        if (S_ISFIFO(stat.st_mode))  {
if (iDebugLevel & CSUDBG_1)  {
            fprintf(stderr,"iocontrol %p is a pipe\n",pIoControl) ;
}
            pIoControl->Flags.bIsPipe = TRUE ;
            pIOPB->ReadBuf.uwAllocated = CSU_PIPE_BUFFER_SIZE ;
        }
#endif
    if (pIoControl->pDupIoControl == NULL)  {   /* if not a duplicated file */
        pIOPB->pReadBuf = &pIOPB->ReadBuf ;     /* set read buffer pointer */
        if (pIOPB->ReadBuf.uwAllocated == 0)  {
            pIOPB->ReadBuf.uwAllocated = CSU_MIN_IOBUFFER_SIZE ;
        }
        pIOPB->ReadBuf.pcBuffer = CS_MALLOC(pIOPB->ReadBuf.uwAllocated) ;
        if (pIOPB->ReadBuf.pcBuffer == NULL)  {
            return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_MEMORY)) ;
        }
    }
    else  {                                 /* duplicated file */
        pIOPB->ReadBuf.pcBuffer = NULL ;    /* mark no buffer allocated */
        /*
         * inherit read buffer of file we were dup'ed from.
         */
        pIOPB->pReadBuf = _IOPB(pIoControl->pDupIoControl).pReadBuf ;
    }

#if defined(__QNX4__)
    if (pIoControl->Flags.bIsSocket)  {
#endif

        vAddSelectList(pIoControl) ;            /* add to select list */

#if defined(__QNX4__)
    }
#endif
    return(CS_RETCODE_SUCCESS) ;
}

RETCODE
rCsUnixOpenSocket(
    IO_CONTROL  *pIoControl,
    int         iSocket,
    UWORD       uwFlags
){
/*
 * this routine associates a socket handle with an I/O control block.  it
 * sets the IsSocket and bPacket flags appropriately.
 */
    RETCODE rc ;

#if defined(__QNX4__)
    if (!CS_SUCCESS(rc=rCsUnixSetupSocket(iSocket)))  {
        return(rc) ;
    }
#endif
    pIoControl->Flags.bIsSocket = TRUE ;    /* mark this is a socket */
    pIoControl->Flags.bPacket =
        ((uwFlags&CSIO_RAW) == 0) ;         /* set packet state */

if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"opening socket # %d\n",iSocket) ;
}

    if (!CS_SUCCESS(rc=rCsUnixOpenHandle(pIoControl,iSocket)))  {
        return(rc) ;
    }

if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"Socket opened.\n") ;
}

    return(CS_RETCODE_SUCCESS) ;
}

RETCODE
rCsUnixOpenDevice(
    IO_CONTROL  *pIoControl
){
    int     fd ;
    struct stat stat ;

    if (pIoControl->pFileInfo->sFileName[0] == '&')  {
        fd = atoi(&pIoControl->pFileInfo->sFileName[1]) ;
        if (fstat(fd,&stat) != 0)  {
            return(SERVSTAT_TO_RETCODE(errno)) ;
        }
        if (S_ISSOCK(stat.st_mode))  {
            return(rCsUnixOpenSocket(pIoControl,fd,
                strstr(pIoControl->pFileInfo->sFileName,"packet") != NULL ?
                CSIO_PACKET : CSIO_RAW)) ;
        }
        else if (S_ISREG(stat.st_mode))  {
            return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INVALID_CHANNEL)) ;
        }
        else  {
            return(rCsUnixOpenHandle(pIoControl,fd)) ;
        }
    }

#if defined(__linux__) && defined(ARCS_PTY_SUPPORT)

    else if (strncmp(pIoControl->pFileInfo->sFileName,"pty:",4) == 0)  {
        int fd = -1 ;
        int sfd = -1 ;
        char *s ;
        char *sLinkName = &pIoControl->pFileInfo->sFileName[4] ;
        struct termios termios ;

        while ((fd=open("/dev/ptmx",O_RDWR|O_NONBLOCK|O_NOCTTY,0)) < 0)  {
            if (errno != EINTR)  {
                goto doError ;
            }
        }
        s = (char *)ptsname(fd) ;

        grantpt(fd) ;
        unlockpt(fd) ;

        while ((sfd=open(s,O_RDWR|O_NOCTTY,0)) < 0)  {
            if (errno != EINTR)  {
                goto doError ;
            }
        }
        /*
         * condition the slave for raw mode operation.
         */
        while (tcgetattr(sfd,&termios) < 0)  {
            if (errno != EINTR)  {
                goto doError ;
            }
        }
        termios.c_iflag &= ~(IGNBRK|BRKINT|PARMRK|ISTRIP
                                |INLCR|IGNCR|ICRNL|IXON);
        termios.c_oflag &= ~OPOST;
        termios.c_lflag &= ~(ECHO|ECHONL|ICANON|ISIG|IEXTEN);
        termios.c_cflag &= ~(CSIZE|PARENB);
        termios.c_cflag |= CS8;

        while (tcsetattr(sfd,TCSANOW,&termios) < 0)  {
            if (errno != EINTR)  {
                goto doError ;
            }
        }
        while (unlink(sLinkName) < 0)  {        /* blow away any existing link */
            if (errno == ENOENT)  {             /* none there - OK */
                break ;
            }
            else if (errno != EINTR)  {
                goto doError ;
            }
        }
        while (symlink(s,sLinkName) < 0)  {
            if (errno != EINTR)  {
                int iErrno ;
doError: ;                
                iErrno = errno ;
                if (fd >= 0)  {
                    while (close(fd) < 0)  {
                        if (errno != EINTR)  {
                            break ;
                        }
                    }
                }
                if (sfd >= 0)  {
                    while (close(sfd) < 0)  {
                        if (errno != EINTR)  {
                            break ;
                        }
                    }
                }
                return(SERVSTAT_TO_RETCODE(iErrno)) ;
            }
        }
        pIoControl->AuxFd = sfd ;
        return(rCsUnixOpenHandle(pIoControl,fd)) ;
    }

#endif

    else  {
        while ((fd=open(pIoControl->pFileInfo->sFileName,
            O_RDWR|O_NONBLOCK)) == -1)  {
            if (errno == EINTR)  {              /* interrupted system call */
                continue ;
            }
            return(SERVSTAT_TO_RETCODE(errno)) ;
        }
#if defined(__linux__)
        /*
         * set IsDio flag based on rdev of file.
         */
        pIoControl->Flags.bIsDio =
            bCSUIsDioDevice(pIoControl->pFileInfo->sFileName) ;
#endif
        return(rCsUnixOpenHandle(pIoControl,fd)) ;
    }
}

RETCODE
rCsUnixCloseFile(
    IO_CONTROL  *pIoControl
){
/*
 * this is a no-op - the actual work is done in FreeIoc.
 */

if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"rCsUnixCloseFile(%p)\n",pIoControl) ;
}
    return(CS_RETCODE_SUCCESS) ;
}

RETCODE
rCsUnixDuplicateFile(
    IO_CONTROL  *pIoControl
){
/*
 * this routine is called from rCsDupCsFile to prepare a newly created
 * I/O control block for I/O to the device.
 */
    return(rCsUnixOpenHandle(pIoControl,pIoControl->pDupIoControl->Fd)) ;
}

void
vCsUnixConnectDone(
    IO_CONTROL  *pIoControl
){
    unsigned short SockError ;
    int GSError ;
    socklen_t SockErrLen = sizeof SockError ;

    GSError = getsockopt(pIoControl->Fd,SOL_SOCKET,SO_ERROR,
        (void *)&SockError,&SockErrLen) ;
if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"Connect done w/SO_ERROR=%d, GSOerr=%d, errno=%d, errlen=%d\n",
        SockError,GSError,errno,SockErrLen) ;
}
    /*
     * clear any pending handlers.
     */
    vCsUnixAwaitEvent(CS_UIO_HANDLER_READ,pIoControl,NULL) ;
    vCsUnixAwaitEvent(CS_UIO_HANDLER_WRITE,pIoControl,NULL) ;

    vCsUnixNonBlockingTCPOpenDone(pIoControl,SERVSTAT_TO_RETCODE(SockError)) ;
}

void
vCsUnixConReceived(
    IO_CONTROL  *pIoControl
){
/*
 * called when something connects to a socket we're listening on.  accepts
 * the connection and conditions socket for read/write I/O.
 */
    unsigned short SockError ;
    socklen_t SockErrLen = sizeof SockError ;
    int         AccSocket ;
    struct      sockaddr ConAddr ;
    socklen_t   iAddrLen ;

    getsockopt(pIoControl->Fd,SOL_SOCKET,SO_ERROR,
        (void *)&SockError,&SockErrLen) ;
    iAddrLen = sizeof ConAddr ;
    AccSocket = accept(pIoControl->Fd,
        (struct sockaddr *)&ConAddr,&iAddrLen) ;
if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"Listen done w/SO_ERROR = %d, AccSocket = %d\n",
        SockError,AccSocket) ;
}
    vCsUnixAwaitEvent(CS_UIO_HANDLER_READ,pIoControl,NULL) ;
    if (AccSocket != INVALID_SOCKET)  {     /* we have a new socket */

        vRemoveSelectList(pIoControl) ;     /* remove listening socket */
                                            /* from the select list */

        while (close(pIoControl->Fd) == -1)  {  /* try closing */
            if (errno == EINTR)  {          /* interrupted system call */
                continue ;
            }
            break ;
        }
        pIoControl->ReadFd = AccSocket ;
        pIoControl->WriteFd = AccSocket ;
        pIoControl->Fd = AccSocket ;

        vAddSelectList(pIoControl) ;        /* put accepting socket */
                                            /*  on the select list */

        vCsUnixNonBlockingTCPOpenDone(pIoControl,
            rCsUnixSetupSocket(AccSocket)) ;
    }
    else  {
        vCsUnixNonBlockingTCPOpenDone(pIoControl,
            SERVSTAT_TO_RETCODE(errno)) ;
    }
}

RETCODE
rCsUnixTCPConListen(
    IO_CONTROL  *pIoControl
){
/*
 * this routine performs the actual connect or listen operation once all
 * address information has been resolved.
 */
    int         Error ;
    CS_NET_FILE_INFO *pNetInfo = pIoControl->pvProcessSpecificImpureData ;
    struct sockaddr_in *pSockAddr = pNetInfo->pvAddr ;
    int         Socket = pNetInfo->Socket ;
    RETCODE     rc ;

    if (!CS_SUCCESS(rc=rCsUnixOpenSocket(
        pIoControl,Socket,pNetInfo->uwFlags)))  {   /* can't open socket */
        return(rc) ;                                /* so we lose */
    }
    pNetInfo->Socket = INVALID_SOCKET ;     /* socket now owned by I/O ctl */
    if (pNetInfo->bConnect)  {      /* if we're making a connection */
        while (connect(Socket,(struct sockaddr *)pSockAddr,
            sizeof *pSockAddr) != 0)  {
            if (errno == EINTR)  {      /* ignore EINTR */
                continue ;
            }
            if ((Error = NetError) != EINPROGRESS)  {
                return(SERVSTAT_TO_RETCODE(Error)) ;
            }
            break ;
        }
        vCsUnixAwaitEvent(CS_UIO_HANDLER_WRITE,pIoControl,vCsUnixConnectDone) ;
    }
    else  {                         /* nope, we're listening for one */
        while (bind(Socket,(struct sockaddr *)pSockAddr,
            sizeof *pSockAddr) != 0)  {
            if (errno == EINTR)  {
                continue ;          /* ignore EINTR */
            }
            Error = NetError ;
            return(SERVSTAT_TO_RETCODE(Error)) ;
        }
        while (listen(Socket,1) != 0)  {
            if (errno == EINTR)  {
                continue ;          /* ignore EINTR */
            }
            Error = NetError ;
            return(SERVSTAT_TO_RETCODE(Error)) ;
        }
        vCsUnixAwaitEvent(CS_UIO_HANDLER_READ,pIoControl,vCsUnixConReceived) ;
    }
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)) ;
}

static void
vCsUnixResolveReply(
    CSU_EVENT_MSG *pMsg,
    IO_CONTROL *pIoControl
){
/*
 * called when a reply is received from a resolver process.
 */
    CS_NET_FILE_INFO *pNetInfo ;
    struct sockaddr_in *pSockAddr ;
    RETCODE     rc ;

    EINTR_CHECK(waitpid(pMsg->Pid,NULL,0)) ;

#if 0
    if (pMsg->Pid != pIoControl->ResolvePid)  { /* from wrong pid! */
        CS_CLPRINTF("CSUIO: Resolver reply from wrong pid %lu!!\n",
            (unsigned long)pMsg->Pid) ;
        return ;
    }
#endif

    pNetInfo = pIoControl->pvProcessSpecificImpureData ;
    if (pNetInfo == NULL)  {
        fprintf(stderr,"NULL pNetInfo for %p\n",pIoControl) ;
        fflush(stderr) ;
        return ;
    }
    pSockAddr = pNetInfo->pvAddr ;
if (iDebugLevel & CSUDBG_1)  {
    fprintf(stderr,"Resolve done addr of %s is %08lX, RC = %08lX\n",
        pNetInfo->psKeyword[NETKEY_HOSTNAME],pMsg->lAddr,pMsg->rStatus) ;
}
    pIoControl->ResolvePid = 0 ;            /* clear out resolver pid */
    if (!CS_SUCCESS(pMsg->rStatus))  {      /* resolution failed */
        vCsUnixNonBlockingTCPOpenDone(pIoControl,pMsg->rStatus) ;
        return ;
    }
/*
 * after all of that crap, now we are ready to take care of finishing the
 * remainder of our non-blocking TCP open!!  the host address has come back
 * in pMsg->lAddr, so we want to move that into the sockaddr structure and
 * finish by transferring control into ConListen.  if ConListen returns a
 * non-success indication, the open is done (fails).  otherwise the open
 * is not done (continues).
 */
    pSockAddr->sin_addr.s_addr = pMsg->lAddr ;  /* store address */
    if (!(CS_SUCCESS(rc=rCsUnixTCPConListen(pIoControl))))  {
        vCsUnixNonBlockingTCPOpenDone(pIoControl,rc) ;
    }
}

static void
vCsUnixResolvePipeReadDone(
    IO_CONTROL *pPipeIoControl
){
    // unused parameter
    (void)pPipeIoControl;
    
    IO_CONTROL *pIoControl ;
    CSU_EVENT_MSG *pMsg = &ResolveEvent ;

#if defined(UNIX_RESOLVE_DEBUG)
    fprintf(stderr,"Resolve read done.\n") ;
    fflush(stderr) ;
#endif
    pIoControl = pEventIoControl(pMsg) ;
    if (pIoControl != NULL)  {
        vCsUnixResolveReply(pMsg,pIoControl) ;
    }
    rCsUnixReadResolvePipe() ;
}

static RETCODE
rCsUnixReadResolvePipe(
    void
){
    IO_CONTROL *pIoControl ;

    pIoControl = pCsCvt->pArcsFiles[pCsCvt->ResolveReplyFile]
        .pIoControl ;
    /*
     * queue an internal read.
     */
    CsUnixQueueIo(CS_UIO_HANDLER_READ,pIoControl,&ResolveEvent,
        sizeof ResolveEvent) ;

if (iDebugLevel & CSUDBG_RESOLVE)  {
    fprintf(stderr,"Queued read on resolver pipe.\n") ;
}
    return(CS_RETCODE_SUCCESS) ;
}

static RETCODE
rCsUnixCreateResolvePipe(
    void
){
    IO_CONTROL *pIoControl ;

    if ((pCsCvt->ResolveReplyFile=CsIoOpen("",Read,CSIO_PIPE)) != 0)   {
        rCsIoControl(pCsCvt->ResolveReplyFile,
            CSIOCTL_SET(CSIOCTL_BLOCKING),0,0) ;    /* nonblocking */
        pIoControl = pCsCvt->pArcsFiles[pCsCvt->ResolveReplyFile]
            .pIoControl ;
        pCsCvt->ResolvePipeWriteFd = pIoControl->WriteFd ;
        _IOPB(pIoControl).vIoComplete = vCsUnixResolvePipeReadDone ;
if (iDebugLevel & CSUDBG_RESOLVE)  {
        fprintf(stderr,"I/O completion routine is %p\n",
            _IOPB(pIoControl).vIoComplete) ;
}
    }
    else   {              /* this is a bad problem */
        fprintf(stderr,"%lu: async resolver can't CsIoOpen /dev/null\n",
            (long)getpid()) ;
        exit(10) ;
    }
    return(CS_RETCODE_SUCCESS) ;
}

static RETCODE
rCsUnixResolve(
    IO_CONTROL          *pIoControl
){
/*
 * called when we need to resolve a name-address binding for an async TCP
 * open.  fork the required process, set up for receiving the reply, and
 * bail.
 */
    RETCODE rc ;
    CSU_EVENT_MSG Msg ;
    struct      hostent *pHostEnt ;
    pid_t       ParentPid ;
    int         Error ;
    CS_NET_FILE_INFO *pNetInfo = pIoControl->pvProcessSpecificImpureData ;

if (iDebugLevel & CSUDBG_RESOLVE)  {
    fprintf(stderr,"Resolver called.\n") ;
}
    if (pCsCvt->ResolveReplyFile == 0)  {
        rc = rCsUnixCreateResolvePipe() ;
        if (!CS_SUCCESS(rc))  {
            return(rc) ;
        }
if (iDebugLevel & CSUDBG_RESOLVE)  {
        fprintf(stderr,"Created resolve reply pipe file %d\n",
            pCsCvt->ResolveReplyFile) ;
}
    }
    Msg.iArg = pIoControl->FileNo ;         /* set file number */
    ParentPid = getpid() ;                  /* set pid for child's Send() */

    vCsUnixForkSetup() ;

    while ((pIoControl->ResolvePid=fork()) == -1)  {   /* fork failed */
        if (errno == EINTR)  {
            continue ;
        }
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    if (pIoControl->ResolvePid == 0)  {     /* fork worked, we're child */
        close(pEventIoControl(&Msg)->ReadFd) ;  /* close read side */
if (iDebugLevel & CSUDBG_RESOLVE)  {
        fprintf(stderr,"Resolver looking up '%s'\n",
            pNetInfo->psKeyword[NETKEY_HOSTNAME]) ;
}
        pHostEnt = gethostbyname(pNetInfo->psKeyword[NETKEY_HOSTNAME]) ;
        if (pHostEnt == NULL)  {            /* hostname lookup error */
            Error = NetError ;
            Msg.rStatus = rCsTCPMapHostError(Error) ;   /* map status */
        }
        else  {
            Msg.Pid = getpid() ;
            Msg.lAddr =
                *((long *)pHostEnt->h_addr_list[0]) ;   /* copy first address */
            Msg.rStatus = RETURN_CODE(CS_STATUS_SUCCESS,
                                      CS_REASON_UNSPECIFIED) ;
        }
if (iDebugLevel & CSUDBG_RESOLVE)  {
        fprintf(stderr,"Sending reply to pid %lu\n",
            (unsigned long)ParentPid) ;
}
        while (write(pCsCvt->ResolvePipeWriteFd,&Msg,sizeof Msg) == -1)  {
            if (errno == EINTR)  {
                continue ;
            }
            break ;
        }
if (iDebugLevel & CSUDBG_RESOLVE)  {
        fprintf(stderr,"resolve write status is %d\n",errno) ;
}
        exit(0) ;                           /* we be gone */
    }
    /*
     * bail to await the message coming from the resolver process.
     */
    return(rCsUnixReadResolvePipe()) ;
}

RETCODE
rCsNonBlockingTCPOpen(
    IO_CONTROL          *pIoControl
){
    RETCODE     rc ;
    CS_NET_FILE_INFO *pNetInfo = (CS_NET_FILE_INFO *)pIoControl->
        pvProcessSpecificImpureData ;   /* pick up NetInfo pointer */
    struct sockaddr_in *pSockAddr = pNetInfo->pvAddr ;  /* get sock addr ptr */
/*
 * this routine is called from rCsTCPOpen when CSIO_ASYOPEN is set in the
 * uwFlags argument of a CsIoOpen call for a TCP network file.  the socket
 * has already been allocated, and is in pNetInfo->Socket.  pNetInfo has
 * also been populated with the parsed representation of the requested
 * file name.  the two fields of interest are the host name and the port.
 *
 * the main job of this routine is to fill in the sockaddr structure with
 * the appropriate information, and also to worry about the need for name
 * resolution.
 */
    if (!CS_SUCCESS(rc=rCsGetEventNumber(&_IOPB(pIoControl).uwEventFlag)))  {
        return(rc) ;                        /* no event - we lose */
    }
    _IOPB(pIoControl).Flags.bFreeEventOnClose = TRUE ;
    if (pNetInfo->psKeyword[NETKEY_HOSTNAME][0] != 0)  {
        pNetInfo->bConnect = TRUE ;         /* we're doing a connect */
        if (!isdigit(pNetInfo->psKeyword[NETKEY_HOSTNAME][0]))  {
            return(rCsUnixResolve(pIoControl)) ;    /* initiate resolution */
        }
        else  {                             /* not a name, its an address */
            pSockAddr->sin_addr.s_addr =
                inet_addr(pNetInfo->psKeyword[NETKEY_HOSTNAME]) ;
        }
    }
    else  {                                 /* no host - we're listening */
        pSockAddr->sin_addr.s_addr = INADDR_ANY ;
    }
    return(rCsUnixTCPConListen(pIoControl)) ;   /* go make connection! */
}

#if defined(__QNX4__)

void
vCsQnxDebugMessage(
    pid_t   *pPid,
    CSU_EVENT_MSG   *pMsg
){
    char *pcDebugBuffer = pMsg->pcDebugMsg ;
    pid_t *pTempPid;

    pTempPid = pPid; /* Quiet the Compiler Warnings */
/*
 * this routine is called whenever a debug message is Receive'd.  it decodes
 * the enclosed message and takes appropriate action.
 */
if (iDebugLevel & CSUDBG_DBG)  {
    fprintf(stderr,"Debug: %c%c%c%c\n",pcDebugBuffer[0],pcDebugBuffer[1],
        pcDebugBuffer[2],pcDebugBuffer[3]) ;
}
    vCsAlterDebugStates(pcDebugBuffer) ;
}

#endif  /* QNX */

#if 0
static void
vCsUnixDebugRead(
    IO_CONTROL  *pIoControl
){
    char sBuf[128] ;
    int n ;
/*
 * POSIX rules state that pipe writes of less than maximum pipe buffer
 * size make it as a single atomic read.  This size is not a constant, but
 * usually it is PAGE_SIZE, or PIPE_BUF_MAX, or PIPE_SIZE - anyway, it is
 * around 4096 bytes - and we expect only about 4 bytes.  SO - we ASSUME
 * that a write to this pipe can be read as an atomic unit and so we care
 * only about the first 4 bytes of each "burst" of data.  also, we assume
 * that EOFs can be safely ignored - ie, they will not put us into a spin
 * loop when a "client" closes.
 *
 * all of this has been tested on (at least) RH 7.3 - S. Freyder 2003/03/30
 * and on QNX 4.25E.
 */
    do  {
        while ((n=ioc_read(pIoControl,sBuf,sizeof sBuf-1)) < 0)  {
            if (errno == EINTR)  {
                continue ;
            }
            break ;
        }
        if (n > 0)  {
            sBuf[n] = 0 ;
            CS_CLPRINTF("Debug: %s\n",sBuf) ;
            vCsAlterDebugStates(sBuf) ;
        }
    } while (n >= 0) ;
    vCsUnixAwaitEvent(CS_UIO_HANDLER_READ,pIoControl,vCsUnixDebugRead) ;
}
#endif

void
vCsUnixInit0(
    void
){
#if defined(__QNX4__)
    /*
     * for QNX, register handlers for the CS-supported asynchronous events.
     * these are read-ready, write-done, and timer expiration.  also, plug
     * in a handler for SIGIO.
     */
    if (iCsQnxRegisterHandler(vCsQnxDebugMessage) != CS_HANDLER_DEBUG)  {
        CS_LPRINTF("QNX debug message init failed!\n") ;
        exit(99) ;
    }
#endif

}

RETCODE
rCsUnixInit(
    void
) {
/*
 * this routine is called from CsInit to perform any one-time Unix-specific
 * initialization activities.
 */
    char *s ;

/*
 * a write to a disconnected socket generates a SIGPIPE (broken pipe) instead
 * of a SIGIO.  we must ignore this signal, otherwise we never return from
 * the failing write() call.
 */
    signal(SIGPIPE,SIG_IGN) ;

#if defined(USE_PSELECT)
    sigfillset(&SigAllSet) ;            /* signal set containing all signals */
#endif

#if defined(__QNX4__)
    {
    CSU_EVENT_MSG   Msg ;               /* message delivered on SIGIO */

    s = getenv("CSIO_SINGLE_EVENT_DISPATCH") ;
    if (s != NULL)  {
        if (atoi(s) != 0)  {
            bCSUSingleEventDispatch = TRUE ;
        }
    }

    pCsCvt->iQnxReadEvent = iCsQnxRegisterHandler(vCsQnxReadReady) ;
    pCsCvt->iQnxWriteEvent = iCsQnxRegisterHandler(vCsQnxWriteDone) ;
    pCsCvt->iQnxTimerEvent = iCsQnxRegisterHandler(vCsQnxTimerExpired) ;

    Msg.Id = iCsQnxRegisterHandler(vSelectHandler) ;  /* register handler */
    if (!bCsQnxCreateEvent(&Msg,&SigIoEvent))   {
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }

#if QNX_DEBUG_PROXY
    fprintf(stderr,"SIGIO proxy = %lu\n",SigIoEvent) ;
#endif
    signal(SIGIO,vSigIoHandler) ;
    }

#endif

    if ((s=getenv("CSIO_DEBUG")) != NULL)  {
        iDebugLevel = atoi(s) ;
    }


#if defined(SIGNALS_NORMALLY_BLOCKED)
    vCsUnixSetSignals(FALSE) ;          /* turn off SIGIO, others */
#endif

#if 0
/*
 * create the debug FIFO, open a file handle to it, and set up
 * an internal read handler to field the incoming data.  if we are not able
 * to do any of this, then we die.
 */
    {
        RETCODE rc ;
        char sFifoName[256] ;
        CS_FILE fDebug ;
        IO_CONTROL *pIoControl ;

        sprintf(sFifoName,
            "%s__cs_debug_%s",pCsCvt->sLockPrefix,sCsGetTaskId()) ;
        sCsStrToLower(&sFifoName[strlen(pCsCvt->sLockPrefix)]) ;
        while (mkfifo(sFifoName,S_IRWXU|S_IRWXG|S_IRWXO) != 0)  {
            if (errno == EINTR)  {
                continue ;
            }
            if (errno == EEXIST)  {
                break ;
            }
            CS_LPRINTF("CSU: mkfifo(%s) failed errno = %u - exiting.\n",
                sFifoName,errno) ;
            exit(99) ;
        }
        /*
         * use the canonical open code to get an I/O control block created so
         * that we can use our local I/O mechanism to read the FIFO.
         */
        rc = rCsIoOpen(sFifoName,Read,CSIO_DEVICE,&fDebug) ;
        if (!CS_SUCCESS(rc))  {
            CS_LPRINTF("Debug FIFO open status %u reason %u - exiting!\n",
                STATUS(rc),REASON(rc)) ;
            exit(99) ;
        }
        /*
         * post a read on the debug FIFO.
         */
        pIoControl = pCsCvt->pArcsFiles[fDebug].pIoControl ;
#if defined(__QNX4__)
        if (!bCsQnxSetupReadProxy(pIoControl))  {
            CS_LPRINTF("Debug FIFO read proxy setup failed - exiting!\n") ;
            exit(99) ;
        }
#endif
        CS_CLPRINTF("Debug FIFO is CS file %d\n",fDebug) ;
        vCsUnixDebugRead(pIoControl) ;
    }
#endif
    return(CS_RETCODE_SUCCESS) ;
}
