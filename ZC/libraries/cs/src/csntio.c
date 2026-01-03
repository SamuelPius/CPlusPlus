/* CS.C - CS Windows-NT I/O subsystem. */

//#define NT_DEBUG
//#define CONSOLE_DEBUG

#include    "cs.h"
#include    "csintrnl.h"
#include    "csdib.h"
#include    <winsock2.h>
#include    <process.h>
#include    "csntio.h"

#define CONSOLE_NAME "conin$"

extern CS_CVT *pCsCvt ;

#ifdef DOCUMENTATION

this file contains replacements for the CS Unix-style I/O routines for use
with Windows-NT (WNT).  this is a replacement for the CSUNIXIO.C module
which provides the equivalent functionality for Unix systems.

the CS event flags are represented by NT semaphore objects.  an array of
semaphore handles in the CVT is maintained by rCsSetEvent, rCsClearEvent, and
rCsGetEventNumber.  these routines detect the first use of a given event
number, and use the CreateSemaphore() service to create the semaphore, and
store the handle in the semaphore handle array entry associated with the
event number.  these semaphores have a maximum count value of one.  When
the count is one, the event is considered to be "set", and when the count is
zero, the event is considered to be "clear".

when vCsUnixWaitEvents is called, it uses the supplied event mask to create
an array of semaphore object handles.  this array is then passed to the
WaitForMultipleObjects() system service to perform the actual wait.  when
the wait is finished, the status is used to determine which semaphore object
satisfied the wait.  NT's design specifies that when a semaphore satisfies a
wait request, the count of the semaphore is decremented by one before
the waiting thread is released.  this does not map well into our VMS-ish view
that waiting for events does not effect the state of the event flags.  upon
return from a call to rCsWaitEvents(), ARCS applications expect to use
rCsClearEvent() to test whether a given event satisfied the wait (ie, the
return code indicates the event was previously set).  in order to compensate
for the NT behaviour, vCsUnixWaitEvents releases the semaphore which satisfied
the wait before returning control to its caller.  this changes the state of
the event from clear to set.

each open device, and each active timer has an associated thread.  for device
I/O, the thread is created during open processing.  for timers, the thread
is created when rCsUnixSetTimer detects that no thread has yet been associated
with the specified event.  device I/O threads are terminated when the
associated file is closed, and timer threads are terminated when the parent
process terminates.

communication between the parent process and the threads is via the use of
a shared data structure called a CSTCB (CS Thread Communication Block).
A pointer to a unique CSTCB is passed to each thread at creation time.  All
threads initially execute the same code, and one member of the CSTCB is a
function pointer through which the execution path of an awakened thread is
dispatched.

thread<-->parent process synchronization is via the use of semaphore objects.
one of these objects is generally the semaphore associated with the completion
event number specifed when the request the thread is handling was initiated.
the others are the thread request/reply semaphores.  these semaphores are
known only to CS, and are never manipulated by the end-user of CS.
these semaphores have a max count of one, and are referred to hereafter
as TRSEM and TCBSEM.  There is a unique TRSEM/TCBSEM for each thread, and
the associated handles are held in CSTCB members.

Following are the steps required to initiate a request:

          T=thread, R=requestor

    T: WaitForSingleObject(TRSEM)           thread blocked waiting for request
            ...
    R: WaitForSingleObject(TCBSEM)          wait for CSTCB access
    R: Store request in CSTCB
    R: ReleaseSemaphore(TRSEM)              awaken the thread
    T: Get CSTCB info, initiate request
    T: ReleaseSemaphore(TCBSEM)             release CSTCB

using this technique, the requestor and the thread need not operate in
lock-step during request initiation.  whenever the thread is available to
process a request, TCBSEM is in a signalled state.  both semaphores are
created with an initial count of zero.  when the thread begins execution, it
releases TCBSEM before entering its main request processing loop (to await
its first request).

both I/O and timer requests may be aborted by the requestor process before
they would normally have completed.  as far as the requestor process is
concerned, an abort request is processed like any other request.  however,
there are special considerations for the thread.  specifically, the thread
must be coded such that it can provide timely response to an abort even
though it may be in the middle of processing a request.  in order to
accomplish this, a thread must always include TRSEM in every call it makes to
WaitForMultipleObjects.  if the thread detects that TRSEM satisfied the wait,
it must take whatever action is appropriate to end the request ASAP, and then
release TCBSEM.

#endif

/*
 * shared object reference control.
 */
typedef struct  {
    CRITICAL_SECTION CritSec ;
    void        (*vFreeObj)(void *pvObj) ;
    int         RefCount ;
} CS_OBJREF ;

typedef struct  {
    CS_OBJREF   ObjRef ;            /* MUST be first in structure!!!! */
    IO_CONTROL  *pIoControl ;
    HANDLE      hCompleteSem ;      /* completion semaphore */
    HANDLE      hConListenMutex ;   /* connect/listen mutex */
    int         iSocket ;
} CS_ASYNC_OPEN_OBJECT ;

/*
 * CSTCB - Thread control block.
 *
 * this contains everything needed to manage the basic communication between a
 * thread and the requestor process.  thread function specific TCB structures
 * MUST have a CSTCB as their first member.
 */
typedef struct  {
    HANDLE  hThread ;               /* associated thread handle */
    HANDLE  hTRSem ;                /* TRSEM handle */
    HANDLE  hTCBSem ;               /* TCBSEM handle */
    HANDLE  hEventSem ;             /* completion event handle */
    int     (*iRoutine)(void *) ;   /* -> request routine */
} CSTCB ;

/*
 * CSTIMERTCB - TCB for a timer thread.
 */
typedef struct  {
    CSTCB   Tcb ;                   /* standard TCB */
    DWORD   dwTimerMills ;          /* timer value in milliseconds */
} CSTIMERTCB ;
/*
 * CS_REQ_INFO - Read/Write request information.
 */
typedef struct  {
/*
 * Overlapped MUST be the first member of ReqInfo beccause the I/O
 * completion routines are called with an OVERLAPPED pointer, and expect
 * that they can safely cast this to a CS_REQ_INFO pointer.
 */
    OVERLAPPED  Overlapped ;        /* overlapped I/O info  */
    DWORD       dwIoStatus ;        /* I/O status */
    CSTCB       *pTCB ;             /* back-pointer to TCB */
    
    struct  {
        unsigned bUserPktData :1 ;  /* TRUE - process packet data */
                                    /* FALSE - process packet length data */
    } Flags ;
} CS_REQ_INFO ;
/*
 * CSIOTCB - TCB for an I/O thread.
 */
typedef struct  {
    CSTCB       Tcb ;               /* standard TCB */
    IO_CONTROL  *pIoControl ;       /* -> associated I/O control block */
    IO_BUFFER   UserPktBuf ;        /* user buffer for packet mode */
    CS_REQ_INFO ReqInfo[CS_UIO_MAX_HANDLER_TYPE] ;  /* I/O request info */
    unsigned    uActiveIo ;         /* active I/O bitmap */
    int         iHandlerType ;      /* READ/WRITE */
    unsigned    uIgnoreCount ;      /* # of bytes to ignore (packet mode) */
    UWORD       uwPacketSize ;      /* pending packet size */
    unsigned    bIsConsole :1 ;     /* TRUE if a console */
    unsigned    bIgnoreInvHand :1 ; /* ignore INVALID HANDLE */
    unsigned    bPipeIoDriver :1 ;  /* pipe I/O driver */
} CSIOTCB ;

/*
 * _IOPB(x) is the IOPB lvalue associated with the I/O control block
 * pointed to by _x.
 */
#define _DIB(_x)  ((DIB *)((_x)->pvSystemSpecificImpureData))
#define _IOPB(_x) (_DIB(_x)->IOPB)
#define NetError WSAGetLastError()
/*
 * forward references.
 */
void vNtProcessReadData(CSIOTCB *pTCB) ;
void WINAPI vNtWriteDone(DWORD,DWORD,OVERLAPPED *) ;
SERVSTAT CsUnixQueueIoX(
    int iHandlerType,                       /* I -  read/write */
    IO_CONTROL *pIoControl,                 /* I -> I/O control block */
    void *pvBuffer,                         /* I -> I/O buffer */
    UWORD uwLength,                         /* I -  I/O length */
    int (*iStart)(CSTCB *)
) ;

static BOOLEAN bIsWinnt = TRUE ;
static CRITICAL_SECTION ActiveSocketSection ;
typedef struct  {
    int     iSocket ;
    int     bCloseSocket ;
} CS_ACTSOCK ;
static CS_ACTSOCK ActiveSockets[FD_SETSIZE] ;

#define DBG_PIPE_SIZE   256

/*
 * the active socket list is here to cover a race condition between the
 * time a socket is closed in order to abort an asynchronous open operation
 * and the time the associated thread actually notices that it has been
 * closed and exits.
 *
 * this list is consulted whenever a new socket is opened with socket() in
 * CSTCP.C.  if the socket is part of the active socket list, then it is
 * ignored, and the socket() call is issued again - until a socket that is
 * not part of the active socket list is returned.  whenever a socket is found
 * on the list during this socket() call loop, the socket is marked for
 * closure when it is finally removed from the active list.
 *
 * a socket is placed ON the list when it is used as the target of an
 * asynchronous open operation.  non-async sockets are never placed on this
 * list.  at the same time a socket is placed on the list, it is recorded in
 * an async open structure which is tied to the I/O control block in question.
 * there are at most two references to this async open structure, one is
 * held by the primary thread, and the other is held by the async open
 * thread.  when the file is closed, or when the async open thread terminates,
 * this structure is dereferenced and when the reference count goes to zero,
 * the socket is deleted from the active socket list.
 *
 * note that in the case of "normal" I/O operation, sockets do not "linger"
 * on the active socket list "post close".  this is because normal operation
 * has the async open thread terminating long before the primary thread
 * performs a close operation - and therefore the final reference to the
 * socket is removed before the close operation completes, and therefore the
 * socket is removed from the active list before the next possible open
 * operation.
 */

static void
vAddActiveSocket(
    int iSocket
){
    int i ;

    EnterCriticalSection(&ActiveSocketSection) ;
    for (i=0 ; i<FD_SETSIZE ; i++)  {
        if (ActiveSockets[i].iSocket == (int)INVALID_SOCKET)  {
            ActiveSockets[i].iSocket = iSocket ;
            ActiveSockets[i].bCloseSocket = FALSE ;
            break ;
        }
    }
    LeaveCriticalSection(&ActiveSocketSection) ;
}

static void
vDeleteActiveSocket(
    int iSocket
){
    int i ;

    EnterCriticalSection(&ActiveSocketSection) ;
    for (i=0 ; i<FD_SETSIZE ; i++)  {
        if (ActiveSockets[i].iSocket == iSocket)  {
            ActiveSockets[i].iSocket = (int)INVALID_SOCKET ;
            if (ActiveSockets[i].bCloseSocket)  {
                closesocket(iSocket) ;
                ActiveSockets[i].bCloseSocket = FALSE ;
            }
            break ;
        }
    }
    LeaveCriticalSection(&ActiveSocketSection) ;
}

BOOLEAN
bNtIsActiveSocket(
    int iSocket
){
    int i ;
    BOOLEAN bReturn = FALSE ;

    EnterCriticalSection(&ActiveSocketSection) ;
    for (i=0 ; i<FD_SETSIZE ; i++)  {
        if (ActiveSockets[i].iSocket == iSocket)  {
            ActiveSockets[i].bCloseSocket = TRUE ;
            bReturn = TRUE ;
            break ;
        }
    }
    LeaveCriticalSection(&ActiveSocketSection) ;
    return(bReturn) ;
}

static void
vAccessSharedObject(
    void    *pvObj
){
    CS_OBJREF *pObj = pvObj ;

    if (pObj != NULL)  {
        EnterCriticalSection(&pObj->CritSec) ;
    }
}

static void
vDeaccessSharedObject(
    void    *pvObj
){
    CS_OBJREF *pObj = pvObj ;

    if (pObj != NULL)  {
        LeaveCriticalSection(&pObj->CritSec) ;
    }
}

static void
vReferenceSharedObject(
    void    *pvObj
){
    CS_OBJREF *pObj = pvObj ;

    if (pObj != NULL)  {
        vAccessSharedObject(pObj) ;
        pObj->RefCount++ ;
        vDeaccessSharedObject(pObj) ;
    }
}

