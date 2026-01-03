#ifdef FILE_PROLOG
**************************************************************************
*- File:  mhnotify.c - Message handler notification routines.
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       This file contains functions related to message receipt
*       notification.
*
*+  Contents:
*       INTERNAL vMhBlockingAst - Blocking AST routine.
*       INTERNAL rMhInitNotify  - Initialize the notification mechanism.
*       INTERNAL rMhNotifyTask  - Notify a task of message arrival.
*
*+  Revision History:
**************************************************************************
#endif

#include    "cs.h"                              /* Common Services def's */
#include    "csintrnl.h"                        /* CS internal definitions */
#include    "mhnotify.h"                        /* MH notification def's */

#ifdef VMS
#include    <descrip.h>                         /* descriptor definitions */
#include    <dvidef.h>                          /* $GETDVI definitions */
#include    <iodef.h>                           /* IO$ definitions */
#include    <ssdef.h>                           /* SS$ definitions */
#include    <unixlib.h>                         /* getpid() definition */
#include    <lib$routines.h>

static ULONGWORD    ulLocalProcessId ;          /* local process' ID */
static LONGWORD     lMhNotifyEventNumber ;      /* notify event number */
static UWORD        uwMbxChannel ;              /* mailbox channel */
#endif

#if defined(ARCS_POSIX_1)
#include <errno.h>
#endif

#if defined(WNT)
#include    <windows.h>
#include    <process.h>
#include    "csntio.h"

extern CS_CVT *pCsCvt ;
#endif

#if defined(VMS) || defined(ARCS_POSIX_1)
static void         (*vNotifyRoutine)(void *) ; /* -> notification routine */
static void         *pvNotifyParameter ;        /*  and it's parameter */

#endif

#if defined(ARCS_POSIX_1) && !defined(__QNX4__)
static CS_ACTION    MhReceiveAction ;           /* msg receipt action block */
#endif

#if defined(VMS) || defined(WNT)
/*
 * for VMS, we cache channel assignments to notification mailboxes as a
 * performance enhancement.  when the mailbox unit number is zero, it means
 * this entry is not in use.
 *
 * for NT, the tack is basically the same, except we're cacheing semaphore
 * handles.
 */
#define  N_CHAN_CACHE 8

typedef struct  {
/*
 * note that the size of this structure must be a multiple of the queue
 * address modulus.  we need a nice generic way to pad things, but none has
 * been found yet.
 *
 * for NT, there is no padding required.
 */
    QUEUE qLinkage ;                            /* queue linkage */
#if defined(VMS)
    ULONGWORD ulMbxUnit ;                       /* mailbox unit number */
    ULONGWORD ulChannel ;                       /* channel number */
#endif
#if defined(WNT)
    DWORD   dwPid ;                             /* target process' PID */
    HANDLE  hSem ;                              /* semaphore handle */
#endif
} NOTIFY_CACHE_ENTRY ;
NOTIFY_CACHE_ENTRY

#if defined(__ALPHA) || (defined(VAX) && !defined(VAXC))
  /* If this is an ALPHA, we align on a quad word and disable the compiler
    warning about this being an extension to the language so that the 
    make file does not encounter an error. */
#pragma message disable (ALIGNEXT)
    _align( QUADWORD )
    NotifyCache[N_CHAN_CACHE+1] ;    /* cache plus listhead */
#pragma message disable (ALIGNEXT)
#elif defined (VMS)
    _align( 8 )
    NotifyCache[N_CHAN_CACHE+1] ;    /* cache plus listhead */
#else
    NotifyCache[N_CHAN_CACHE+1] ;    /* cache plus listhead */
#endif

#if defined(VMS)
static void vMhAttentionAst(void) ;

