/* csintrl.h - Common services internal definitions. */

#ifndef _CSINTRNL_H_DEFINED
#define _CSINTRNL_H_DEFINED

#include <stdlib.h>
#include "cslowio.h"

#if defined(WNT)
#include <windows.h>
#endif

#if defined(__QNX4__)
#include <sys/kernel.h>
#endif

#define CS_UIO_HANDLER_READ      0
#define CS_UIO_HANDLER_WRITE     1
#define CS_UIO_MAX_HANDLER_TYPE  2
#define CS_UIO_READ_SIZE         128    /* internal read buffer size */


/*
 * end internal I/O  definitions.
 */
typedef ULONGWORD __CS_EVENT_T ;
#define __CS_EVS ((sizeof (__CS_EVENT_T))*8)
#define __CS_NEVA   \
    ((CS_MAX_EVENT_NUMBER-CS_MIN_EVENT_NUMBER+__CS_EVS)/__CS_EVS)

#define __CS_EVENT_BIT_S(_ev)   (((_ev)-CS_MIN_EVENT_NUMBER)&(__CS_EVS-1))
#define __CS_EVENT_MASK(_ev)    (1<<(__CS_EVENT_BIT_S(_ev)))

#ifdef NOS
#define EVENT_TO_BIT(_ev)   FLAG_TO_BIT(_ev)
#else
/*
 * this looks a little wierd, but the original definition of EVENT_TO_BIT
 * required the user to subtract CS_MIN_EVENT_NUMBER on input to the
 * macro.  CS does not use EVENT_TO_BIT any more, and it probably should
 * be left undefined, except that would cause potential compile errors
 * in code outside CS...
 */
#define EVENT_TO_BIT(_ev)   __CS_EVENT_MASK((_ev)+CS_MIN_EVENT_NUMBER)
#endif

#define __CS_EVENT_SET(pev,b)    \
    ((pev)[((b)-CS_MIN_EVENT_NUMBER)/__CS_EVS]  |= __CS_EVENT_MASK(b))

#define __CS_EVENT_CLR(pev,b)    \
    ((pev)[((b)-CS_MIN_EVENT_NUMBER)/__CS_EVS]  &= ~__CS_EVENT_MASK(b))

#define __CS_EVENT_ISSET(pev,b)    \
    ((pev)[((b)-CS_MIN_EVENT_NUMBER)/__CS_EVS]  & __CS_EVENT_MASK(b))

#define __CS_EVENT_ISCLR(pev,b)    (!(__CS_EVENT_ISSET(pev,b)))


#define SERVSTAT_TO_RETCODE(x)          rCsServStatToRetCode(x)

#define CS_SIZE_TEMPBUFF    180

#define CONFIG_REC_KEY      0
#define CONFIG_IO_FILE      1
#define CONFIG_IO_TYPE      2
#define CONFIG_IO_FILENAME  3
#define CONFIG_IO_FILEMODE  4
#define CONFIG_DEBUG_COMP   1
#define CONFIG_DEBUG_TYPE   2

#define ARCS_NAME       "ARCS.CFG"      /* Default config file name     */
#define ARCS_LOG_NAME   "ARCS.LOG"      /* Default log file name        */
#define ARCS_ALL        "ARCSALL"       /* ALL tasks id                 */
/*
 * internal I/O definitions.
 */

struct  _file_info  {                           /* file information block */
    UWORD   uwReferenceCount ;                  /* reference count */
    char    *sFileName ;                        /* -> file name */
} ;
typedef struct _file_info FILE_INFO ;