static void *
pvCreateSharedObject(
    size_t  stSize,
    void (*vFreeObj)(void *pvObj)
){
    CS_OBJREF *pObj = calloc(1,stSize) ;

    if (pObj != NULL)  {
        InitializeCriticalSection(&pObj->CritSec) ;
        pObj->vFreeObj = vFreeObj ;
        vReferenceSharedObject(pObj) ;
    }
    return(pObj) ;
}

static void
vDeleteSharedObject(
    void    *pvObj
){
    CS_OBJREF *pObj = pvObj ;

    DeleteCriticalSection(&pObj->CritSec) ;    
    free(pObj) ;
}

static void
vDereferenceSharedObject(
    void    *pvObj
){
    CS_OBJREF *pObj = pvObj ;

    if (pObj != NULL)  {
        vAccessSharedObject(pObj) ;
        pObj->RefCount-- ;
        if (pObj->RefCount <= 0)  {
            if (pObj->vFreeObj != NULL)  {
                (*(pObj->vFreeObj))(pObj) ;
            }
            else  {
                vDeaccessSharedObject(pObj) ;
                vDeleteSharedObject(pObj) ;
            }
        }
        else  {
            vDeaccessSharedObject(pObj) ;
        }
    }
}

static void
vFreeAsyncOpenObject(
    void    *pvObj
){
    CS_ASYNC_OPEN_OBJECT *pObj = pvObj ;

    if (pObj->hCompleteSem != 0 &&
        pObj->hCompleteSem != INVALID_HANDLE_VALUE)  {
        CloseHandle(pObj->hCompleteSem) ;
    }
    if (pObj->hConListenMutex != 0 &&
        pObj->hConListenMutex != INVALID_HANDLE_VALUE)  {
        CloseHandle(pObj->hConListenMutex) ;
    }
    if (pObj->iSocket != 0 &&
        pObj->iSocket != (int)INVALID_SOCKET)  {
        vDeleteActiveSocket(pObj->iSocket) ;
    }
    vDeleteSharedObject(pObj) ;
}

static BOOLEAN
bIsHostname(
    char    *sName
){
    while (*sName != 0)  {
        if ((*sName != '.') && (!isdigit(*sName)))  {
            return(TRUE) ;
        }
        sName++ ;
    }
    return(FALSE) ;
}

static void
vAsyncOpenThread(
    void    *pvParam
){
    CS_ASYNC_OPEN_OBJECT *pObj = pvParam ;
    IO_CONTROL *pIoControl = pObj->pIoControl ;
    CS_NET_FILE_INFO *pNetInfo = (CS_NET_FILE_INFO *)pIoControl->
        pvProcessSpecificImpureData ;   /* pick up NetInfo pointer */
    struct sockaddr_in SockAddr ;
    struct      hostent *pHostEnt ;
    struct      sockaddr ConAddr ;
    int         iAddrLen ;
    int Socket = pObj->iSocket ;
    int AccSocket ;
    BOOLEAN     bSuccess = FALSE ;

    /*
     * phase 1 - if we're connecting to a host name perform name
     * resolution.  we cannot be "aborted" during this phase.
     */
    memset(&SockAddr,0,sizeof SockAddr) ;
    SockAddr.sin_family = AF_INET ;
    SockAddr.sin_port = htons(
        (u_short)atoi(pNetInfo->psKeyword[NETKEY_PORT])) ;
    if (pNetInfo->psKeyword[NETKEY_HOSTNAME][0] != 0)  {
        if (bIsHostname(pNetInfo->psKeyword[NETKEY_HOSTNAME]))  {
            pHostEnt = gethostbyname(pNetInfo->psKeyword[NETKEY_HOSTNAME]) ;
            if (pHostEnt != NULL)  {    /* hostname lookup worked */
                SockAddr.sin_addr =
                    *((struct in_addr *)pHostEnt->h_addr_list[0]) ;
            }
        }
        else  {
            SockAddr.sin_addr.s_addr =
                inet_addr(pNetInfo->psKeyword[NETKEY_HOSTNAME]) ;
        }
    }
    /*
     * phase 2 - either make connection, or listen for a connection.
     */
    if (pNetInfo->psKeyword[NETKEY_HOSTNAME][0] != 0)  {
        if (connect(Socket,(struct sockaddr *)&SockAddr,
            sizeof SockAddr) == 0)  {
            bSuccess = TRUE ;
        }
    }
    else  {                         /* we're doing a listen */
        SockAddr.sin_addr.s_addr = INADDR_ANY ;
        if (bind(Socket,(struct sockaddr *)&SockAddr,
            sizeof SockAddr) == 0)  {
            if (listen(Socket,1) == 0)  {
                iAddrLen = sizeof ConAddr ;
                AccSocket = accept(Socket,
                    (struct sockaddr *)&ConAddr,&iAddrLen) ;
                if (AccSocket != INVALID_SOCKET)  {
                    vAccessSharedObject(pObj) ;
                    closesocket(Socket) ;   /* close listening socket */
                    pIoControl->hDevice = (HANDLE)AccSocket ;
                    pIoControl->hRead = (HANDLE)AccSocket ;
                    pIoControl->hWrite = (HANDLE)AccSocket ;
                    vDeaccessSharedObject(pObj) ;
                    bSuccess = TRUE ;
                }
            }
        }
    }
    /*
     * at this point, we have:
     *
     * bSuccess = T/F indication of whether socket is ready for action
     * NetError = error reason if bSuccess is FALSE.
     */
    vAccessSharedObject(pObj) ;
    if (pObj->pIoControl != NULL)  {
        if (!bSuccess)  {
            _IOPB(pIoControl).rIoStatus = SERVSTAT_TO_RETCODE(WSAGetLastError()) ;
        }
        else  {
            _IOPB(pIoControl).rIoStatus = CS_RETCODE_SUCCESS ;
        }
    }
    vDeaccessSharedObject(pObj) ;
    ReleaseSemaphore(pObj->hCompleteSem,1,NULL) ;
    vDereferenceSharedObject(pObj) ;
    _endthread() ;
}

static HANDLE
hPipeCreate(
    char    *sPipeName
){
    return(CreateNamedPipe(
        sPipeName,              // pointer to pipe name 
        PIPE_ACCESS_INBOUND,    // pipe open mode 
        PIPE_TYPE_BYTE|PIPE_READMODE_BYTE,  // pipe-specific modes 
        1,                      // maximum number of instances  
        DBG_PIPE_SIZE,          // output buffer size, in bytes 
        DBG_PIPE_SIZE,          // input buffer size, in bytes 
        100,                    // default time-out time, in milliseconds 
        NULL
    )) ;
}

static void
vDebugMsgHandler(
    void    *pvParam
){
    char Buffer[DBG_PIPE_SIZE+1] ;
    HANDLE  hPipe ;
    DWORD   nb ;
    int     in ;
    char    *s ;
    DWORD   Error ;

    strcpy(Buffer,"\\\\.\\pipe\\CS_DEBUG_") ;
    strcat(Buffer,sCsGetTaskId()) ;
    hPipe = hPipeCreate(Buffer) ;
    if (hPipe == INVALID_HANDLE_VALUE)  {
        _endthread() ;
    }
    else if (GetLastError() == ERROR_CALL_NOT_IMPLEMENTED)  {
        _endthread() ;
    }
    for (;;)  {
        while (!ConnectNamedPipe(hPipe,NULL))  {
            Error = GetLastError() ;
            if (Error == ERROR_PIPE_CONNECTED)  {
                break ;
            }
            DisconnectNamedPipe(hPipe) ;
        }
        in = 0 ;                    // nothing in there now
        /*
         * an fgets() equivalent sorta - but non-newline terminated records
         * at EOF are not processed, and we know what we're getting instead
         * of trying to use open_osfhandle() and the real fgets().
         */
        while (in < (sizeof Buffer-1))  {   // while room in buffer
            if (!ReadFile(hPipe,&Buffer[in],sizeof Buffer-1-in,&nb,NULL))  {
                break ;
            }
            in += nb ;              // # of bytes now in buffer
            Buffer[in] = 0 ;        // terminate string for strchr
            s = strchr(&Buffer[in-nb],'\n') ;  // find first newline
            if (s != NULL)  {       // found one
                *s++ = 0 ;          // zap newline, point to next record
                vCsAlterDebugStates(Buffer) ;
                in = in-(s-Buffer) ;    // length of what remains
                if (in != 0)  {         // something to shuffle
                    memmove(Buffer,s,in) ;   // shuffle up
                }
            }
        }
        if (!DisconnectNamedPipe(hPipe))  {
            fprintf(stderr,"Disconnect failed %lu\n",GetLastError()) ;
            exit(3) ;
        }
    }
    if (!CloseHandle(hPipe))  {
        fprintf(stderr,"CloseHandle failed %lu\n",GetLastError()) ;
        exit(3) ;
    }
    _endthread() ;
}

void
vCsUnixInit0(
    void
){
/*
 * this routine is called from rCsInit.  it performs one-time initializations
 * for the I/O package.
 */
    OSVERSIONINFO Version ;
    int     i ;

    Version.dwOSVersionInfoSize = sizeof Version ;
    GetVersionEx(&Version) ;
    bIsWinnt = (Version.dwPlatformId == VER_PLATFORM_WIN32_NT) ;
    if (bIsWinnt)  {
        _beginthread(vDebugMsgHandler,0,NULL) ; /* launch debugging thread */
    }
    InitializeCriticalSection(&ActiveSocketSection) ;
    for (i=0 ; i<FD_SETSIZE ; i++)  {
        ActiveSockets[i].iSocket = (int)INVALID_SOCKET ;
        ActiveSockets[i].bCloseSocket = FALSE ;
    }
}

void
vCsUnixWaitEvents(
    __CS_EVENT_T *EventMask
){
/*
 * this is the heart of the user I/O synchronization mechanism.  it is
 * called from rCsWaitEvents().  it is absolutely imperative that this
 * routine never return unless one of the events specified in ulEventMask
 * is set.
 */
    int     i ;
    HANDLE  hObject[CS_MAX_EVENT_NUMBER-CS_MIN_EVENT_NUMBER+1+
        N_HANDLE_ACTIONS] ;
    int     iNumObjects ;                   /* # of objects we'll wait on */
    int     iNumActions ;                   /* # of handle/action bindings */
    DWORD   Status ;                        /* wait status */
    CS_HANDLE_ACTION *pAction ;             /* -> handle/action entry */

    iNumObjects = 0 ;                       /* reset number of objects */
    iNumActions = pCsCvt->iNumHandleActions ; /*  and number of actions */
/*
 * insert the handle associated with each entry in the handle/action
 * binding array in the CVT.
 */
    for (i=0 ; i<iNumActions ; i++)  {      /* for each action binding */
        hObject[iNumObjects++] = pCsCvt->HandleActions[i].hObject ;
    }
/*
 * insert the handle of each event we're waiting on.
 */
    for (i=0 ; i<(CS_MAX_EVENT_NUMBER-CS_MIN_EVENT_NUMBER+1) ; i++)  {
        if (__CS_EVENT_ISSET(EventMask,i+CS_MIN_EVENT_NUMBER))  {
            hObject[iNumObjects++] = pCsCvt->hEfSemHandle[i] ;  /* add it */
        }
    }
do_wait: ;
    Status = WaitForMultipleObjects(iNumObjects,hObject,FALSE,INFINITE) ;
    /*
     * when:
     *      WAIT_OBJECT_0 <= Status < WAIT_OBJECT_0+iNumActions
     *
     * this means the handle associated with a CS-internal handle/action
     * binding has been signalled.  call the associated routine and do the
     * wait again.
     *
     * when:
     *      WAIT_OBJECT_0+iNumActions <= Status < WAIT_OBJECT_0+iNumObjects
     *
     * this indicates that CS-event (Status-WAIT_OBJECT_0) was set, and
     * we are going to return.  but first, release the associated
     * semaphore (ie, set the event again) because the wait decremented the
     * semaphore's count.  we want to make sure that an rCsClearEvent call
     * will return a "was set" indication.
     */
    if ((Status >= WAIT_OBJECT_0) &&
        (Status < (WAIT_OBJECT_0+iNumActions))) {
        pAction = &pCsCvt->HandleActions[Status-WAIT_OBJECT_0] ;
        (*pAction->vRoutine)(pAction->pvParam) ;    /* call action routine */
        goto do_wait ;                      /* do the wait again */
    }
    else if ((Status >= (WAIT_OBJECT_0+iNumActions)) &&
        (Status < (WAIT_OBJECT_0+iNumObjects)))  {
        ReleaseSemaphore(hObject[Status-WAIT_OBJECT_0],1,NULL) ;
    }
    else  {
        fprintf(stderr,"NTIO: WFMO returns %lu, error %lu\n",(long)Status,
            (long)GetLastError()) ;
        exit(10) ;
    }
}