#ifdef INTERNAL_PROLOG
***************************************************************************
*-  Name:  vMhAttentionAst - Attention AST routine.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       void
*       vMhAttentionAst(
*           void
*       ) ;
*
*-  Description:
*       Called at AST level when a read is performed on the notification
*       mailbox with a read-attention AST enabled.
*
*-  Algorithm:
*       CALL the notification routine WITH the notification parameter.
*       CALL MhEnableAttnAst to re-enable the mailbox read-attention AST.
*
*-  Implicit Inputs:
*       VMS:
*           lMhNotifyEventNumber-  Event number for internal use
*           vNotifyRoutine      -> Notification routine
*           pvNotifyParameter   -  Parameter passed to notification routine
*
*-  Implicit Outputs:
*-  Return Values:
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       VMS operating system
*-  Notes:
*+  Revision History:
***************************************************************************
#endif

static SERVSTAT
MhEnableAttnAst(
    void
){
    SERVSTAT Status ;
    static char cBuf ;
    
    Status = sys$qio(
              lMhNotifyEventNumber,
              uwMbxChannel,
              IO$_READVBLK,
              0,
              vMhAttentionAst,0,
              &cBuf,1,0,0,0,0
              ) ;
    return(Status) ;
}

static void
vMhAttentionAst(
    void
){
    SERVSTAT        Status ;                    /* system service status */

    (*vNotifyRoutine)(pvNotifyParameter) ;      /* call notification routine */
    MhEnableAttnAst() ;                         /* re-enable attention AST */
}

#endif  /* defined(VMS) */

#if defined(WNT)

void
vMhFormatSemName(
    DWORD   dwPid,
    char    *sSemName
){
/*
 * this routine converts the specified PID to a semaphore name string.
 */
    sprintf(sSemName,"ARCS_%s_%lu",pCsCvt->sMhSharedMemoryName,
        (unsigned long)dwPid) ;
}

#endif  /* defined(WNT) */

#endif  /* defined(VMS)||defined(WNT) */

#if defined(ARCS_POSIX_1)

#if !defined(__QNX4__)

void
vMhPosixNotify(
    int SignalNumber
) {
    // unused parameter
    (void)SignalNumber;
    
    vCsUnixQueueWaitAction(&MhReceiveAction,vNotifyRoutine,pvNotifyParameter) ;
}

#else /* QNX */

void
vMhQnxNotify(
    pid_t  *Pid,
    CSU_EVENT_MSG *pMsg
) {
    pid_t *pTempPid;
    CSU_EVENT_MSG *pTempMsg;
    pTempPid = Pid; pTempMsg = pMsg; /* Quiet the Compiler Warnings */

    (*vNotifyRoutine)(pvNotifyParameter) ;
}

#endif /* !QNX */
#endif /* ARCS_POSIX_1 */

#ifdef INTERNAL_PROLOG
***************************************************************************
*-  Name:  rMhInitNotify - Initialize MH notification mechanism for a task.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rMhInitNotify(
*           MH_NOTIFY_INFO  *pNotifyInfo,           /* I  -> notify info. */
*           void    (*vNotificationRoutine)(void *),/* I  -> notify rtn. */
*           void    *pvNotificationParameter        /* I  notification param. */    
*       ) ;
*
*-  Description:
*       Initializes the notification mechanism and the specified notification
*       information so that the calling task can be notified of future SENDs.
*
*-  Algorithm:
*       NOS:
*           Store notification routine address and parameter into the
*           notification information.
*           CALL ''wNOSGetTaskId'' WITH zero, and a pointer to
*               the task ID member of the notification information.
*           RETURN ''RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)''.
*       VMS:
*           CALL ''LIB$GET_EF'' with a pointer to a LONGWORD to receive an
*               event flag number.
*           IF no event flag was available THEN
*               RETURN ''RETURN_CODE(CS_STATUS_ERROR,CS_REASON_NO_EVENT)''.
*           ENDIF.
*           Save the event flag as ''MH notify event number''.
*           Get the PID of the requesting process and save in static storage.
*           Copy the PID into the notification information.
*           Save the notification routine pointer and parameter in static
*               storage.
*           Build a fixed string descriptor for the PID in static storage.
*           CALL ''SYS$ENQW'' with the ''lock request EFN'', a lock mode of
*               LCK$K_EXMODE, flags of LCK$M_NODLCKBLK, a pointer to a
*               lock status block, a pointer to the PID descriptor, a pointer
*               to ''vMhBlockingAst'', an AST parameter whose value is a pointer
*               to the lock status block, a null argument, an access mode
*               of 0, and a parent lock id of 0.
*           IF the lock request failed THEN
*               CALL ''LIB$FREE_EF'' with the lock request EFN to free the flag.
*               RETURN ''SERVSTAT_TO_RETCODE(status from SYS$ENQW)''.
*           ENDIF.
*
*-  Implicit Inputs:
*-  Implicit Outputs:
*       NOS:
*           pNotifyInfo->
*               vNotifyRoutine      -> Notification routine
*               pvNotifyParameter   -  Parameter passed to notification routine
*               ulTaskId            -  The local task ID
*       VMS:
*           vNotifyRoutine          -> Notification routine
*           pvNotifyParameter       -  Parameter passed to notification routine
*-  Return Values:
*       CS_STATUS_SUCCESS:
*                                   -  Success.  The process will be
*                                      notified of future SENDs.
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       NOS
*       VMS - SYS$CREMBX, LIB$GET_EF
*-  Notes:
*+  Revision History:
***************************************************************************
#endif