struct _io_control  {
    struct _io_control *pIoControl ;            /* system specific IOCB */
    FILE_INFO       *pFileInfo ;                /* -> file information */
    size_t          SystemSpecificImpureSize ;  /* size of sys. spec. impure */
    void            *pvSystemSpecificImpureData ;/* as the name implies */
    size_t          ProcessSpecificImpureSize ;  /* size of proc. spec.impure */
    void            *pvProcessSpecificImpureData ;/* ditto               */
    struct _io_functions *IoFunctions ;         /* IO functions         */
    struct  {
        unsigned bIsSocket :1 ;             /* true if socket */
        unsigned bIsUDP :1 ;                /* true if UDP socket */
        unsigned bIsPipe :1 ;               /* true if pipe */
#if defined(WNT)
        unsigned bNoOverlapped :1 ;         /* true if can't use overlapped I/O */
#endif
        unsigned bPacket :1 ;               /* true if packet mode */
        unsigned bFailAllIo :1 ;            /* true to fail all I/O */
        unsigned bUseSelect :1 ;            /* true if uses select */
        unsigned bAsyOpen:1 ;               /* true if async open */
        unsigned bText :1 ;                 /* true if opened in text mode */
        unsigned bSelectEnabled :1 ;        /* true if select enabled */
        unsigned bIgnoreWriteEcho :1 ;      /* true if to ignore echo from */
                                            /*  a write (for RS-485) */
#if defined(__linux__)
        unsigned bBroadEmu :1 ;             /* enable broadcast emulation */
        unsigned bIsDio ;                   /* true if DIO (Linux) */
#endif
    } Flags ;

#if defined(CS_UNIX_IO)

#if defined(__QNX4__)
        int             iReadArmed ;    /* true if read is armed */
        int             iWriteArmed ;   /* true if write is armed */
        pid_t           ResManPid ;     /* PID of associated resource mgr */
        pid_t           ReadPid ;       /* pid of read-ready proxy */
        pid_t           WritePid ;      /* pid of write-done proxy */
#endif /* QNX */
#if defined(ARCS_POSIX_1)
        pid_t           ResolvePid ;    /* pid of pending name resolver proc */
#endif

#if defined(WNT)
    HANDLE          hDevice ;                   // device handle
    HANDLE          hRead ;                     // read handle
    HANDLE          hWrite ;                    // write handle
    void            *pvIoTCB ;                  // -> I/O TCB
    void            *pvAsyncOpenObject ;        // -> async open object */
#else
    int             Fd ;                        /* file descriptor num. */
    int             ReadFd ;                    /* read file descriptor */
    int             WriteFd ;                   /* write file descriptor */
    int             AuxFd ;                     /* auxilliary file descriptor */
#endif  /* defined(WNT) */
    struct _io_control *pLowNextFile ;          /* low level next file  */
#endif /* CS_UNIX_IO */
    void            (*vFreeIoc)(struct _io_control *) ; /* -> IOC free rtn. */
    FILE            *Fp ;                       /* file pointer         */
    IO_TYPE         eIoType ;                   /* IO type              */
    CS_FILE         FileNo ;                    /* arcs file number     */
    fpos_t          position ;                  /* gets file position   */
    int             iEof ;                      /* eof indicator        */
    int             iError ;                    /* last error no        */
/*
 * when pDupIoControl is non-NULL, it means this file was "opened" via
 * the duplication of the file pointed to by pDupIoControl.  iDupCount
 * contains a count of the number of open files which duplicate this file.
 * a file cannot be closed as long as iDupCount is > 0.
 */
    struct _io_control *pDupIoControl ;         /* -> duplicated file */
    int             iDupCount ;                 /* # times this file duped */
} ;
typedef struct _io_control IO_CONTROL ;

struct _io_functions {
    RETCODE (*rCsLowLevelOpen)                  /* low level open       */
        (struct _io_control *, OPEN_MODE, UWORD);
    RETCODE (*rCsLowLevelRead)                  /* low level read       */
        (P_VOID, size_t, size_t, size_t *, struct _io_control *);
    RETCODE (*rCsLowLevelWrite)                 /* low level write      */
        (P_VOID, size_t, size_t, size_t *, struct _io_control *);
    RETCODE (*rCsLowLevelControl)               /* low level control    */
        (struct _io_control *, UWORD, ULONGWORD, void *) ;
    RETCODE (*rCsLowLevelClose)                 /* low level close      */
        (struct _io_control *) ;
};
typedef struct _io_functions IO_FUNCTIONS;