void
vCsNtHandleAction(
    HANDLE  hObject,
    void    (*vRoutine)(void *),
    void    *pvParam
){
/*
 * this routine adds a new entry to the handle/action binding table in the
 * CVT.  if the table is full, the process is aborted.
 */
    CS_HANDLE_ACTION *pAction ;

    if (pCsCvt->iNumHandleActions < N_HANDLE_ACTIONS)  {
        pAction = &pCsCvt->HandleActions[pCsCvt->iNumHandleActions++] ;
        pAction->hObject = hObject ;
        pAction->vRoutine = vRoutine ;
        pAction->pvParam = pvParam ;
    }
    else  {
        fprintf(stderr,"NTIO: handle action table overflow!\n") ;
        exit(10) ;
    }
}

static void
vNtReleaseTCB(
    void *pTCB
){
/*
 * this routine releases the specified TCB.
 */
    ReleaseSemaphore(((CSTCB *)pTCB)->hTCBSem,1,NULL) ;
}

static void
vNtThread(
    void *pvTCB
){
    CSTCB *pTCB = (CSTCB *)pvTCB ;

#if 0
// it is unclear whether each thread needs to call WSAStartup, so for now,
// let's not do it and we'll see if anything goes wrong.
    WORD    wVer ;
    WSADATA wsaData ;

    wVer = MAKEWORD(1,1) ;              // request WinSock version 1.1
    if (WSAStartup(wVer,&wsaData) != 0)  {  // if startup failed
        printf("Socket startup failed.\n") ;
    }
#endif
    vNtReleaseTCB(pTCB) ;               /* make the TCB available */
    for (;;)  {
        WaitForSingleObject(pTCB->hTRSem,INFINITE) ;/* wait for a request */
        /*
         * when the action routine returns TRUE, it means it detected a
         * pending request, and we are holding TRSEM.
         */
        while ((*pTCB->iRoutine)(pTCB)) ;       /* process request */
    }
}

static void
vNtWaitTCB(
    void *pvTCB
){
/*
 * this routine is used to wait for the specified TCB to become available.
 * it also detects the death of the thread, and restarts it.  this routine
 * returns only when the wait is satisfied by TCBSem.
 */
    CSTCB   *pTCB = (CSTCB *)pvTCB ;
    HANDLE  hObject[2] ;
    DWORD   Status ;

    hObject[0] = pTCB->hTCBSem ;        // does not change
    for (;;)  {
        hObject[1] = pTCB->hThread ;    // thread handle changes on restart
        Status = WaitForMultipleObjects(2,hObject,FALSE,INFINITE) ;
        if (Status == WAIT_FAILED)  {
            Status = GetLastError() ;
        }
        switch (Status)  {
            case WAIT_OBJECT_0:  {      // TCB is ready
                return ;                // all is well
            }
            case WAIT_OBJECT_0+1:  {    // the thread died
                CloseHandle(pTCB->hThread) ;    // close thread handle
                // fall through
            }
            case ERROR_INVALID_HANDLE:  {   // thread handle became invalid
                pTCB->hThread = (HANDLE)_beginthread(vNtThread,0,pvTCB) ;
                break ;                 // continue waiting for TCBSem
            }
            default:  {                 // something really bad
                fprintf(stderr,"NTIO: WFSO(TCB) error = %lu\n",
                    GetLastError()) ;
                exit(10) ;
            }
        }
    }
}

static void *
pvNtCreateThread(
    int iTCBSize
){
    CSTCB *pTCB ;

    if ((pTCB=calloc(1,iTCBSize)) == NULL)  {
        fprintf(stderr,"CSNTIO: Can't alloc %d byte TCB!\n",iTCBSize) ;
        exit(10) ;
    }
    pTCB->hTRSem = CreateSemaphore(NULL,0,1,NULL) ;
    pTCB->hTCBSem = CreateSemaphore(NULL,0,1,NULL) ;
    pTCB->hThread = (HANDLE)_beginthread(vNtThread,0,pTCB) ;
/*
 * wait for the TCB - this wait will be satisfied when the thread releases
 * the TCB during initialization.  then release the TCB to set up for
 * processing the first request.
 */
    vNtWaitTCB(pTCB) ;                  /* wait for TCB (thread init done) */
    vNtReleaseTCB(pTCB) ;               /* release TCB */
    return(pTCB) ;
}

static void
vNtThreadRequest(
    CSTCB *pTCB,
    int   (*iRoutine)(CSTCB *)
){
/*
 * this routine causes the specified thread to wake up and call the specified
 * routine.
 */
    pTCB->iRoutine = iRoutine ;
    ReleaseSemaphore(pTCB->hTRSem,1,NULL) ;  /* crank up the thread */
}

RETCODE
rCsUnixCreateTimer(
    CSU_TIMER *pTimer                    /* -> timer info */
) {
/*
 * this routine creates the thread required to handle the processing of the
 * specified timer.
 */
    CSTIMERTCB *pTCB ;

    pTCB = (CSTIMERTCB *)pvNtCreateThread(sizeof *pTCB) ;
    pTimer->pvTimerTCB = pTCB ;         /* store TCB pointer in timer info */
    pTCB->Tcb.hEventSem =
        pCsCvt->hEfSemHandle[pTimer->uwEvent-CS_MIN_EVENT_NUMBER] ;
    pTimer->bTimerCreated = TRUE ;      /* remember we created the timer */
    return(CS_RETCODE_SUCCESS) ;
}

static int
iNtStartTimer(
    CSTCB   *pCSTCB
){
    CSTIMERTCB *pTCB = (CSTIMERTCB *)pCSTCB ;   /* -> our TCB */
    DWORD dwTimeout ;
    DWORD Status ;

    dwTimeout = pTCB->dwTimerMills ;    /* copy timer value from TCB */
    vNtReleaseTCB(pTCB) ;               /* release TCB */
    Status = WaitForSingleObject(pTCB->Tcb.hTRSem,dwTimeout) ;
    if (Status == WAIT_TIMEOUT)  {      /* the timer expired */
        ReleaseSemaphore(pTCB->Tcb.hEventSem,1,NULL) ;  /* set the event */
        return(0) ;                     /* request complete */
    }
    else if (Status == WAIT_OBJECT_0)  {    /* TRSEM is set - abort */
        return(1) ;                     /* flag request is pending */
    }
    else  {                             /* something bad happened */
        fprintf(stderr,"WaitForSingleObject: error %lu\n",GetLastError()) ;
        _endthread() ;
        return(0) ;                     /* never reached */
    }
}

#if 0

RETCODE
rCsUnixSetHighResTimer(
    UWORD     uwEvent,
    CS_HIGHRES_TIME_T *pTime,                   /* I -> time information */
    ULONGWORD   ulCsTimerId,                    /* I  - timer ID */
    int         iFlags
) {
/*
 * this routine sets the specified timer.  if the event number is invalid,
 * the request fails with an error indication.
 */
    RETCODE rc ;
    CSU_TIMER *pTimer ;
    CSTIMERTCB *pTCB ;

    rc = rCsClearEvent(uwEvent) ;           /* clear the event */
    if (!CS_SUCCESS(rc))  {                 /* if couldn't clear it */
        return(rc) ;                        /* probably a bad event number */
    }
    pTimer = &pCsCvt->TimerInfo[uwEvent-CS_MIN_EVENT_NUMBER] ;  /* -> info */
    pTimer->uwEvent = uwEvent ;             /* store event number */
    pTimer->ulCsTimerId = ulCsTimerId ;     /*  and timer id */
    if (!pTimer->bTimerCreated)   {         /* if timer not yet created */
        if (!CS_SUCCESS(rc=rCsUnixCreateTimer(pTimer)))   { /* create failed */
            return(rc) ;
        }
    }
    pTCB = pTimer->pvTimerTCB ;             /* -> timer's TCB */
    vNtWaitTCB(pTCB) ;                      /* wait for TCB */
    pTCB->dwTimerMills = ((DWORD)ulNumTicks)*(1000/CS_TPS) ;    /* # mS */
    vNtThreadRequest((CSTCB *)pTCB,iNtStartTimer) ; /* start the timer */
/*
 * this is a synchronous request, so we wait for the TCB, and then release
 * it.  we do this because we want the timer to start ASAP.  the longer it
 * takes to get into NtStartTimer, the less accurate the timer.
 */
    vNtWaitTCB(pTCB) ;                      /* wait for timer to start */
    vNtReleaseTCB(pTCB) ;                   /* free up TCB */
    return(CS_RETCODE_SUCCESS) ;
}

#endif

RETCODE
rCsUnixSetTimer(
    UWORD     uwEvent,
    ULONGWORD ulNumTicks,
    ULONGWORD ulCsTimerId
) {
/*
 * this routine sets the specified timer.  if the event number is invalid,
 * the request fails with an error indication.
 */
    RETCODE rc ;
    CSU_TIMER *pTimer ;
    CSTIMERTCB *pTCB ;

    rc = rCsClearEvent(uwEvent) ;           /* clear the event */
    if (!CS_SUCCESS(rc))  {                 /* if couldn't clear it */
        return(rc) ;                        /* probably a bad event number */
    }
    pTimer = &pCsCvt->TimerInfo[uwEvent-CS_MIN_EVENT_NUMBER] ;  /* -> info */
    pTimer->uwEvent = uwEvent ;             /* store event number */
    pTimer->ulCsTimerId = ulCsTimerId ;     /*  and timer id */
    if (!pTimer->bTimerCreated)   {         /* if timer not yet created */
        if (!CS_SUCCESS(rc=rCsUnixCreateTimer(pTimer)))   { /* create failed */
            return(rc) ;
        }
    }
    pTCB = pTimer->pvTimerTCB ;             /* -> timer's TCB */
    vNtWaitTCB(pTCB) ;                      /* wait for TCB */
    pTCB->dwTimerMills = ((DWORD)ulNumTicks)*(1000/CS_TPS) ;    /* # mS */
    vNtThreadRequest((CSTCB *)pTCB,iNtStartTimer) ; /* start the timer */
/*
 * this is a synchronous request, so we wait for the TCB, and then release
 * it.  we do this because we want the timer to start ASAP.  the longer it
 * takes to get into NtStartTimer, the less accurate the timer.
 */
    vNtWaitTCB(pTCB) ;                      /* wait for timer to start */
    vNtReleaseTCB(pTCB) ;                   /* free up TCB */
    return(CS_RETCODE_SUCCESS) ;
}

static int
iNullRequest(
    CSTCB *pTCB
){
/*
 * this is a null request processing routine.  it is currently used for
 * abort processing for timers and I/O.
 */
    vNtReleaseTCB(pTCB) ;               /* release the TCB */
    return(0) ;                         /* no request pending */
}

static int
iEndThread(
    CSTCB *pTCB
){
/*
 * this routine, called in thread context, terminates the thread.
 */
    vNtReleaseTCB(pTCB) ;               /* we're done with TCB */
    _endthread() ;
    return(0) ;                         /* dummy return - never reached */
}

RETCODE
rCsUnixCancelTimer(
    ULONGWORD ulCsTimerId
){
/*
 * this routine cancels all timers with the specified timer ID, or ALL timers
 * if ulCsTimerId is zero.
 */
    int uwEvent ;
    CSU_TIMER *pTimer ;
    CSTIMERTCB *pTCB ;
    /*
     * loop through the timer list looking for timers with matching timer
     * ID, or all active timers if ulCsTimerId is zero.
     */
    pTimer = pCsCvt->TimerInfo ;
    for (uwEvent=CS_MIN_EVENT_NUMBER ; uwEvent<=CS_MAX_EVENT_NUMBER ;
        uwEvent++,pTimer++)   {
        if (pTimer->bTimerCreated)  {
            if ((ulCsTimerId == 0) || (pTimer->ulCsTimerId == ulCsTimerId)) {
                /*
                 * issue a null request to the thread - this will cancel any
                 * active timer, and be a no-op if no timer is active.  in
                 * either case, the thread will respond by releasing TCBSEM.
                 */
                pTCB = (CSTIMERTCB *)pTimer->pvTimerTCB ;
                vNtWaitTCB(pTCB) ;
                vNtThreadRequest((CSTCB *)pTCB,iNullRequest) ;
                vNtWaitTCB(pTCB) ;          /* wait for thread to comply */
                vNtReleaseTCB(pTCB) ;       /* release TCB */
            }
        }
    }
    return(CS_RETCODE_SUCCESS) ;
}    