RETCODE
rMhInitNotify(
    MH_NOTIFY_INFO  *pNotifyInfo,               /* I  -> notification info. */
    void    (*vNotificationRoutine)(void *),    /* I  -> notify routine. */
    void    *pvNotificationParameter            /* I  notification param. */
){
#ifdef NOS
    pNotifyInfo->vNotifyRoutine = vNotificationRoutine ;
    pNotifyInfo->pvNotifyParameter = pvNotificationParameter ;
    wNOSGetTaskId((CHAR *)0,&(pNotifyInfo->ulTaskId)) ; /*  and task ID */
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)) ;
#endif  /* NOS */

#if defined(ARCS_POSIX_1) && !defined(__QNX4__)
/*
 * here we set up a signal handler for the selected MH_NOTIFY_SIGNAL which
 * will trigger the notification process.  all signals are (temporarily)
 * blocked during the execution of the specified handler (vMhPosixNotify).
 * note that it is important that we not store our PID in the notify info
 * until after we have set up our signal handler.  this avoids a potentially
 * nasty problem that would result if another task sent us a message between
 * the time we stored our PID and when we set up the signal handler.  the
 * delivery of MH_NOTIFY_SIGNAL at that time would blow us out of the water!
 */
    struct sigaction SigAct ;
    
    vNotifyRoutine = vNotificationRoutine ;     /* save notification routine */
    pvNotifyParameter = pvNotificationParameter ;   /*  and parameter */
    SigAct.sa_handler = vMhPosixNotify ;
    sigfillset(&SigAct.sa_mask) ;
    if (sigaction(MH_NOTIFY_SIGNAL,&SigAct,NULL) == -1)   {
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    pNotifyInfo->ProcessId = getpid() ;
    return(CS_RETCODE_SUCCESS) ;
#endif

#if defined(__QNX4__)

/*
 * for QNX, we use a proxy to deliver MH notifications.  this is registered via
 * the CS-provided interface to QNX proxies.
 */
    CSU_EVENT_MSG Msg ;
    
    vNotifyRoutine = vNotificationRoutine ;     /* save notification routine */
    pvNotifyParameter = pvNotificationParameter ;   /*  and parameter */
    Msg.Id = iCsQnxRegisterHandler(vMhQnxNotify) ;  /* register handler */
    if (!bCsQnxCreateEvent(&Msg,&pNotifyInfo->ProcessId))   {
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    return(CS_RETCODE_SUCCESS) ;

#endif /* QNX */

#ifdef VMS
    SERVSTAT    Status ;                        /* system service status */
    int i ;
    static LONGWORD    lUnit ;                  /* resulting mailbox unit */
    static struct  {
    UWORD uwLength ;
    UWORD uwCode ;
    char *buf ;
    int *length_return ;
    } DviList[] =  {
        { sizeof lUnit,DVI$_UNIT,(char *)&lUnit,(int *)0 }, /* get unit # */
        { 0,0,0,0 }                             /* list terminator */
    } ;

    /*
     * initialize the channel cache.  initialize the listhead and fill the
     * list with the statically allocated entries.
     */
    QUEUE_INIT(NotifyCache) ;                   /* initialize the listhead */
    for (i=1 ; i<=N_CHAN_CACHE ; i++)   {       /* for each entry */
        Q_INSERT_FIFO_HEAD(NotifyCache,&NotifyCache[i]) ;   /* insert it */
    }

    lib$get_ef(&lMhNotifyEventNumber) ;         /* get an event */
    if (lMhNotifyEventNumber < 0)  {            /* if can't get one */
        return(RETURN_CODE(CS_STATUS_ERROR,     /* it's an error */
            CS_REASON_NO_EVENT)) ;              /* because no event avail. */
    }

    Status = sys$crembx(0,&uwMbxChannel,1,1,0xf000,0,0,0) ;
    if (!(Status&1))   {                        /* if can't create mailbox */
        return(Status) ;                        /* then yield error status */
    }

    Status = sys$getdviw(
             lMhNotifyEventNumber,
             uwMbxChannel,
             0,
             DviList,
             0,0,0,0) ;
    if (!(Status&1))   {                        /* if can't create mailbox */
        return(Status) ;                        /* then yield error status */
    }
    pNotifyInfo->ulMbxUnit = (ULONGWORD)lUnit ; /* store mailbox unit */

    ulLocalProcessId = getpid() ;               /* get local process' ID */
    pNotifyInfo->ulProcessId = ulLocalProcessId ;   /* store in notify info */
    vNotifyRoutine = vNotificationRoutine ;     /* save notification routine */
    pvNotifyParameter = pvNotificationParameter ;   /*  and parameter */

    Status = MhEnableAttnAst() ;                /* enable read attention AST */
    return(SERVSTAT_TO_RETCODE(Status)) ;       /* yield status */

#endif  /* VMS */

#if defined(WNT)
    HANDLE  hSem ;                              /* semaphore handle */
    char    sSemName[MAX_PATH+1] ;              /* semaphore name */
    int     i ;

    QUEUE_INIT(NotifyCache) ;                   /* initialize the listhead */
    for (i=1 ; i<=N_CHAN_CACHE ; i++)   {       /* for each entry */
        Q_INSERT_FIFO_HEAD(NotifyCache,&NotifyCache[i]) ;   /* insert it */
    }
    pNotifyInfo->ulProcessId = getpid() ;       /* set PID in notify info */
    vMhFormatSemName(pNotifyInfo->ulProcessId,sSemName) ;
    hSem = CreateSemaphore(NULL,0,1,sSemName) ; /* create the semaphore */
    if (!hSem)  {                               /* if create failed */
        return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_UNSPECIFIED)) ;
    }
    vCsNtHandleAction(hSem,vNotificationRoutine,pvNotificationParameter) ;
    return(CS_RETCODE_SUCCESS) ;