typedef struct   {
    void    (*ppIoHandler)(struct _io_control *) ;   /* -> I/O handler routine */
    char    *pcBuffer ;         /* -> buffer */
    UWORD   uwUsed ;            /* current # of bytes used */
    UWORD   uwIndex ;           /* current buffer index */
    UWORD   uwAllocated ;       /* allocated size */
#if (!defined(WNT)) || defined(WNT4VMS)
/* for NT, this is in the TCB */
    UWORD   uwIgnoreCount ;     /* bytes to ignore */
#endif
    RETCODE rStatus ;           /* I/O status from handler */
    struct  {
        unsigned bUserPktData :1 ;  /* true if read/wrote user packet data */
    } Flags ;
} IO_BUFFER ;

struct io_parameter_block  {
    /*
     * 2002/01/01   S. Freyder      internal I/O completion routine support
     */
    void    (*vIoComplete)(struct _io_control *) ;
    UWORD   uwEventFlag ;                       /* event flag number */
/*
 * note that for Unix systems the IOS_STATUS element of the I/O status block
 * is not used.  instead the rIoStatus member contains a RETCODE I/O status
 * value.
 */
    UWORD   puwIoStatus[N_IO_STATUS] ;          /* I/O status block */
#define         IOS_STATUS          0           /* I/O completion status */
#define         IOS_TRANSFER_COUNT  1           /* transfer count */
#define         IOS_DEVICE_SPECIFIC 2           /* device specific */
#define         IOS_TERMINATOR_SIZE 3           /* size of terminator */
    BOOLEAN bBlocking ;                         /* true if blocking */
    TERM_TABLE  *pTermTable ;                   /* terminator table */
    void    *pvBuffer ;                         /* -> user I/O buffer */
    UWORD   uwLength ;                          /*  and length */
    void    *pvDevParams ;                      /* -> device specific params */

#ifdef VMS
    void    *pvASTAdr ;                         /* AST address */
    void    *pvASTPrm ;                         /* AST parameter */
#endif  /* VMS */

    IO_BUFFER   IoBuf[CS_UIO_MAX_HANDLER_TYPE] ;
    IO_BUFFER   ReadBuf ;                       /* CS-internal read buffer */
    IO_BUFFER   *pReadBuf ;                     /* -> read buffer info */
    UWORD       uwPacketSize ;
#if defined(CS_UNIX_IO)
    RETCODE     rIoStatus ;                     /* I/O status */
/*
 * pReadBuf points to a ReadBuf either in this IOPB, or in the IOPB
 * associated with a duplicated file.
 */
#if (!defined(WNT)) || defined(WNT4VMS)
/*
 * for NT, these are in the TCB (CSNTIO.C).
 */
    IO_BUFFER   UserPktReadBuf ;
#endif  /* defined(WNT) */
#endif  /* defined(CS_UNIX_IO) */
    struct  {
        unsigned bReadAfterWrite :1 ;   /* true if read-after-write */
        unsigned bUserPktData :1 ;      /* true if reading user packet data */
        unsigned bFreeEventOnClose :1 ; /* true if should free event on close */
#if defined(__QNX4__)
        unsigned bOutputDoneProxy :1 ;  /* true if device supports proxy */
                                        /*  indication for output done */
#endif
    } Flags ;
    BOOLEAN bImmediate ;                        /* true if immediate I/O */
} ;

typedef struct io_parameter_block IOPB ;
typedef IOPB *P_IOPB ;
/*
 * _IOPB(x) is the IOPB lvalue associated with the I/O control block
 * pointed to by _x.
 */
#define _DIB(_x)  ((DIB *)((_x)->pvSystemSpecificImpureData))
#define _IOPB(_x) (_DIB(_x)->IOPB)
#define _IOBUF    (_IOPB(pIoControl).IoBuf)

/* Please note that nos.h was intentionally moved down to this spot
 *   so that the definition of P_IOPB occurs above its use in nos.h
 */
#ifdef NOS
#include    "nos.h"                     /* NOS external definitions */
#endif

/*
 * CS_NET_FILE_INFO - network file information.
 *
 * note well!   the ordering of these constants is assumed by rCsParseNetFile
 *              contained in CSLONOPN.C.  they are in the same order as the
 *              keywords in the file name string:
 *              transport/device/nodename/object/username/password (DECnet)
 *              transport/device/hostname/port/username/password   (TCP)
 */