void
vCsNtFreeIoc(
    IO_CONTROL  *pIoControl
){
/*
 * this routine is called just before an I/O control block is freed.  this
 * happens only for files whose I/O types are supported by this package.
 */
    P_IOPB      pIOPB = &_IOPB(pIoControl) ;
    CSIOTCB     *pTCB = pIoControl->pvIoTCB ;
    HANDLE      hThread ;
    CS_ASYNC_OPEN_OBJECT *pObj ;

    if (pTCB != NULL)  {                    /* if we had a TCB */
        vNtWaitTCB(pTCB) ;                  /* wait for TCB */
        hThread = pTCB->Tcb.hThread ;       /* grab thread handle */
        vNtThreadRequest((CSTCB *)pTCB,iEndThread) ; /* ask thread to die */
        /*
         * note that we don't use vNtWaitTCB here because we don't want it
         * restarting the thread when it dies!
         */
#if 1
        WaitForSingleObject(hThread,INFINITE) ;   /* wait for it */
#else
        WaitForSingleObject(pTCB->Tcb.hTCBSem,INFINITE) ;   /* wait for it */
        CloseHandle(hThread) ;              /* close thread handle */
#endif
        CloseHandle(pTCB->Tcb.hTRSem) ;     /* drop TRSem */
        CloseHandle(pTCB->Tcb.hTCBSem) ;    /*  and TCBSem */
        if (pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].Overlapped.hEvent != 0)  {
            CloseHandle(pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].
            Overlapped.hEvent) ;
        }
        if (pTCB->ReqInfo[CS_UIO_HANDLER_READ].Overlapped.hEvent != 0)  {
            CloseHandle(pTCB->ReqInfo[CS_UIO_HANDLER_READ].
            Overlapped.hEvent) ;
        }
        free(pTCB) ;                        /* drop the TCB */
    }
    if (pIoControl->pDupIoControl == NULL)  {   /* if not a duplicate */
        if (pIoControl->Flags.bIsSocket)  {     /* if its a socket */
            /*
             * note that the contract is that members of the I/O control
             * block can only be manipulated in this thread or in the
             * primary I/O thread (which we just killed).
             *
             * what we're doing here is attempting to get the async open
             * thread to quit.  this should only be an issue if the close
             * that caused FreeIoc to be called is being done in the face
             * of an active async open.  in this case, there is a high
             * probability that the async open thread is "stuck" in the
             * middle of one of the open steps.
             *
             * gethostbyname
             *      cannot be stopped - will have to finish, then thread dies
             * listen/connect
             *      can be stopped by closing the handle
             *
             * race conditions:
             *
             * if the handle is reused as the result of a subsequent socket()
             * call (quickly) then it is possible that the handle value
             * can be fetched from the open object while it is still valid,
             * but be closed and then reopened before the operation takes
             * place.  that's what the active socket list is for.
             */
            pObj = pIoControl->pvAsyncOpenObject ;
            if (pObj != NULL)  {
                vAccessSharedObject(pObj) ;
                if (pObj->iSocket != (int)INVALID_HANDLE_VALUE)  {
                    pObj->pIoControl = NULL ;   /* detach from I/O control */
                    pIoControl->pvAsyncOpenObject = NULL ;
                    /*
                     * this will cause the async open thread to abort
                     * any active socket operation - except for a
                     * gethostbyname().
                     */
                    closesocket((int)pIoControl->hDevice) ;
                }
                vDeaccessSharedObject(pObj) ;
                vDereferenceSharedObject(pObj) ;
            }
            else  {
                shutdown((int)pIoControl->hDevice,1) ;
                closesocket((int)pIoControl->hDevice) ;
            }
        }
        else  {                                 /* not a socket */
            if (pIoControl->hRead != INVALID_HANDLE_VALUE)  {
                CloseHandle(pIoControl->hRead) ;
            }
            /*
             * close write handle if it is open - note that if it is the
             * same as the read handle, we already closed it just above here.
             */
            if (pIoControl->hWrite != INVALID_HANDLE_VALUE &&
                pIoControl->hWrite != pIoControl->hRead)  {
                CloseHandle(pIoControl->hWrite) ;
            }
        }
    }
    if (pIOPB->ReadBuf.pcBuffer != NULL)  { /* if we had a read buffer */
        CS_FREE(pIOPB->ReadBuf.pcBuffer) ;  /* drop it */
    }
    if (pIOPB->Flags.bFreeEventOnClose)  {  /* if should free the event */
        rCsFreeEventNumber(pIOPB->uwEventFlag) ;    /* do so */
    }
}

BOOLEAN
bSetupDevice(
    HANDLE  hDevice
){
/*
 * this routine sets the device for a 2 millisecond inter-character timeout
 * for read requests.  in order to allow support of non-communications
 * devices, a failure in GetCommTimeouts is ignored and a success indication
 * is returned.
 */
    COMMTIMEOUTS    Timeouts ;
    DCB             Dcb ;

    if (GetCommTimeouts(hDevice,&Timeouts))  {
        Timeouts.ReadIntervalTimeout = 2 ;  // temporary kludge
        if (SetCommTimeouts(hDevice,&Timeouts))  {
            if (GetCommState(hDevice,&Dcb))  {
                Dcb.fAbortOnError = 1 ;     // set to abort on error
                if (SetCommState(hDevice,&Dcb))  {
                    return(TRUE) ;
                }
            }
        }
        return(FALSE) ;                 /* something bad happened */
    }
    return(TRUE) ;
}

static HANDLE
hNtOpenFile(
    char    *sFileName
){
/*
 * this routine standardizes the file open parameters for all devices (files)
 * opened by the NTIO package.  this has been tested for communications
 * devices.
 */
    HANDLE  hDevice ;
    
    hDevice = CreateFile(
        sFileName,                          // device name
        GENERIC_WRITE|GENERIC_READ,         // access mode
        FILE_SHARE_READ|FILE_SHARE_WRITE,   // share mode
        NULL,                               // default security descriptor
        OPEN_EXISTING,                      // device must exist already!
        FILE_FLAG_OVERLAPPED,               // doing overlapped I/O
        (HANDLE)0                           // no template file
        ) ;
    return(hDevice) ;
}

RETCODE
rCsNtOpenHandle(
    IO_CONTROL  *pIoControl,
    HANDLE  hDevice
){
/*
 * this routine associates the specified handle with the specified I/O
 * control block, creates the associated I/O thread and initializes the
 * required data structures.
 */
    CSIOTCB *pTCB ;
    P_IOPB  pIOPB = &_IOPB(pIoControl) ;
/*
 * select the appropriate read buffer, and set the read buffer pointer.
 * the uwAllocated member of ReadBuf tells us the desired size.  if the
 * file is duplicated, we implicitly use the read buffer of the original
 * file because the IOPB has been cloned from the IOPB of the original.
 * in this case however, we need to zero the pcBuffer member of the new
 * ReadBuf because when FreeIoc is called, pcBuffer is used to determine
 * whether or not the read buffer needs to be deallocated.  we only want
 * the buffer freed when the original file is closed.
 *
 * otherwise if a buffer is required, we allocate it and set the pointers
 * appropriately.
 */
    if (pIoControl->pDupIoControl == NULL)  {   // if not a duplicated file
        pIOPB->pReadBuf = &pIOPB->ReadBuf ;     // set read buffer pointer
        if (pIOPB->ReadBuf.uwAllocated != 0)  { //  and we need a read buffer
            pIOPB->ReadBuf.pcBuffer = CS_MALLOC(pIOPB->ReadBuf.uwAllocated) ;
            if (pIOPB->ReadBuf.pcBuffer == NULL)  {
                return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_MEMORY)) ;
            }
        }
    }
    else  {                                 // duplicated file
        pIOPB->ReadBuf.pcBuffer = NULL ;    // mark no buffer allocated
    }
    pIoControl->hDevice = hDevice ;         // insert handle in IOCB
    pIoControl->vFreeIoc = vCsNtFreeIoc ;       // set IOCB free routine
    if (pIoControl->hRead == (HANDLE)-1)  { // no read handle
        pIoControl->hRead = pIoControl->hDevice ;
    }
    if (pIoControl->hWrite == (HANDLE)-1)  {    // no write handle
        pIoControl->hWrite = pIoControl->hDevice ;
    }
    if (pIoControl->hRead != INVALID_HANDLE_VALUE)  {
        SetHandleInformation(pIoControl->hRead,
            HANDLE_FLAG_INHERIT,0) ;
    }
    if (pIoControl->hWrite != INVALID_HANDLE_VALUE)  {
        SetHandleInformation(pIoControl->hWrite,
            HANDLE_FLAG_INHERIT,0) ;
    }
    if ((pTCB = (CSIOTCB *)pvNtCreateThread(sizeof *pTCB)) == NULL)  {
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_MEMORY)) ;
    }
    pIoControl->pvIoTCB = pTCB ;            // set TCB pointer in IOCB
    pTCB->pIoControl = pIoControl ;         // insert IOCB pointer in TCB
/*
 * set TCB back-pointers in ReqInfo for each I/O type.  these are used
 * by the I/O completion routines to map an lpOverlapped pointer to
 * a TCB pointer.
 */
    pTCB->ReqInfo[CS_UIO_HANDLER_READ].pTCB = (CSTCB *)pTCB ;
    pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].pTCB = (CSTCB *)pTCB ;

    return(CS_RETCODE_SUCCESS) ;
}

static int
iNtStartIoAsyncOpen(
    CSTCB   *pCSTCB
){    
    DWORD Error = NO_ERROR ;
    CSIOTCB          *pTCB = (CSIOTCB *)pCSTCB ;
    IO_CONTROL       *pIoControl = pTCB->pIoControl ; // pick up IOCB pointer
    CS_NET_FILE_INFO *pNetInfo = (CS_NET_FILE_INFO *)pIoControl->
        pvProcessSpecificImpureData ;
    P_IOPB           pIOPB = &_IOPB(pIoControl) ;
    char                 *sName = pNetInfo->psKeyword[NETKEY_HOSTNAME] ;
    CS_ASYNC_OPEN_OBJECT *pObj = pIoControl->pvAsyncOpenObject ;
    HANDLE          hObjects[2] ;
    int             iReturn = 0 ;

    if (pObj != NULL)  {
        pObj->hCompleteSem = CreateSemaphore(NULL,0,1,NULL) ;
        if (pObj->hCompleteSem == INVALID_HANDLE_VALUE)  {
            Error = GetLastError() ;
        }
        else  {
            /*
             * ref' the shared object on behalf of the async open thread,
             * then create the thread.  if we fail, deref' it.
             */
            vReferenceSharedObject(pObj) ;  /* thread reference */
            if (_beginthread(vAsyncOpenThread,0,pObj) == -1)  {
                Error = GetLastError() ;
                vDereferenceSharedObject(pObj) ;    /* remove thread ref.  */
            }
            else  {
                vNtReleaseTCB(pTCB) ;
                hObjects[0] = pTCB->Tcb.hTRSem ;
                hObjects[1] = pObj->hCompleteSem ;
                /*
                 * now we're waiting for either a user close operation, or
                 * for the async open thread to finish its work.
                 */
                switch (WaitForMultipleObjectsEx(
                    2,hObjects,FALSE,INFINITE,FALSE))  {
                    case WAIT_OBJECT_0:  {      /* user is closing */
                        Error = ERROR_OPERATION_ABORTED ;
                        iReturn = 1 ;
                        break ;
                    }
                    case WAIT_OBJECT_0+1:  {    /* open is finished */
                        break ;
                    }
                    default:  {
                        Error = ERROR_OPERATION_ABORTED ;
                        break ;
                    }
                }
            }
        }
    }
    else  {
        Error = GetLastError() ;
    }
    pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].dwIoStatus = Error ;

    /*
     * if we did not get an error in here, then assume that AsyncOpenThread
     * posted one to rIoStatus.
     */
    if (Error != NO_ERROR)  {           /* something to report */
        pIOPB->rIoStatus = SERVSTAT_TO_RETCODE(Error) ;
    }
    vNtReleaseTCB(pTCB) ;
    ReleaseSemaphore(pTCB->Tcb.hEventSem,1,NULL) ;  // "set" the event
    vDereferenceSharedObject(pObj) ;
    return(iReturn) ;
}