#endif  /* defined(WNT) */
}

#ifdef INTERNAL_PROLOG
***************************************************************************
*-  Name:  rMhNotifyTask - Notify a task of message arrival.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rMhNotifyTask(
*           MH_NOTIFY_INFO  *pNotifyInfo        /* I  -> notification info */
*       ) ;
*
*-  Description:
*       Triggers the notification mechanism of the task implied by the
*       specified notification information.
*
*-  Algorithm:
*       NOS:
*           CALL ''wNOSQueueAst'' WITH the task id, notification routine
*               pointer, and notification parameter.
*           RETURN ''SERVSTAT_TO_RETCODE(status from ''wNOSQueueAst'')''.
*       VMS:
*       POSIX.1:
*           Send MH_NOTIFY_SIGNAL to task specified in notification info.
*-  Implicit Inputs:
*-  Implicit Outputs:
*       Target process notification event is set.
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED       - The task has been notified
*       CS_STATUS_ERROR:
*           CS_REASON_NO_TASK           - The specified task does not exist
*           CS_REASON_UNSPECIFIED       - Unknown system error occurred
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       VMS - SYS$ENQ, SYS$DEQ
*       NOS - wNOSQueueAst
*-  Notes:
*+  Revision History:
***************************************************************************
#endif

#if defined(VMS) || defined(WNT)