#define NETKEY_TRANSPORT    0
#define NETKEY_DEVICE       1
#define NETKEY_NODENAME     2
#define NETKEY_HOSTNAME     2
#define NETKEY_OBJECT       3
#define NETKEY_PORT         3
#define NETKEY_USERNAME     4
#define NETKEY_PASSWORD     5
#define N_NET_FILE_KEYWORDS 6

typedef struct  {
    char pucAddr[32] ;              /* sockaddr structure */
    size_t  Size ;
    int     Socket ;
    OPEN_MODE   Mode ;
    UWORD   uwFlags ;
    /*
     * note that the keyword pointers are pointers into the string contained
     * in sFileName - they are not to be free()'ed!
     */
    char        *psKeyword[N_NET_FILE_KEYWORDS] ;   /* keyword pointers */
    /*
     * when this structure is allocated, the allocated size includes enough
     * room for the file name string.
     */
    BOOLEAN     bConnect ;          /* true if connecting */
    void        *pvAddr ;           /* -> address structure */
    char        sFileName[1] ;      /* file name */
} CS_NET_FILE_INFO ;

/*
 * pre-defined (fixed) file names.
 */
#define STDMHIN_FILENAME    "STDMHIN"
#define STDMHOUT_FILENAME   "STDMHOUT"

#if defined(CS_UNIX_IO)
/*
 * for non-QNX systems, make CS_SET_SIGNALS call the appropriate routine.
 * for QNX, and WNT, it is not needed.
 */
#if !defined(__QNX4__) && !defined(WNT)
#define CS_SET_SIGNALS(_x) vCsUnixSetSignals(_x)
#else
#define CS_SET_SIGNALS(_x)
#endif /* !QNX */
#endif /* CS_UNIX_IO */
/*************************************************************************
 * common services environment variables
 *************************************************************************
 */

#if defined(VMS) || defined(NOS)
#define ARCS_TASKID_ENV "ARCSTASK"      /* TaskId Environment variable  */
#define ARCS_ENV        "ARCSCFG"       /* Config. Environment variable */
#define ARCS_LOG_ENV    "ARCSLOG"       /* Log environment variable     */
#else
#define ARCS_TASKID_ENV "arcstask"      /* Taskid Environment variable  */
#define ARCS_ENV        "arcscfg"       /* Config. Environment variable */
#define ARCS_LOG_ENV    "arcslog"       /* Log environment variable     */
#endif

#if 0
#define MH_IN           "MH_IN"         /* Message handler input        */
#define MH_OUT          "MH_OUT"        /* Message handler output       */
#endif

/*************************************************************************
 * memory management control block.
 *************************************************************************
 */
typedef struct cs_memblk {
        struct cs_memblk *next;     /* pointer to next block            */
        struct cs_memblk *previous; /* pointer to previous block        */
        P_VOID           pvMemBlk;  /* address of allocated memory      */
        size_t           size;      /* size of allocated memory         */
        CHAR             *cFileName; /* file name of requestor*/
        int              iLineNum;  /* line number of requestor         */
} CS_MEMBLK;

/*************************************************************************
 * tabled file name structure
 *************************************************************************
 */
struct _io_filename {
    struct _io_filename *next;      /* pointer to next file name        */
    CHAR   *sFileName ;             /* -> file name from IO record      */
    CHAR   *sResultName ;           /* -> resulting name from IO record */
    UWORD  wIoType ;                /* I/O type from IO record          */
};

struct _arcsfile {
    IO_CONTROL *pIoControl;
};

/*************************************************************************
 * message table structure
 *************************************************************************
 */
typedef struct {
    INT16   wMsgId ;                    /* message number               */
    UWORD   uwMsgStatus ;               /* message status               */
    INT16   wMsgDest ;                  /* destination                  */
    CHAR    *sMsgText ;                 /* message text                 */
} ARCS_MSG ;

/*************************************************************************
 * Language dependent table structure
 *************************************************************************
 */