RETCODE
rCsUnixOpenSocket(
    IO_CONTROL  *pIoControl,
    int         iSocket,
    UWORD       uwFlags
){
/*
 * this routine associates a socket handle with an I/O control block.  it
 * sets the IsSocket and bPacket flags appropriately.  it also handles the
 * asynchronous open option (CSIO_ASYOPEN set in uwFlags).
 */
    CS_NET_FILE_INFO *pNetInfo = (CS_NET_FILE_INFO *)pIoControl->
        pvProcessSpecificImpureData ;   /* pick up NetInfo pointer */
    RETCODE rc ;
    CS_ASYNC_OPEN_OBJECT *pObj ;

    if (!CS_SUCCESS(rc=rCsNtOpenHandle(pIoControl,(HANDLE)iSocket)))  {
        return(rc) ;
    }
    pIoControl->Flags.bIsSocket = TRUE ;    // mark this is a socket
    pIoControl->Flags.bNoOverlapped = !bIsWinnt ;
    pIoControl->Flags.bPacket =
        ((uwFlags&CSIO_PACKET) != 0) ;      // set packet state

    /*
     * if async open and not UDP.
     */
    if ((uwFlags & CSIO_ASYOPEN) && !pIoControl->Flags.bIsUDP)  {
        /*
         * allocate an async open object and start the async open logic
         * rolling in the I/O thread by posting a "dummy" write request.
         */
        pIoControl->Flags.bAsyOpen = TRUE ;
        if ((
            pObj = pvCreateSharedObject(
                (sizeof (CS_ASYNC_OPEN_OBJECT)),
                vFreeAsyncOpenObject)) != NULL)  {
            pIoControl->pvAsyncOpenObject = pObj ;
            /*
             * stash a copy of the socket handle in the async open object.
             * this is used not only to allow access to the socket in the
             * async open thread, but also to inform it of a premature
             * close by the user.
             */
            vReferenceSharedObject(pObj) ;
            vAccessSharedObject(pObj) ;
                pObj->iSocket = iSocket ;
                pObj->pIoControl = pIoControl ;
                vAddActiveSocket(iSocket) ;
            vDeaccessSharedObject(pObj) ;
            rc = SERVSTAT_TO_RETCODE(CsUnixQueueIoX(
                CS_UIO_HANDLER_WRITE,
                pIoControl,
                pNetInfo,
                0,
                iNtStartIoAsyncOpen
            )) ;
            /*
             * if the thread didn't start, then dereference the object on
             * behalf of the thread.
             */
            if (!CS_SUCCESS(rc))  {
                vDereferenceSharedObject(pIoControl->pvAsyncOpenObject) ;
            }
            return(rc) ;
        }
        else  {
            return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_MEMORY)) ;
        }
    }
    return(CS_RETCODE_SUCCESS) ;
}

RETCODE
rCsUnixOpenDevice(
    IO_CONTROL  *pIoControl
){
/*
 * this routine is called from rCsLowDeviceOpen to perform the necessary
 * open-time processing for the specified file.  this consists of actually
 * opening the device, and then creating the associated I/O thread.
 */
    HANDLE  hDevice ;
    DWORD   Error ;
    RETCODE rc ;
    DWORD   dwMode ;

    if (bCsStrMatch(pIoControl->pFileInfo->sFileName,"stdin"))  {
        pIoControl->Flags.bNoOverlapped = TRUE ;    /* no overlapped I/O */
        hDevice = hCsNtDuplicateHandle(
            GetStdHandle(STD_INPUT_HANDLE),
            FALSE,
            DUPLICATE_SAME_ACCESS,
            0) ;
    }
    else if (bCsStrMatch(pIoControl->pFileInfo->sFileName,CONSOLE_NAME))  {
        pIoControl->Flags.bNoOverlapped = TRUE ;    /* no overlapped I/O */
        hDevice = GetStdHandle(STD_INPUT_HANDLE) ;
        pIoControl->hRead = hDevice ;
        pIoControl->hWrite = GetStdHandle(STD_OUTPUT_HANDLE) ;
        if (GetConsoleMode(hDevice,&dwMode))  {
            dwMode &= ~(ENABLE_LINE_INPUT|ENABLE_ECHO_INPUT|
                ENABLE_PROCESSED_INPUT) ;
            SetConsoleMode(hDevice,dwMode) ;
        }
    }
    else if (bCsStrMatch(pIoControl->pFileInfo->sFileName,"stdout"))  {
        pIoControl->Flags.bNoOverlapped = TRUE ;    /* no overlapped I/O */
        hDevice = GetStdHandle(STD_OUTPUT_HANDLE) ;
        pIoControl->hRead = GetStdHandle(STD_INPUT_HANDLE) ;
        pIoControl->hWrite = hDevice ;
        if (GetConsoleMode(pIoControl->hRead,&dwMode))  {
            dwMode &= ~(ENABLE_LINE_INPUT|ENABLE_ECHO_INPUT|
                ENABLE_PROCESSED_INPUT) ;
            SetConsoleMode(pIoControl->hRead,dwMode) ;
        }
    }
    else  {
        pIoControl->Flags.bNoOverlapped = !bIsWinnt ;
        hDevice = hNtOpenFile(pIoControl->pFileInfo->sFileName) ;
    }
    if (hDevice == INVALID_HANDLE_VALUE)  { // if can't open the device
        return(SERVSTAT_TO_RETCODE(GetLastError())) ;
    }
    if (!bSetupDevice(hDevice))  {          // if can't set up device
        Error = GetLastError() ;            // save reason why
        CloseHandle(hDevice) ;              // close the device
        return(SERVSTAT_TO_RETCODE(Error)) ;    // fail w/appropriate error
    }
    if (!CS_SUCCESS(rc=rCsNtOpenHandle(pIoControl,hDevice)))  {
        CloseHandle(hDevice) ;              // close the device
    }
    return(rc) ;
}

static BOOLEAN
bNtPacketFinishIo(
    CSIOTCB     *pTCB,
    int         iHandlerType,
    DWORD       *pdwIoStatus
){
/*
 * when a vFinishIo call is made for a packet mode file, this routine is
 * called to determine whether it is really time to finish the I/O.  it is
 * responsible for determining which phase of the operation we're in, and
 * how to process data just read/written.  remember that if we get any sort
 * of error on a packet mode file, we always finish the I/O, and all future
 * I/O's to this file (because we are out of sync and there is no way to
 * get back in sync).
 */
    CS_REQ_INFO *pReqInfo = &pTCB->ReqInfo[iHandlerType] ;
    IO_BUFFER   *pIoBuf ;
    IO_CONTROL  *pIoControl = pTCB->pIoControl ;
    DWORD       dwNumWritten ;
    DWORD       Status ;

    if (*pdwIoStatus != NO_ERROR)  {        // if we had an I/O error
        pTCB->pIoControl->Flags.bFailAllIo = TRUE ; // fail all future I/O to file
        return(TRUE) ;                      // finish off the I/O
    }
/*
 * bUserPktData is FALSE when we have just read/written the count, and TRUE
 * when we have just read/written the packet data.  we know the read/write
 * was successful at this point, so worry about which phase of the operation
 * we're in.
 */
    if (iHandlerType == CS_UIO_HANDLER_WRITE)  {    // we're writing
        if (pReqInfo->Flags.bUserPktData)  {        // wrote user packet data
            pReqInfo->Flags.bUserPktData = FALSE ;  // count next time
            return(TRUE) ;                  // finish the I/O now
        }
        pIoBuf = &_IOPB(pTCB->pIoControl).IoBuf[CS_UIO_HANDLER_WRITE] ;
        pIoBuf->uwAllocated = pTCB->UserPktBuf.uwAllocated ;
        if (pIoControl->Flags.bNoOverlapped)  {
            if (WriteFile(
                pIoControl->hWrite,             // handle of file to write to 
                pIoBuf->pcBuffer,               // -> count word
                pIoBuf->uwAllocated,        // number of bytes to write
                &dwNumWritten,
                NULL))  {
                Status = NO_ERROR ;         // we're cool
            }
            else  {
                Status = GetLastError() ;   // get error code
                pTCB->pIoControl->Flags.bFailAllIo = TRUE ; // fail future I/O
            }
            return(TRUE) ;                  // always finish the I/O
        }
        else  {
            pReqInfo->Flags.bUserPktData = TRUE ;   // doing data part now
            if (WriteFileEx(
                pIoControl->hWrite,         // handle of file to write to 
                pIoBuf->pcBuffer,           // -> count word
                pIoBuf->uwAllocated,        // number of bytes to write 
                &pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].Overlapped,
                vNtWriteDone))  {
                Status = NO_ERROR ; 
            }
            else  {
                Status = GetLastError() ;
            }
            if (Status == ERROR_IO_PENDING)  {    // I/O was queued
                return(FALSE) ;         // don't finish I/O yet
            }
            else if (Status == NO_ERROR)  {
                return(TRUE) ;
            }
            pTCB->pIoControl->Flags.bFailAllIo = TRUE ; // fail future I/O
            return(TRUE) ;              // finish this I/O (w/error)
        }
    }
    else if (iHandlerType == CS_UIO_HANDLER_READ)  {    // doing a read
        pIoBuf = &_IOPB(pTCB->pIoControl).IoBuf[CS_UIO_HANDLER_READ] ;
        if (pReqInfo->Flags.bUserPktData)  {        // got user packet data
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
             * in practice, this occurrance will be very rare.
             */
            if (pIoBuf->uwIndex < pTCB->uwPacketSize)  {    // if truncated
                pTCB->uIgnoreCount = pTCB->uwPacketSize-pIoBuf->uwIndex ;
                // we need a "data truncated" status!!!
                //*pdwIoStatus = ERROR_DATA_TRUNCATED ;
                fprintf(stderr,"Read %d pkt size %d\n",pIoBuf->uwIndex,
                    pTCB->uwPacketSize) ;
            }
            pReqInfo->Flags.bUserPktData = FALSE ;  // do count next time
            return(TRUE) ;              // finish the I/O now
        }
        /*
         * here, we know we've just finished reading the count word.  we
         * need to condition the user read buffer for the data portion of the
         * packet.  recall that we have stashed the user buffer parameters
         * into UserPktBuf.  load those parameters into the read buffer
         * and continue the read by calling vNtProcessReadData.  note that
         * in this case we never finish the I/O here, and in fact
         * vNtProcessReadData might immediately call this routine
         * back to finish the I/O in the case where the CS-internal read
         * buffer already contained the required packet data!
         *
         * note that the length of the impending read is the user buffer
         * length, or the packet length - whichever is smaller.  if the
         * packet is truncated (small user buffer w/larger packet) then the
         * ignore count will be set when the packet data read is done.
         */
        pIoBuf->pcBuffer = pTCB->UserPktBuf.pcBuffer ;
        pIoBuf->uwAllocated = min(pTCB->UserPktBuf.uwAllocated,
            pTCB->uwPacketSize) ;       // read user length or pkt length
        pIoBuf->uwIndex = 0 ;           // reset read index
        if (pIoBuf->uwAllocated != 0)  {    // if there is data to get
#if defined(NT_DEBUG)
            fprintf(stderr,"Need %u bytes and %u are already here\n",
                pTCB->uwPacketSize,pIoBuf->uwAllocated) ;
#endif
            pReqInfo->Flags.bUserPktData = TRUE ;   // doing pkt data now
            vNtProcessReadData(pTCB) ;  // handle read data
            return(FALSE) ;             // don't finish I/O
        }
        else  {
            return(TRUE) ;              // finish the I/O now
        }
    }
    else  {                             // bogus handler type!
        return(TRUE) ;                  // finish I/O
    }
}