static NOTIFY_CACHE_ENTRY *
FindChannel(
#if defined(VMS)
    ULONGWORD ulMbxUnit                     /* I  - mailbox unit number */
#endif
#if defined(WNT)
    DWORD   dwPid
#endif
) {
    NOTIFY_CACHE_ENTRY *pCache ;            /* -> notify cache entry */
/*
 * note that the queue is searched from tail to head because we only have
 * a remove at head function, and since we need to pull the oldest and insert
 * as newest, we need the oldest at the head, and the newest at the tail.
 */
    for (pCache=Q_GET_PREV(NotifyCache) ; pCache != NotifyCache ;
         pCache = Q_GET_PREV(pCache))   {   /* for each cache entry */
#if defined(VMS)
        if (pCache->ulMbxUnit == ulMbxUnit)   {
#endif
#if defined(WNT)
        if (pCache->dwPid == dwPid)  {
#endif
            return(pCache) ;
        }
    }
    return(NULL) ;                          /* no match found */
}

#endif /* VMS */

RETCODE
rMhNotifyTask(
    MH_NOTIFY_INFO  *pNotifyInfo                /* I  -> notification info */
){

#ifdef NOS
    return(SERVSTAT_TO_RETCODE(
        wNOSQueueAst(pNotifyInfo->ulTaskId,pNotifyInfo->vNotifyRoutine,
            pNotifyInfo->pvNotifyParameter))) ;
#endif  /* NOS */

#ifdef VMS
    SERVSTAT        Status ;                    /* system service status */
    NOTIFY_CACHE_ENTRY *pCache ;                /* -> notify cache entry */
    int iLen ;                                  /* length of name */
    struct dsc$descriptor MbxNameDesc ;         /* mailbox name descriptor */
    char sMbxBuf[32] ;                          /* mailbox buffer */
    UWORD puwIoStatus[4] ;                      /* $getdviw I/O status */
    UWORD uwChannel ;                           /* $assign channel output */
    
    if ((pCache=FindChannel(pNotifyInfo->ulMbxUnit)) == NULL)   {
        Q_REMOVE_FIFO_HEAD(NotifyCache,&pCache) ; /* remove oldest entry */
        if (pCache->ulMbxUnit != 0)   {         /* if channel is assigned */
            sys$dassgn((UWORD)pCache->ulChannel) ;  /* drop the channel */
        }
        /*
         * build device name string and descriptor, and make assignment.
         */
        sprintf(sMbxBuf,"MBA%u:%n",(int)pNotifyInfo->ulMbxUnit,&iLen) ;
        MbxNameDesc.dsc$w_length = iLen ;            /* set length */
        MbxNameDesc.dsc$b_dtype = DSC$K_DTYPE_T ;    /* text */
        MbxNameDesc.dsc$b_class = DSC$K_CLASS_S ;    /* static */
        MbxNameDesc.dsc$a_pointer = sMbxBuf ;        /* address */
        Status = sys$assign(&MbxNameDesc,&uwChannel,0,0) ;    /* assign channel */
        /*
         * if the assign flew, then insert the entry at the tail of the list
         * which makes it the MRU entry.  if it failed, then zero the ulMbxUnit
         * field (marking no channel assigned), and insert at the head of the
         * list which makes it the LRU entry, and bail out (we fail to notify
         * the receiver task in this case).
         */
        if (Status&1)   {                       /* if channel assigned */
            pCache->ulChannel = uwChannel ;     /* store channel */
            pCache->ulMbxUnit = pNotifyInfo->ulMbxUnit ; /* and mbx unit # */
            Q_INSERT_FIFO_TAIL(NotifyCache,pCache) ;    /* now the newest */
        }
        else   {
            pCache->ulMbxUnit = 0 ;             /* no channel assigned */
            Q_INSERT_FIFO_HEAD(NotifyCache,pCache) ;    /* now the oldest */
            if (Status == SS$_NOSUCHDEV)  { /* if no device */
                Status = SS$_NORMAL ;       /* that's fine - task is inactive */
            }
            return(SERVSTAT_TO_RETCODE(Status)) ;      /* bail w/error */
        }
    }
    /*
     * at this point, we have pCache->ulChannel assigned to the appropriate
     * mailbox device.  issue a one byte write with the no-wait flag set to
     * kick the read-completion AST in the receiver task.  if this fails, it
     * is probably because the receiver has not yet run to reissue a previously
     * completed read - no problem.
     */
    Status = sys$qiow(
              lMhNotifyEventNumber,
              (UWORD)pCache->ulChannel,
              IO$_WRITEVBLK|IO$M_NOW|IO$M_NORSWAIT,
              puwIoStatus,
              0,0,
              sMbxBuf,1,0,0,0,0
              ) ;
    if (Status&1)   {
        Status = puwIoStatus[0] ;
    }
    if (Status == SS$_MBFULL)  {    /* we expect this occaisionally */
        Status = SS$_NORMAL ;       /*  and it's normal */
    }
    return(SERVSTAT_TO_RETCODE(Status)) ;       /* yield RETCODE */

#endif  /* VMS */

#if defined(WNT)
    NOTIFY_CACHE_ENTRY *pCache ;
    HANDLE  hSem ;
    char    sSemName[MAX_PATH+1] ;

    if (pNotifyInfo->ulProcessId == 0)  {   /* if task not active */
        return(CS_RETCODE_SUCCESS) ;        /* then bail w/success */
    }
    if ((pCache=FindChannel(pNotifyInfo->ulProcessId)) == NULL)   {
        Q_REMOVE_FIFO_HEAD(NotifyCache,&pCache) ; /* remove oldest entry */
        if (pCache->hSem != 0)   {          /* if there is an open handle */
            CloseHandle(pCache->hSem) ;     /* close it */
        }
        vMhFormatSemName(pNotifyInfo->ulProcessId,sSemName) ;
        hSem = OpenSemaphore(SEMAPHORE_MODIFY_STATE,FALSE,sSemName) ;
        /*
         * if the open flew, then insert the entry at the tail of the list
         * which makes it the MRU entry.  if it failed, then zero the hSem
         * field (marking no handle open), and insert at the head of the
         * list which makes it the LRU entry, and bail out (we fail to notify
         * the receiver task in this case).
         */
        if (hSem != NULL)  {                /* if semaphore opened */
            pCache->hSem = hSem ;           /* store channel */
            pCache->dwPid = pNotifyInfo->ulProcessId ;  /* and PID */
            Q_INSERT_FIFO_TAIL(NotifyCache,pCache) ;    /* now the newest */
        }
        else  {
            pCache->hSem = 0 ;              /* no handle open */
            Q_INSERT_FIFO_HEAD(NotifyCache,pCache) ;    /* now the oldest */
            return(CS_RETCODE_SUCCESS) ;    /* ////// lie about success */
        }
    }
    /*
     * at this point, we have a valid handle in pCache->hSem.  release this
     * semaphore to wake up the target task.
     */
    ReleaseSemaphore(pCache->hSem,1,NULL) ; /* semaphore is now signalled */

    return(CS_RETCODE_SUCCESS) ;

#endif  /* defined(WNT) */

#if defined(ARCS_POSIX_1)

    if (pNotifyInfo->ProcessId == 0)  {
        return(CS_RETCODE_SUCCESS) ;
    }

#if !defined(__QNX4__)
    while (kill(pNotifyInfo->ProcessId,MH_NOTIFY_SIGNAL) < 0)   {
#else  /* QNX */
    while (Trigger(pNotifyInfo->ProcessId) == -1)   {
#endif /* !QNX */
        if (errno == EINTR)  {
            continue ;
        }
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    return(CS_RETCODE_SUCCESS) ;
#endif
   
}