typedef struct {
    TEXT_ID TextId ;                    /* text id tag                  */
    CHAR *sText ;                       /* pointer to text              */
} TEXT_TABLE ;

/*************************************************************************
 * config getnext continue information
 *************************************************************************
 */
typedef struct {
    CHAR            *sSearchKey ;       /* search key                   */
    PARSED_STRING   *pParsedString ;    /* callers parsed string        */
} CONFIG_GET_NEXT_STRUCT ;

#define CONFIG_GET_NEXT \
    pCsCvt->pIoConfigFile->pvProcessSpecificImpureData

/*************************************************************************
 * stacked message structure
 *************************************************************************
 */
typedef struct MSG_STACK_ITEM  {
    struct MSG_STACK_ITEM *pNext ;
    INT16   wMessageId ;
} MSG_STACK_ITEM ;

/*
 * data structures related to event handling.  these vary depending on the
 * operating system, and the synchronization and signalling techniques
 * employed.
 */
#if defined(CS_UNIX_IO)

#if !defined(WNT)
typedef struct {
    struct   {  
        fd_set      FdSet ;
    } Mask[CS_UIO_MAX_HANDLER_TYPE] ;
} SELECT_MASKS ;
#endif

#if defined(__QNX4__) || defined(__linux__)

#define CSU_MAX_EVENTS 8
/*
 * this represents the data passed in proxy messages triggered by various
 * CS-internal events.
 */
typedef struct   {
    UWORD Id ;                  /* event ID */
    pid_t Pid ;                 /* sender pid */
    union   {
        int iArg ;
        long lArg ;
        void *pArg ;
        char pcDebugMsg[4] ;
    } ;
    long    lAddr ;             /* address when reply from resolver */
    RETCODE rStatus ;           /* resolver (or other) status */
} CSU_EVENT_MSG ;
/*
 * per-event demultiplexing data structures.  an array of these in the CVT
 * is used to de-multiplex incoming proxy messages.
 */
typedef struct   {
    void (*vHandler)(pid_t *,CSU_EVENT_MSG *) ;
} CSU_EVENT ;
/*
 * when the registration of the debug handler is made, the following define
 * reflects the expected return value.  this is done so that the message
 * sender knows what message Id to put in the CSU_EVENT_MSG structure it is
 * going to send.  unlike the other proxy messages, the debug message is
 * created by the initiator of the debug event, instead of by the receiving
 * process.
 */
#define CS_HANDLER_DEBUG    0

struct _cs_action   {
    QUEUE qLinkage ;             /* must be first element */
    void (*vRoutine)(void *) ;
    void *pvParam ;
    BOOLEAN bPending ;
} ;
typedef struct _cs_action CS_ACTION ;

#endif


#if defined(WNT)

#define N_HANDLE_ACTIONS    8

typedef struct  {
    HANDLE  hObject ;
    void    (*vRoutine)(void *pvParam) ;
    void    *pvParam ;
} CS_HANDLE_ACTION ;

#endif
/*
 * Unix (well OK, non-VMS) timers.  there are 4 implementations (so far):
 * 
 * 1) POSIX.1+select() (ARCS_TIMER_FORKSEL)
 * 2) POSIX.4
 * 3) QNX
 * 4) WNT
 * 
 * POSIX.1+select() forks a separate process for each timer.  communication is
 * via pipes, and select() is used to implement the timing.
 * 
 * POSIX.4 uses timer_create(), timer_settime() in combination with a timer
 * array and extended signals - NYI.
 * 
 * QNX uses POSIX.4 timer logic, but uses proxies instead of extended signals.
 *
 * WNT uses I/O threads, and communicates via a CSTCB structure.  the actual
 * timing is via WaitForSingleObject with a timeout.
 */
#if defined(ARCS_TIMER_FORKSEL)
/*
 * data sent back from forked timer process to requestor to notify of timer
 * expiration.
 */
typedef struct  {
    UWORD uwEvent ;                    /* timer event number */
    UWORD uwSequence ;                 /* timer sequence number */
} CSU_TIMER_REPLY ;
/*
 * request made from requestor to forked timer process.  CSU_TIMER_REPLY is
 * sent back when the timer expires.
 */