void
vNtFinishIo(
    CSIOTCB     *pTCB,
    int         iHandlerType,
    DWORD       dwIoStatus
){
/*
 * this routine finishes the specified (internal) I/O operation.  this is
 * not to be confused with the user-requested I/O, which is finished only
 * after all required internal I/O operations are finished, or when the
 * I/O is aborted.
 *
 * if we are in packet mode, consult bNtPacketFinishIo to determine whether
 * it is actually time to finish the I/O, or to do another one.
 */
    BOOLEAN     bFinishIo ;                 // TRUE - finish I/O

    bFinishIo = TRUE ;                      // assume we'll finish I/O
    if (pTCB->pIoControl->Flags.bPacket)  { // if in packet mode
        bFinishIo = bNtPacketFinishIo(pTCB,iHandlerType,&dwIoStatus) ;
    }
    if (bFinishIo)  {
        pTCB->ReqInfo[iHandlerType].dwIoStatus = dwIoStatus ; // set status
        pTCB->uActiveIo &= ~(1<<iHandlerType) ; // show I/O not active
    }
}

void WINAPI
vNtReadDone(
    DWORD       dwErrorCode,
    DWORD       dwTransferCount,
    OVERLAPPED  *pOverlapped
){
    CS_REQ_INFO *pReqInfo = (CS_REQ_INFO *)pOverlapped ;
    CSIOTCB     *pTCB = (CSIOTCB *)pReqInfo->pTCB ;    // pick up TCB pointer
    P_IOPB      pIOPB = &_IOPB(pTCB->pIoControl) ;  // and IOPB pointer
    DWORD       dwErrors ;

#if defined(NT_DEBUG)
    fprintf(stderr,"Read done handle %lX status %lu count %lu\n",
        pTCB->pIoControl->hRead,dwErrorCode,
        dwTransferCount) ;
#endif
    if (dwErrorCode == NO_ERROR && dwTransferCount == 0)  { // EOF
        dwErrorCode = ERROR_HANDLE_EOF ;
    }
    if (dwErrorCode != NO_ERROR)  {     // something went wrong
        if (dwErrorCode == ERROR_OPERATION_ABORTED)  {  // if aborted
            if (ClearCommError(pTCB->pIoControl->hRead,&dwErrors,NULL))  {
                if (dwErrors & CE_OVERRUN)  {       // data overrun
                    pIOPB->rIoStatus = RETURN_CODE(CS_STATUS_ERROR,
                        CS_REASON_OVERRUN) ;
                }
                else if (dwErrors & (CE_FRAME|CE_BREAK))  { // framing/break
                    pIOPB->rIoStatus = RETURN_CODE(CS_STATUS_ERROR,
                        CS_REASON_FRAMING) ;
                }
                else if (dwErrors & CE_RXPARITY)  { // if parity error
                    pIOPB->rIoStatus = RETURN_CODE(CS_STATUS_ERROR,
                        CS_REASON_PARITY) ;
                }
            }
        }
    }
    else  {
        if (pIOPB->pReadBuf->uwAllocated != 0)  { // if read was to ReadBuf
            pIOPB->pReadBuf->uwIndex = 0 ;      // reset index
            pIOPB->pReadBuf->uwUsed = (UWORD)dwTransferCount ;
            vNtProcessReadData(pTCB) ;          // process data just read
            return ;                            // I/O continues
        }
        else  {                                 // read was into user buffer
            pIOPB->IoBuf[CS_UIO_HANDLER_READ].uwIndex =
                (UWORD)dwTransferCount ;        // set transfer byte count
        }
    }
    vNtFinishIo(pTCB,CS_UIO_HANDLER_READ,dwErrorCode) ;
}

void WINAPI
vNtWriteDone(
    DWORD       dwErrorCode,            // write completion status
    DWORD       dwTransferCount,        // transfer byte count
    OVERLAPPED  *pOverlapped            // -> overlapped I/O info
){
/*
 * this is a file I/O completion routine called whenever a write request
 * is finished.  it stashes the transfer count in the uwIndex member of the
 * write I/O buffer, and passes control on to vNtFinishIo.
 */
    CS_REQ_INFO *pReqInfo = (CS_REQ_INFO *)pOverlapped ;
    CSIOTCB     *pTCB = (CSIOTCB *)pReqInfo->pTCB ;

#if defined(NT_DEBUG)
    if (_IOPB(pTCB->pIoControl).IoBuf[CS_UIO_HANDLER_WRITE].uwAllocated !=
        dwTransferCount)  {
        fprintf(stderr,"Write of %d requested, count was %ld status %08lX\n",
            _IOPB(pTCB->pIoControl).IoBuf[CS_UIO_HANDLER_WRITE].uwAllocated,
            (long)dwTransferCount,(long)dwErrorCode) ;
    }
#endif

    _IOPB(pTCB->pIoControl).IoBuf[CS_UIO_HANDLER_WRITE].uwIndex =
        (UWORD)dwTransferCount ;
    vNtFinishIo(pTCB,CS_UIO_HANDLER_WRITE,dwErrorCode) ;
}

static BOOLEAN
bReadConsoleKey(
    HANDLE  hStdin,
    char    *sText,
    DWORD   *pnb
){
    static char *sNumText[] = {
        "Insert","End","Down","PgDn","Left","Num-5","Right",
        "Home","Up","PgUp"
    } ;
#define FUNNY_KEYPAD(x)  (  \
    x == VK_ADD      ||     \
    x == VK_SUBTRACT ||     \
    x == VK_MULTIPLY ||     \
    x == VK_DIVIDE          \
    )

#define FUNNY_KEY(z)  (     \
    FUNNY_KEYPAD(z)  ||     \
    z == VK_RETURN   ||     \
    z == VK_BACK     ||     \
    z == VK_ESCAPE   ||     \
    z == VK_TAB             \
    )
    INPUT_RECORD In ;
    KEY_EVENT_RECORD *p = &In.Event.KeyEvent ;
    DWORD   nr ;
    LONG    lParam ;
    char    sKey[64] ;
    WORD    wVkey ;
    DWORD   cks ;
    SHORT   uVks ;
    SHORT   uVksKey ;
    int     i ;

    while (ReadConsoleInput(hStdin,&In,1,&nr))  {
        if ((In.EventType == KEY_EVENT) &&
            p->bKeyDown)  {
            wVkey = p->wVirtualKeyCode ;
            /* menu==alt */
            if (wVkey != VK_SHIFT &&
                wVkey != VK_MENU &&
                wVkey != VK_CONTROL)  {
                cks = p->dwControlKeyState ;
                uVks = VkKeyScan((TCHAR)p->uChar.AsciiChar) ;
                /*
                 * convert the virtual key code back to a scan code and
                 * shift states.
                 */
                uVksKey = uVks&0xff ;
                if (cks & (SHIFT_PRESSED))  {
                    uVksKey |= 1<<8 ;
                }
                if (cks & (LEFT_CTRL_PRESSED|RIGHT_CTRL_PRESSED))  {
                    uVksKey |= 2<<8 ;
                }
                if (cks & (LEFT_ALT_PRESSED|RIGHT_ALT_PRESSED))  {
                    uVksKey |= 4<<8 ;
                }
#if defined(CONSOLE_DEBUG)
                fprintf(stderr,
                    "\nvk=%08X vs=%08X cks=%08X uc=%08X "
                    "vks=%04X vkskey=%04X\n",
                    wVkey,p->wVirtualScanCode,cks,p->uChar.AsciiChar,
                    uVks,uVksKey) ;
#endif
                sText[0] = p->uChar.AsciiChar ;
                sText[1] = 0 ;
                sKey[1] = 0 ;
                if ((!FUNNY_KEY(wVkey)) &&
                    uVks == uVksKey &&
                    ((cks&(ENHANCED_KEY|LEFT_CTRL_PRESSED|
                    RIGHT_CTRL_PRESSED)) == 0))  {
                    sText[1] = sText[0] ;   /* same key name */
                    sText[2] = 0 ;
                    *pnb = 2 ;
                }
                else  {
                    if (cks & (LEFT_CTRL_PRESSED|RIGHT_CTRL_PRESSED))  {
                        strcat(&sText[1],"Ctrl-") ;
                    }
                    if (cks & (LEFT_ALT_PRESSED|RIGHT_ALT_PRESSED))  {
                        strcat(&sText[1],"Alt-") ;
                    }
                    if (cks & (SHIFT_PRESSED))  {
                        strcat(&sText[1],"Shift-") ;
                    }
                    if (cks & ENHANCED_KEY)  {
                        strcat(&sText[1],"Enh-") ;
                    }
                    lParam = (p->wVirtualScanCode<<16)|
                        ((p->dwControlKeyState&ENHANCED_KEY) ? 1<<24 : 0)|
                        (1<<25) ;
                    if (GetKeyNameText(lParam,sKey,sizeof sKey) <= 0)  {
                        sKey[0] = 0 ;
                        sKey[1] = 0 ;
                    }
                    else  {
                        for (i=0 ; ; i++)  {
                            if (sKey[i] == 0)  {
                                break ;
                            }
                            if (sKey[i] == ' ')  {
                                sKey[i] = '-' ;
                            }
                        }
                        if ((strncmp(sKey,"Num-",4) == 0) &&
                            ((cks&ENHANCED_KEY) || (!(cks&NUMLOCK_ON))))  {
                            i = sKey[4]-'0' ;
                            if (i >= 0 && i <10)  { /* we got it */
                                strcpy(sKey,sNumText[i]) ;
                            }
                        }
                    }
                    /*
                     * handle funny keys in shift state.
                     */
                    if (FUNNY_KEYPAD(wVkey))  {
                        sText[0] = 0 ;
                    }
                    else if (FUNNY_KEY(wVkey))  {
                        if (cks != 0)  {
                            sText[0] = 0 ; 
                        }
                    }
                    else if (wVkey != uVks || ((uVks&0x600) != 0x0200))  {
                        sText[0] = 0 ;
                    }
                    strcat(&sText[1],sKey) ;
                    *pnb = strlen(&sText[1])+1 ;
                }
                return(TRUE) ;
            }
        }
    }
    return(FALSE) ;
}