typedef struct   {
    CSU_TIMER_REPLY  Info ;
    struct timeval   Timer ;
} CSU_TIMER_REQUEST ;

#endif /* ARCS_TIMER_FORKSEL */

typedef struct   {
#if defined(ARCS_POSIX_4)
    timer_t   TimerId ;        /* POSIX.4 timer id */
#endif
#if !defined(WNT)
#if !defined(__QNX4__)
    CS_ACTION TimerAction ;    /* timer action block */
#else
    pid_t     Pid ;            /* proxy triggered by timer expiration */
#endif /* QNX */
#else   /* WNT */
    void      *pvTimerTCB ;    /* -> timer TCB */
#endif  /* !WNT */

#if defined(ARCS_TIMER_FORKSEL)
    CSU_TIMER_REQUEST TimerRequest ;   /* timer request info */
    int       RequestFd ;      /* write end of request pipe */
    pid_t     ServerPid ;      /* pid of associated timer server */
#endif
    ULONGWORD ulCsTimerId ;    /* timer id from CsSetTimer */
    UWORD     uwEvent ;        /* event number */
    BOOLEAN   bTimerCreated ;  /* TRUE when timer has been created */
} CSU_TIMER ;

#endif /* defined(CS_UNIX_IO) */

/*
 *************************************************************************
 * common services communications vector, CVT
 *************************************************************************
 */