void
vNtRead(
    CSIOTCB     *pTCB                   // -> TCB
){
/*
 * this routine is called to read the next batch of data into the CS read
 * buffer.  the length of the read is the size of the CS read buffer, or
 * the remaining space in the user I/O buffer - whichever is smaller.
 *
 * if there is no CS read buffer (uwAllocated == 0), then the read goes
 * directly into the user specified buffer.
 */
    P_IOPB      pIOPB = &_IOPB(pTCB->pIoControl) ;
    IO_BUFFER   *pIoBuf = &pIOPB->IoBuf[CS_UIO_HANDLER_READ] ;
    DWORD       Status ;
    char        *pcBuffer ;
    int         iReadLength ;
    DWORD       dwBytesRead ;

    if (pIOPB->pReadBuf->uwAllocated == 0)  {   // if no internal read buf.
        pcBuffer = pIoBuf->pcBuffer ;
        iReadLength = (int)pIoBuf->uwAllocated ;
    }
    else  {
        pcBuffer = pIOPB->pReadBuf->pcBuffer ;
        /*
         * if we're in packet mode, try to fill the entire CS-internal read
         * buffer, otherwise just get enough to satisfy the user-requested
         * read length, or fill the internal buffer (whichever is smaller).
         */
        if (pTCB->pIoControl->Flags.bPacket)  { // if in packet mode
            iReadLength = pIOPB->pReadBuf->uwAllocated ;  // fill read buffer
        }
        else  {
            iReadLength = min(pIOPB->pReadBuf->uwAllocated,
                pIoBuf->uwAllocated-pIoBuf->uwIndex) ;
        }
    }
#if defined(NT_DEBUG)
    fprintf(stderr,"Reading handle %lX length %d\n",pTCB->pIoControl->hRead,
        iReadLength) ;
#endif
    /*
     * if we can't use overlapped I/O, do a ReadFile, then call the read
     * completion handler as if we were using ReadFileEx.  of course this stalls
     * the I/O thread right here - making cancel an issue!
     */
    if (pTCB->pIoControl->Flags.bNoOverlapped)  {
        if (!pTCB->bIsConsole)  {
            if (ReadFile(
                pTCB->pIoControl->hRead,        // device handle
                pcBuffer,                       // I/O buffer
                iReadLength,                    // byte count
                &dwBytesRead,                   // bytes read
                NULL))  {
                Status = NO_ERROR ;
            }
            else  {
                Status = GetLastError() ;
            }
        }
        else  {
            char    sText[128] ;
again: ;
            if (bReadConsoleKey(pTCB->pIoControl->hDevice,
                sText,&dwBytesRead))  {
                if ((DWORD)iReadLength < dwBytesRead)  {
                    dwBytesRead = iReadLength ;
                }
                memcpy(pcBuffer,sText,dwBytesRead) ;     // copy what fits
                Status = NO_ERROR ;
            }
            else  {
                Status = GetLastError() ;
                if (Status == ERROR_INVALID_HANDLE)  {
                    Sleep(10) ;
                    goto again ;    // massive fucking hack job
                }
            }
        }
        vNtReadDone(Status,dwBytesRead,
            &pTCB->ReqInfo[CS_UIO_HANDLER_READ].Overlapped) ;
    }
    else  {
        if (pTCB->bPipeIoDriver
            && pIOPB->bImmediate)  {
            char    sCommand[10] ;

            dwBytesRead = sprintf(sCommand,"R%s %d\n",
                pIOPB->bImmediate ? "I" : "",iReadLength) ;
            ResetEvent(pTCB->ReqInfo[CS_UIO_HANDLER_READ].Overlapped.hEvent) ;
            WriteFile(pTCB->pIoControl->hRead,sCommand,dwBytesRead,
                &dwBytesRead,
                &pTCB->ReqInfo[CS_UIO_HANDLER_READ].Overlapped) ;
            WaitForSingleObject(
                pTCB->ReqInfo[CS_UIO_HANDLER_READ].Overlapped.hEvent,
                INFINITE) ;
        }
        if (ReadFileEx(
            pTCB->pIoControl->hRead,        // device handle
            pcBuffer,                       // I/O buffer
            iReadLength,                    // byte count
            &pTCB->ReqInfo[CS_UIO_HANDLER_READ].Overlapped,
            vNtReadDone
            ))  {
            Status = NO_ERROR ;             // success
        }
        else  {
            Status = GetLastError() ;
        }
    }
    /*
     * if not overlapped I/O, status has already been dealt with in the
     * completion handler - don't deal with it here.  it is particularly important
     * that bits not be set in uActiveIo because it would have already been cleared
     * in the completion handler.
     */
    if (!pTCB->pIoControl->Flags.bNoOverlapped)  {
        switch (Status)  {
            case ERROR_IO_PENDING:          // I/O was queued
            case NO_ERROR:  {               // immediate buffering of data?
                pTCB->uActiveIo |= 1<<CS_UIO_HANDLER_READ ;
                break ;
            }
            case ERROR_INVALID_HANDLE:  {   // probably a console
                break ;
            }
            default:  {
                vNtFinishIo(pTCB,CS_UIO_HANDLER_READ,Status) ;  // I/O error
            }
        }
    }
}

void
vNtProcessReadData(
    CSIOTCB     *pTCB                   // -> TCB
){
/*
 * this routine is called to process the data retrieved by a previously
 * completed read operation.  it moves the data from the CS-internal read
 * buffer into the user buffer.  the copying operation procedes until either
 * the user buffer is full, or a terminator character (as defined by the
 * terminator table) is encountered.  if a termination condition is not
 * reached, a read is posted to retrieve the next batch of data from the
 * device.
 */
    IO_CONTROL  *pIoControl = pTCB->pIoControl ;
    P_IOPB      pIOPB = &_IOPB(pIoControl) ;
    IO_BUFFER   *pReadBuf = pIOPB->pReadBuf ;
    IO_BUFFER   *pIoBuf = &pIOPB->IoBuf[CS_UIO_HANDLER_READ] ;
    int i ;                     /* loop control */
    char *pcUserBuf ;           /* -> user data buffer */
    char *pcReadBuf ;           /* -> CS data buffer */
    TERM_TABLE *pTermTable ;    /* -> terminator table or NULL if none */
    static TERM_TABLE EmptyTermTable = DEF_TERMTABLE(0,"") ;
    UCHAR c ;
    BOOLEAN bIoFinished ;
    
    pcUserBuf = pIoBuf->pcBuffer ;
    pcReadBuf = pReadBuf->pcBuffer ;
    pTermTable = pIOPB->pTermTable ;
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
    bIoFinished = FALSE ;           /* I/O not yet finished */
#if defined(NT_DEBUG)
    fprintf(stderr,"Read buffer index %u of %u available\n",
        pReadBuf->uwIndex,pReadBuf->uwUsed) ;
#endif
    while (pReadBuf->uwIndex < pReadBuf->uwUsed)   {
        c = pcReadBuf[pReadBuf->uwIndex++] ;    /* fetch next char */
#if defined(NT_DEBUG)
        printf("%c",c) ;
#endif
        if (pTCB->uIgnoreCount > 0)  {          /* if need to ignore */
            pTCB->uIgnoreCount-- ;              /* count another ignored */
            continue ;                          /* process next byte */
        }
        pcUserBuf[pIoBuf->uwIndex++] = c ;      /* store in user buffer */
        i = c>>3 ;                  /* compute terminator table index */
        if ((i < pTermTable->uwLength) &&
            ((pTermTable->pucTermMasks[i]&(1<<(c&7))) != 0))   {
            pIoBuf->uwIndex-- ;     /* adjust read byte count */
            pIOPB->puwIoStatus[IOS_TERMINATOR_SIZE] = 1 ;
            bIoFinished = TRUE ;    /* I/O is finished */
            break ;
        }
        if (pIoBuf->uwIndex >= pIoBuf->uwAllocated)   { /* buffer full */
            bIoFinished = TRUE ;
            break ;
        }
    }
    /*
     * if I/O isn't finished, and we're not in immediate mode with nothing
     * in the I/O buffer, do another read.  otherwise finish the I/O.
     */
    if ((!bIoFinished) &&
        ((!pIOPB->bImmediate) ||
        (pIoBuf->uwIndex == 0)))  {
        vNtRead(pTCB) ;             /* do the read */
    }
    else  {
        vNtFinishIo(pTCB,CS_UIO_HANDLER_READ,NO_ERROR) ;
    }
}

static void
vPipeCheck(
    CSIOTCB *pTCB
){
    if (strstr(pTCB->pIoControl->pFileInfo->sFileName,
        "/pipe/iodriver_") != NULL)  {
        pTCB->bPipeIoDriver = TRUE ;
    }
}

static int
iNtStartIo(
    CSTCB   *pCSTCB
){
/*
 * this function contains the I/O thread processing associated with an
 * I/O request.  it is called in I/O thread context following a call to
 * rCsIoRead, or rCsIoWrite.  the IoBuf array in the IOPB defines what
 * I/O's need to be done.
 */
    DWORD   Status ;
    IO_BUFFER *pIoBuf ;
    CSIOTCB *pTCB = (CSIOTCB *)pCSTCB ;
    IO_CONTROL *pIoControl = pTCB->pIoControl ; // pick up IOCB pointer
    P_IOPB  pIOPB = &_IOPB(pIoControl) ;    // pick up IOPB pointer
    DWORD   dwNumWritten ;                  // non-overlapped I/O write count
    BOOLEAN bIoFinished = FALSE ;
    CS_NET_FILE_INFO *pNetInfo = (CS_NET_FILE_INFO *)pIoControl->
        pvProcessSpecificImpureData ;   /* pick up NetInfo pointer */

    /*
     * if we are not using overlapped I/O, we could stall in the read or write
     * initiation logic.  we need to release the TCB before initiating the
     * operation, not after.
     */
    if (pIoControl->Flags.bNoOverlapped)  { // if no overlapped I/O
        vNtReleaseTCB(pTCB) ;                   // release the TCB
    }
    pIoBuf = &pIOPB->IoBuf[CS_UIO_HANDLER_WRITE] ;
    if (pIoBuf->pcBuffer != NULL)  {        // if we need to do a write
        if (pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].Overlapped.hEvent == 0)  {
            pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].Overlapped.hEvent =
                CreateEvent(NULL,TRUE,FALSE,NULL) ; // status check needed!!
            vPipeCheck(pTCB) ;
        }
        pIoBuf->uwIndex = 0 ;               // nothing written yet
        /*
         * if we are in packet mode, we want to write the packet length
         * information first.  the write completion handler will write the
         * user data portion later.
         */
        if (pIoControl->Flags.bPacket)  {   // if packet mode
            pTCB->UserPktBuf.uwAllocated = pIoBuf->uwAllocated ;
            pTCB->uwPacketSize = pIoBuf->uwAllocated ;
            pIoBuf->uwAllocated = sizeof pTCB->uwPacketSize ;
            if (pIoControl->Flags.bNoOverlapped)  {
                if (WriteFile(
                    pIoControl->hWrite,             // handle of file to write to 
                    (char *)&pTCB->uwPacketSize,    // -> count word
                    pIoBuf->uwAllocated,        // number of bytes to write
                    &dwNumWritten,
                    NULL))  {
                    Status = NO_ERROR ;         // we're cool
                }
                else  {
                    Status = GetLastError() ;   // get error code
                }
                vNtWriteDone(Status,dwNumWritten,
                    &pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].Overlapped) ;
                bIoFinished = TRUE ;
            }
            else  {
                Status = WriteFileEx(
                    pIoControl->hWrite,         // handle of file to write to 
                    (char *)&pTCB->uwPacketSize,    // -> count word
                    pIoBuf->uwAllocated,        // number of bytes to write 
                    &pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].Overlapped,
                    vNtWriteDone) ;
            }
        }
        else  {                             // raw (byte stream) mode
            if (pTCB->bPipeIoDriver)  {
                int     i ;
                char    sCommand[512] ;
                unsigned char c ;
                char    *s = sCommand ;
                static char sHexDigits[] = "0123456789ABCDEF" ;

                *s++ = 'W' ;
                for (i=0 ; i<pIoBuf->uwAllocated ; i++)  {
                    c = (unsigned char)pIoBuf->pcBuffer[i] ;
                    *s++ = ' ' ;
                    *s++ = sHexDigits[c>>4] ;
                    *s++ = sHexDigits[c&0xf] ;
                }
                *s++ = '\n' ;
                ResetEvent(
                    pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].Overlapped.hEvent) ;
                Status = WriteFile(pTCB->pIoControl->hWrite,
                    sCommand,s-sCommand,&dwNumWritten,
                    &pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].Overlapped) ;
                if (!Status)  {
                    if (GetLastError() == ERROR_IO_PENDING)  {
                        Status = TRUE ;
                    }
                }
                if (Status)  {
                    WaitForSingleObject(
                        pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].Overlapped.hEvent,
                        INFINITE) ;
                }
                vNtWriteDone(Status ? NO_ERROR : GetLastError(),
                    pIoBuf->uwAllocated,
                    &pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].Overlapped) ;
                bIoFinished = TRUE ;
            }
            else if (pIoControl->Flags.bNoOverlapped)  {
                if (WriteFile(
                    pIoControl->hWrite,             // handle of file to write to 
                    pIoBuf->pcBuffer,           // -> data to write
                    pIoBuf->uwAllocated,        // number of bytes to write 
                    &dwNumWritten,              // bytes written
                    NULL))  {
                    Status = NO_ERROR ;         // we're cool
                }
                else  {
                    Status = GetLastError() ;   // get error code
                }
                vNtWriteDone(Status,dwNumWritten,
                    &pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].Overlapped) ;
                bIoFinished = TRUE ;
            }
            else  {
                Status = WriteFileEx(
                    pIoControl->hWrite,         // handle of file to write to 
                    pIoBuf->pcBuffer,           // -> data to write
                    pIoBuf->uwAllocated,        // number of bytes to write 
                    &pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].Overlapped,
                    vNtWriteDone) ;
            }
        }
        /*
         * if no overlapped I/O, status has already been processed by the I/O
         * completion handler - don't do anything here.  it is particularly
         * important not to set uActiveIo!
         */
        if (!bIoFinished)  {
            Status = (Status ? NO_ERROR : GetLastError()) ;
            switch (Status)  {
                case ERROR_IO_PENDING:          // I/O was queued
                case NO_ERROR:  {               // immediate buffering of data?
                    pTCB->uActiveIo |= 1<<CS_UIO_HANDLER_WRITE ;
                    break ;
                }
                default:  {
                    pTCB->ReqInfo[CS_UIO_HANDLER_WRITE].dwIoStatus = Status ;
                }
            }
        }
    }
    if (pIOPB->IoBuf[CS_UIO_HANDLER_READ].pcBuffer != NULL)  {
        if (pTCB->ReqInfo[CS_UIO_HANDLER_READ].Overlapped.hEvent == 0)  {
            pTCB->ReqInfo[CS_UIO_HANDLER_READ].Overlapped.hEvent =
                CreateEvent(NULL,TRUE,FALSE,NULL) ;
            if (stricmp(pIoControl->pFileInfo->sFileName,CONSOLE_NAME) == 0) {
                pTCB->bIsConsole = TRUE ;
                pTCB->bIgnoreInvHand = TRUE ;
                pIOPB->bImmediate = TRUE ;
            }
            vPipeCheck(pTCB) ;
        }
        pIOPB->IoBuf[CS_UIO_HANDLER_READ].uwIndex = 0 ; // empty buffer
        /*
         * ProcessReadData() will first consult the CS-internal read buffer
         * for any latent data.  if the request can be completed
         * immediately, it will finish the read request.  otherwise it will
         * queue an overlapped read.
         */
        if (!pIoControl->Flags.bNoOverlapped)  {
            pTCB->uActiveIo |= 1<<CS_UIO_HANDLER_READ ; // read active
        }
        vNtProcessReadData(pTCB) ;          // process pending read data
    }
    if (!pIoControl->Flags.bNoOverlapped)  {    // if using overlapped I/O
        vNtReleaseTCB(pTCB) ;                   // release the TCB
    }