typedef struct cs_cvt {
        CS_MEMBLK  *CsMemBlkHead;   /* memory management que head   */
        CS_MEMBLK  *CsMemBlkTail;   /* memory management que tail   */
        IO_CONTROL *pIoLogFile;     /* log file io block            */
        IO_CONTROL *pIoConfigFile;  /* config file                  */
        IO_CONTROL *pIoConsole;     /* operator console             */
        struct _io_filename *filenames; /* IO filnames from config  */
        INT16       wCsIndent;      /* trace indent level           */
        INT16       wFileCount;     /* number of entries pArcsFiles */
        struct _arcsfile *pArcsFiles;   /* -> ARCS file table       */
        MSG_STACK_ITEM  MsgStackHead ;  /* message stack            */
        __CS_EVENT_T    EventNumbers[__CS_NEVA] ;    /* avail. event # mask      */
        CHAR        *sMhSharedMemoryName ;  /* -> MH shared memory name */
        CHAR        *sLockPrefix ;      /* -> lock prefix string */
        void        *pvMhSharedMemory ; /* -> MH shared memory section  */
        CS_EVENT_ROUTINE_BINDING *pEventBindings ; /* event/routine bind's */
        __CS_EVENT_T EventWaitMask[__CS_NEVA] ; /* mask of events to wait on */
        void        *pSB ;          /* -> user defined status block (used by csnewio) */
        void        *pCsApi ;       /* CSAPI control block */        
/*
 * debugging shared memory stuff.
 */
        void        *pvDebugMemory ;    /* -> debugging variables section */
        LOCK_STATUS DebugSharedMemoryLock ; /* debugging shared memory lock */
#if defined(MH_SM_LOCK)
        LOCK_STATUS MhSharedMemoryLock ; /* shared memory lock block */
#endif

#if defined(TS_SM_LOCK)
        LOCK_STATUS TsSharedMemoryLock ;    /* time services shmem lock */
#endif

#if defined(CS_UNIX_IO)
#if !defined(WNT)
        ULONGWORD   EventFlags[__CS_NEVA] ;   /* current event flag states   */
#else
    /*
     * for NT, each event flag is represented by a semaphore.  the following
     * array is indexed by EventNumber-CS_MIN_EVENT_NUMBER.  whenever an
     * event is manipulated in rCsSetEvent() or rCsClearEvent(), a check is
     * first made to see if the corresponding table entry is zero.  if so,
     * a call is made to vCsNtCreateEvent() to create the necessary
     * semaphore object and stash the handle in hEfSemHandle.  if creation
     * of a semaphore fails, the process is aborted.
     */
        HANDLE      hEfSemHandle[CS_MAX_EVENT_NUMBER-CS_MIN_EVENT_NUMBER+1] ;
     /*
      * HandleActions binds a call to a function to the signalled state of
      * a handle.
      */
        CS_HANDLE_ACTION HandleActions[N_HANDLE_ACTIONS] ;
        int         iNumHandleActions ;
#endif  /* !WNT */
    /*
     * timer info array - one entry per event.  timers are unique
     * on event number, and this array is indexed on event number.
     */
        CSU_TIMER   TimerInfo[CS_MAX_EVENT_NUMBER-CS_MIN_EVENT_NUMBER+1] ;
#if defined(ARCS_TIMER_FORKSEL)
    /*
     * the ReplyPipeWriteFd is used only by the timer servers.  the reply
     * file is used by the requestor process both to detect the need to
     * create the reply pipe, and to remember that it has been done.
     */
        int         ReplyPipeWriteFd ;   /* fd for write end of reply pipe */
        CS_FILE     TimerReplyFile ;     /* CS file for read end of pipe */
#endif /* ARCS_TIMER_FORKSEL */

#if !defined(WNT)
        int         MaxDevFd ;       /* highest device fd value     */
        IO_CONTROL  *pSelectList ;   /* listhead for select() files */
        SELECT_MASKS SelectMasks ;   /* current masks for select()  */
#endif  /* !WNT */

        /*
         * 2002/01/01   S. Freyder   support pipe reply for async resolve.
         */
        int         ResolvePipeWriteFd ;    /* write end of resolve pipe */
        CS_FILE     ResolveReplyFile ;  /* CS file for read end */
    
#if defined(__QNX4__)
        UWORD       uwNumEvents ;     /* current # of events registered  */
        CSU_EVENT   Event[CSU_MAX_EVENTS] ; /* event list           */
        int         iQnxReadEvent ;   /* read-ready event id        */
        int         iQnxWriteEvent ;  /* write-done event id        */
        int         iQnxTimerEvent ;  /* timer-expired event id     */
        int         iQnxResolveEvent ;  /* resolver reply event */
#else
#if !defined(WNT)
        QUEUE       WaitActions ;    /* wait action queue listhead  */
#if defined(__linux__)
        ULONGWORD       ulDioRdev ;     /* st_rdev of stat on /dev/arcsio */
#endif
#endif  /* !WNT */
#endif /* QNX */
#endif /* CS_UNIX_IO */
        CHAR  sTaskId[17];           /* taskid                      */
/*        struct csflags1 {  common services flags      */
/* Hawkinsj (8/9/99) Make csflags1 anonymous to satisfy MS-ESQL precompiler */
        struct  {           /* common services flags                */
            unsigned   uCsInit : 1;       /* CS initialized         */
            unsigned   uConfigLoaded : 1; /* config file in memory  */
            unsigned   uIsTFM : 1 ;     /* task is the TFM          */
            unsigned   uNoLogMhSend : 1 ;   /* don't log MH sends   */
            unsigned   bSockInitDone : 1 ;  /* set if sockets init'ed */
            unsigned   bTraceEnabled : 1 ;  /* set if tracing is enabled */
            unsigned   bFileInherit : 1 ;   /* set if inheritance enabled */
        } csflags1;
        
} CS_CVT;

/*************************************************************************
 * CS internal macros
 *************************************************************************
 */
#define CS_RETCODE_ERROR(_x) RETURN_CODE(CS_STATUS_ERROR, (_x))

#define CSDEBUG_ENTER \
    if(pCsCvt->csflags1.uCsInit == TRUE) { \
        CS_ENTER(sFuncName); \
    }

#define CSDEBUG_EXITR(_rc) \
        if(pCsCvt->csflags1.uCsInit == TRUE) {  \
            CS_EXIT(sFuncName, _rc) ; \
        } \
        return _rc ;

#define CSDEBUG_EXIT(_x, _rc) \
        if(pCsCvt->csflags1.uCsInit == TRUE) {  \
            CS_EXIT(sFuncName, _rc) ; \
        } \
        return _x ;

#include    "csintrnl.p"

#endif  /* _CSINTRNL_H_DEFINED */