/*
 * now enter the wait loop.  this is an alertable wait on TRSem.  we're
 * watching for WAIT_OBJECT_0 (meaning TRSem is set and we need to abort
 * the I/O).  WAIT_IO_COMPLETION is the only other acceptable wait status,
 * and causes us to continue cycling through the loop.
 *
 * note that the abort action is to finish the user-requested I/O operation
 * immediately, and then zap the TCB thread handle and exit.  the primary
 * thread will detect that this thread has died, and start a new thread to
 * process the next request (during the initiation of the next request).
 */
    while (pTCB->uActiveIo != 0)  {             // while more I/O pending
        Status = WaitForSingleObjectEx(pTCB->Tcb.hTRSem,INFINITE,TRUE) ;
        if (Status == WAIT_OBJECT_0)  {         // if I/O is being cancelled
            pIOPB->rIoStatus = SERVSTAT_TO_RETCODE(ERROR_OPERATION_ABORTED) ;
            pIOPB->puwIoStatus[IOS_TRANSFER_COUNT] =
                pIOPB->IoBuf[pTCB->iHandlerType].uwIndex ;
            /*
             * do NOT release the TCB here - otherwise there will be a race
             * in WaitTCB.
             */
            ReleaseSemaphore(pTCB->Tcb.hEventSem,1,NULL) ;  // "set" the event
            pTCB->Tcb.hThread = INVALID_HANDLE_VALUE ;  // zap handle
            _endthread() ;                      // terminate self
        }
        else if (Status != WAIT_IO_COMPLETION)  {   // something bad
            fprintf(stderr,"NTIO: Unexpected WFSOE status %lu\n",Status) ;
            exit(10) ;
        }
    }
/*
 * at this point, there are no pending I/O operations on the device handle.
 * all I/O completion statuses have been stored in the ReqInfo array in the
 * TCB.  report the operation status to pIOPB->rIoStatus and release the
 * completion event semaphore.  note that if rIoStatus is non-zero, it means
 * that the read-completion handler detected an I/O error for which NT does
 * not provide an associated "canonical" error code - probably mapped back
 * via call to ClearCommError.
 */
    if (pIOPB->rIoStatus == 0)  {           // if error not already mapped
        pIOPB->rIoStatus = SERVSTAT_TO_RETCODE(
            pTCB->ReqInfo[pTCB->iHandlerType].dwIoStatus) ;
    }
    pIOPB->puwIoStatus[IOS_TRANSFER_COUNT] =
        pIOPB->IoBuf[pTCB->iHandlerType].uwIndex ;
    vNtReleaseTCB(pTCB) ;                       // release the TCB
    ReleaseSemaphore(pTCB->Tcb.hEventSem,1,NULL) ;  // "set" the event
    return(0) ;
}

SERVSTAT
CsUnixQueueIoX(
    int iHandlerType,                       /* I -  read/write */
    IO_CONTROL *pIoControl,                 /* I -> I/O control block */
    void *pvBuffer,                         /* I -> I/O buffer */
    UWORD uwLength,                         /* I -  I/O length */
    int (*iStart)(CSTCB *)
){
    CSIOTCB     *pTCB ;
    P_IOPB      pIOPB ;
    IO_BUFFER   *pIoBuf ;

    pTCB = pIoControl->pvIoTCB ;            /* get TCB pointer */
    pIOPB = &_IOPB(pIoControl) ;            /*  and IOPB pointer */
    vNtWaitTCB(pTCB) ;                      /* wait for TCB access */
/*
 * at this point, we have everything we need to start this I/O.  clear
 * the completion event, zero the IOSB, rIoStatus, and set up to fire
 * the thread.
 */
    if (!CS_SUCCESS(rCsClearEvent(pIOPB->uwEventFlag)))  {
        return(ERROR_INVALID_FLAG_NUMBER) ; /* invalid event flag */
    }
    pIOPB->puwIoStatus[IOS_STATUS] =        /* reset I/O status info */
        pIOPB->puwIoStatus[IOS_TRANSFER_COUNT] =
        pIOPB->puwIoStatus[IOS_DEVICE_SPECIFIC] =
        pIOPB->puwIoStatus[IOS_TERMINATOR_SIZE] = 0 ;
    pIOPB->rIoStatus = 0 ;                  /* mark no I/O status */
    pTCB->Tcb.hEventSem =
        pCsCvt->hEfSemHandle[pIOPB->uwEventFlag-CS_MIN_EVENT_NUMBER] ;
    pTCB->iHandlerType = iHandlerType ;     /* remember READ/WRITE */
/*
 * determine whether we're doing a read, write, or a read-after-write
 * request.  set up the IO_BUFFER members accordingly.  if this is a
 * packet mode file, then put the length in the uwUsed member of the
 * read I/O buffer, and set the length to sizeof (UWORD) to pick up the
 * count.
 */
    pIOPB->IoBuf[CS_UIO_HANDLER_READ].pcBuffer =
        pIOPB->IoBuf[CS_UIO_HANDLER_WRITE].pcBuffer = NULL ;
    if (iHandlerType == CS_UIO_HANDLER_READ)  { /* if we're doing a read */
        pIoBuf = &pIOPB->IoBuf[CS_UIO_HANDLER_READ] ;
        if (!pIoControl->Flags.bPacket)  {  /* if raw (byte stream) mode */
            pIoBuf->pcBuffer = pvBuffer ;
            pIoBuf->uwAllocated = uwLength ;
            if (pIOPB->uwLength > 0)  {     /* if read-after-write */
                pIOPB->IoBuf[CS_UIO_HANDLER_WRITE].pcBuffer =
                    pIOPB->pvBuffer ;
                pIOPB->IoBuf[CS_UIO_HANDLER_WRITE].uwAllocated =
                    pIOPB->uwLength ;
            }
        }
        else  {                             /* packet mode */
            /*
             * in packet mode, we set up the initial read targetted for
             * the packet size word in the TCB, and remember the user
             * read buffer in UserPktBuf.
             */
            pTCB->UserPktBuf.pcBuffer = pvBuffer ;  // remember user
            pTCB->UserPktBuf.uwAllocated = uwLength ;   //  read buffer
            pIoBuf->pcBuffer = (char *)&pTCB->uwPacketSize ;
            pIoBuf->uwAllocated = sizeof pTCB->uwPacketSize ;
        }
    }
    else if (iHandlerType == CS_UIO_HANDLER_WRITE)  {
        pIOPB->IoBuf[CS_UIO_HANDLER_WRITE].pcBuffer = pvBuffer ;
        pIOPB->IoBuf[CS_UIO_HANDLER_WRITE].uwAllocated = uwLength ;
    }
/*
 * fire off the thread.  if the request is blocking, then wait on the
 * appropriate event.
 */
    vNtThreadRequest((CSTCB *)pTCB,iStart) ;
    if (pIOPB->bBlocking)  {                /* if blocking request */
        __CS_EVENT_T EventWaitMask[__CS_NEVA] ;     /* mask of events to wait on */
        memset(EventWaitMask,0,sizeof EventWaitMask) ;
        __CS_EVENT_SET(EventWaitMask,pIOPB->uwEventFlag) ;
        vCsUnixWaitEvents(EventWaitMask) ;
    }
    return(NO_ERROR) ;
}

SERVSTAT
CsUnixQueueIo(
    int iHandlerType,                       /* I -  read/write */
    IO_CONTROL *pIoControl,                 /* I -> I/O control block */
    void *pvBuffer,                         /* I -> I/O buffer */
    UWORD uwLength                          /* I -  I/O length */
){
    return(CsUnixQueueIoX(
        iHandlerType,
        pIoControl,
        pvBuffer,
        uwLength,
        iNtStartIo
    )) ;
}

RETCODE
rCsUnixCancelIo(
    IO_CONTROL *pIoControl
){
/*
 * this routine is called to cancel any pending I/O on the file implied by
 * the specified I/O control block.  the thread will ultimately respond to
 * the request by releasing the TCB.  however, if I/O is active, the thread
 * will finish the I/O (setting the appropriate event), and then exit.
 * the next call to vNtWaitTCB will detect the death of the thread, and
 * respond by restarting it.  the new thread will release the TCB before
 * entering its request-wait loop.
 */
    CSTCB *pTCB ;

    pTCB = pIoControl->pvIoTCB ;            /* get TCB pointer */
    vNtWaitTCB(pTCB) ;                      /* wait for TCB access */
    vNtThreadRequest(pTCB,iNullRequest) ;   /* abort I/O */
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
    pIoControl->hRead = pIoControl->pDupIoControl->hRead ;
    pIoControl->hWrite = pIoControl->pDupIoControl->hWrite ;
    _IOPB(pIoControl).Flags.bFreeEventOnClose = FALSE ;
    return(rCsNtOpenHandle(pIoControl,pIoControl->pDupIoControl->hDevice)) ;
}

RETCODE
rCsUnixCloseFile(
    IO_CONTROL  *pIoControl
){
/*
 * this is called from rCsLowLevelClose.  for NT, this routine is a no-op
 * because the real work is done in FreeIoc.
 */
    return(CS_RETCODE_SUCCESS) ;
}

HANDLE
hCsNtDuplicateHandle(
    HANDLE  hSource,
    BOOLEAN bInherit,
    DWORD   dwOptions,
    DWORD   dwAccess
){
    HANDLE  hResult ;
    HANDLE  hMyProcess = GetCurrentProcess() ;

    if (DuplicateHandle(hMyProcess,hSource,hMyProcess,&hResult,
        dwAccess,bInherit,dwOptions))  {
        return(hResult) ;
    }
    return(INVALID_HANDLE_VALUE) ;
}

RETCODE
rCsNonBlockingTCPOpen(
    IO_CONTROL          *pIoControl
){
    RETCODE     rc ;
    CS_NET_FILE_INFO *pNetInfo = (CS_NET_FILE_INFO *)pIoControl->
        pvProcessSpecificImpureData ;   /* pick up NetInfo pointer */
/*
 * this routine is called from rCsTCPOpen when CSIO_ASYOPEN is set in the
 * uwFlags argument of a CsIoOpen call for a TCP network file.  the socket
 * has already been allocated, and is in pNetInfo->Socket.  pNetInfo has
 * also been populated with the parsed representation of the requested
 * file name.  the two fields of interest are the host name and the port.
 */
    if (!CS_SUCCESS(rc=rCsGetEventNumber(&_IOPB(pIoControl).uwEventFlag)))  {
        return(rc) ;                        /* no event - we lose */
    }
    _IOPB(pIoControl).Flags.bFreeEventOnClose = TRUE ;
    return(rCsUnixOpenSocket(pIoControl,pNetInfo->Socket,pNetInfo->uwFlags)) ;
}
