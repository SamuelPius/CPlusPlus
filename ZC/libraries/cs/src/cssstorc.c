#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsServStatToRetCode - Map service status to return code.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       Macro call:
*
*       #include    "cs.h"
*
*       RETCODE
*       SERVSTAT_TO_RETCODE(
*           SERVSTAT    ServiceStatus           /* I  service status */
*       ) ;
*+
*       RETCODE
*       rCsServStatToRetCode(
*           SERVSTAT    ServiceStatus           /* I  service status */
*       ) ;
*
*-  Description:
*       Maps the specified system-specific service status to a RETCODE.
*
*-  Algorithm:
*       NOS:
*           Build return code by indexing the reason code and status code
*               mapping tables with the specified service status.
*       VMS:
*           Search the error table for the specified condition value.
*           IF the condition value was in the table THEN
*               RETURN the corresponding return code.
*           ELSE
*               Map the VMS severity level to the corresponding CS status
*                   value.
*               RETURN 'RETURN_CODE(that status,CS_REASON_UNSPECIFIED))'.
*           ENDIF.
*
*-  Implicit Inputs:
*       NOS:
*           GpuwNosReason       - The NOS error -> reason code mapping table
*           GpuwNosStatus       - The NOS error -> status code mapping table
*       VMS:
*           pErrorTable     - The error code mapping table.
*-  Implicit Outputs:
*-  Return Values:
*       Any return code listed in the error table.
*       When the error is not found, a return code whose status is one of:
*       CS_STATUS_SUCCESS, CS_STATUS_WARNING, CS_STATUS_ERROR, CS_STATUS_FATAL
*           with reason CS_REASON_SPECIFIED.
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       VMS operating system.
*       NOS
*-  Notes:
*+  Revision History:
***************************************************************************
#endif

#include    "cs.h"                              /* Common Services def's */
#include    "csintrnl.h"                        /* internal defs */

#if defined(WNT)
#include <windows.h>
#include <process.h>

extern CS_CVT *pCsCvt ;
extern FILE *GpfArcsLog ;
#endif  /* defined(WNT) */

#include <string.h>

#undef GENERATED

#ifdef VMS
#define  GENERATED

#include    <ssdef.h>                           /* system service errors */
#include    <stsdef.h>                          /* STS$ definitions */
#include    <descrip.h>                         /* descriptor definitions */
#include    <errno.h>

struct errtab  {
    SERVSTAT    Mask ;                          /* mask to use for test */
    SERVSTAT    Status ;                        /* service status */
    RETCODE     rReturnCode ;                   /* corresponding return code */
} ;

#define MSG(v,r)  { STS$M_MSG_NO,v,r }
#define STS(v,r)  { ~(STS$M_CONTROL),v,r }

static struct errtab pErrorTable[] = {
/* note that SS$_NORMAL is the same as SS$_WASCLR. */
    STS(SS$_NORMAL,RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)),
    STS(SS$_WASSET,RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_EVENT_WAS_SET)),
    MSG(SS$_ACCVIO,RETURN_CODE(CS_STATUS_ERROR,CS_REASON_UNSPECIFIED)),
    STS(SS$_INSFMEM,RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_MEMORY)),
    STS(SS$_CREATED,RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_CREATED)),
    STS(SS$_NOSUCHSEC,RETURN_CODE(CS_STATUS_ERROR,CS_REASON_UNKNOWN_SHMEM)),
    STS(SS$_DEVALLOC,RETURN_CODE(CS_STATUS_ERROR,CS_REASON_DEVICE_ALLOCATED)),
    STS(SS$_IVDEVNAM,
        RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INVALID_DEVICE_NAME)),
    MSG(SS$_LINKABORT,
        RETURN_CODE(CS_STATUS_ERROR,CS_REASON_LINKDISCONNECT)),
    MSG(SS$_REMOTE,                 /* remote connect succeeded */
        RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)),
    MSG(SS$_IVCHAN,                 /* invalid I/O channel */
        RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INVALID_CHANNEL)),
    MSG(SS$_NOIOCHAN,               /* no I/O channel available */
        RETURN_CODE(CS_STATUS_FATAL,CS_REASON_NO_CHANNEL)),
    STS(SS$_TIMEOUT,RETURN_CODE(CS_STATUS_ERROR,CS_REASON_TIMEOUT)),
    STS(SS$_NOTQUEUED,RETURN_CODE(CS_STATUS_WARNING,CS_REASON_NOT_QUEUED)),
    STS(SS$_ENDOFFILE,RETURN_CODE(CS_STATUS_ERROR,CS_REASON_EOF)),
    STS(SS$_ABORT,RETURN_CODE(CS_STATUS_ERROR,CS_REASON_ABORT))
} ;
#define N_ERRTAB ((sizeof pErrorTable)/(sizeof pErrorTable[0]))

RETCODE
rCsServStatToRetCode(
    SERVSTAT    Status                          /* I  - service status */
){
    int i ;                                     /* loop control */
    UWORD   uwStatus ;
    char    sErrorText[256+1] ;
    struct dsc$descriptor ErrorDesc ;
    UWORD   uwMsgLen ;

    for (i=0 ; i<N_ERRTAB ; i++)  {
        if ((pErrorTable[i].Status & pErrorTable[i].Mask) ==
            (Status & pErrorTable[i].Mask))  {            /* if it matches */
            return(pErrorTable[i].rReturnCode) ;
        }
    }
/*
 * the service status could not be found in the table, map the status based
 * solely on the severity level.  if it is success, just return a success
 * indication to the caller.  otherwise return the appropriate severity
 * level (mapped into CS terms) but print out the associated error
 * message text as best we can determine from VMS.  note that certain error
 * codes cannot be printed in detail because the messages are buried inside
 * the application which generated them, and are not available system-wide.
 */
    switch ($VMS_STATUS_SEVERITY(Status))  {    /* dispatch on severity */
        case STS$K_SUCCESS:  {                  /* success */
            return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)) ;
        }
        case STS$K_INFO:  {                     /* informational */
            uwStatus = CS_STATUS_SUCCESS ;
            break ;
        }
        case STS$K_WARNING:  {                  /* warning */
            uwStatus = CS_STATUS_WARNING ;
            break ;
        }
        case STS$K_ERROR:  {                    /* error */
            uwStatus = CS_STATUS_ERROR ;
            break ;
        }
        case STS$K_SEVERE:  {                   /* severe */
            uwStatus = CS_STATUS_SEVERE ;
            break ;
        }
    }
/*
 * get the (hopefully!) informative error text and print it.
 */
    ErrorDesc.dsc$w_length = sizeof sErrorText-1 ;
    ErrorDesc.dsc$b_dtype = DSC$K_DTYPE_T ;
    ErrorDesc.dsc$b_class = DSC$K_CLASS_S ;
    ErrorDesc.dsc$a_pointer = sErrorText ;
    if (!(sys$getmsg(Status,&uwMsgLen,&ErrorDesc,1,0)&1))  {
        strcpy(sErrorText,"sys$getmsg failure!") ;
    }
    else  {
        sErrorText[uwMsgLen] = 0 ;
    }

    CS_LPRINTF("Unknown VMSerr 0x%lX = '%s'",Status,sErrorText) ;

    return(RETURN_CODE(uwStatus,CS_REASON_UNSPECIFIED)) ;
}
#endif  /* VMS */

#ifdef NOS
#define GENERATED

static UWORD puwNosStatus[] = { CS_STATUS_ERROR, CS_STATUS_SUCCESS } ;
static UWORD puwNosReason[] = {
    CS_REASON_UNSPECIFIED,              /* 0  - General success/fail */
    CS_REASON_UNSPECIFIED,              /* 1  - Unused */
    CS_REASON_INSUF_MEMORY,             /* 2  - Insufficient memory */
    CS_REASON_INVALID_EVENT,            /* 3  - Bad event flag number */
    CS_REASON_EVENT_WAS_SET,            /* 4  - Event flag was set */
    CS_REASON_UNSPECIFIED,              /* 5  - Unused */
    CS_REASON_NO_CHANNEL,               /* 6  - No I/O channel available */
    CS_REASON_INVALID_CHANNEL,          /* 7  - Invalid I/O channel */
    CS_REASON_UNSUPPORTED_CONFIG,       /* 8  - Unsupported config option */
    CS_REASON_INSUF_ARG,                /* 9  - Insufficient arguments */
    CS_REASON_BAD_CONFIG_FORMAT,        /* 10 - Bad Config record format */
    CS_REASON_ISR_TABLE_FULL,           /* 11 - ISR table full */
    CS_REASON_POLL_FULL,                /* 12 - Poll table full */
    CS_REASON_ABORT,                    /* 13 - I/O was aborted */
    CS_REASON_INVALID_BUFFER,           /* 14 - Invalid buffer */
    CS_REASON_INVALID_FUNCTION,         /* 15 - Invalid I/O function code */
    CS_REASON_CREATED,                  /* 16 - Memory section created */
    CS_REASON_INVALID_PRIORITY,         /* 17 - Invalid priority */
    CS_REASON_NO_DEVICE,                /* 18 - No such device found */
    CS_REASON_PARITY,                   /* 19 - Parity error */
    CS_REASON_FRAMING,                  /* 20 - Framing error */
    CS_REASON_OVERRUN,                  /* 21 - Data overrun error */
    CS_REASON_CHANNEL_NOT_ASSIGNED,     /* 22 - Channel not assigned */
    CS_REASON_INVALID_BIT_NUMBER,       /* 23 - Invalid bit number */
    CS_REASON_INVALID_BAUD_RATE,        /* 24 - Invalid baud rate */
    CS_REASON_INVALID_PARITY,           /* 25 - Invalid parity */
    CS_REASON_INVALID_STOPBITS,         /* 26 - Invalid # of stop bits */
    CS_REASON_INVALID_DATABITS,         /* 27 - Invalid # of data bits */
    CS_REASON_IO_WAS_CANCELLED,         /* 28 - I/O request was cancelled */
    CS_REASON_DUPLICATE_DEVICE,         /* 29 - Duplicate device name */
    CS_REASON_BAD_STACK_SIZE,           /* 30 - Bad stack size */
    CS_REASON_UNKNOWN_ROUTINE,          /* 31 - Unknown routine name */
    CS_REASON_INVALID_ITEM_SIZE,        /* 32 - Invalid item size */
    CS_REASON_NO_PROCESS_SLOT,          /* 33 - No process/task slot avail. */
    CS_REASON_INVALID_PID,              /* 34 - Invalid process/task ID */
    CS_REASON_UNKNOWN_SHMEM,            /* 35 - Unknown shared memory name */
    CS_REASON_UNKNOWN_NODE,             /* 36 - Unknown node name */
    CS_REASON_CONNECTFAIL,              /* 37 - Connection failed */
    CS_REASON_UNEXPECTED_IOERR,         /* 38 - Unexpected I/O error */
    CS_REASON_LINKDISCONNECT,           /* 39 - Link disconnected */
    CS_REASON_NO_SUCH_TASK              /* 40 - No such task */
} ;

RETCODE
rCsServStatToRetCode(
    SERVSTAT    Status                          /* I  - service status */
){
    return(RETURN_CODE(puwNosStatus[Status&1],
        puwNosReason[((UWORD)Status)>>1])) ;    /* yield approp. RETCODE */
}
#endif /* NOS */

#if defined(WNT)
#define GENERATED

RETCODE
rCsServStatToRetCode(
    SERVSTAT    Status                          /* I  - service status */
){
#define ERRMAP(_nte,_css,_csr) \
    case _nte: { \
        return(RETURN_CODE(CS_STATUS_##_css,CS_REASON_##_csr)) ; \
    }

    switch (Status)  {
        ERRMAP(NO_ERROR,SUCCESS,UNSPECIFIED) ;
        ERRMAP(WAIT_TIMEOUT,ERROR,TIMEOUT) ;
        ERRMAP(ERROR_OPERATION_ABORTED,ERROR,ABORT) ;
        ERRMAP(ERROR_INVALID_FLAG_NUMBER,ERROR,INVALID_EVENT) ;
        ERRMAP(ERROR_HANDLE_EOF,ERROR,UNSPECIFIED) ;    /* need an EOF! */
        ERRMAP(ERROR_FILE_NOT_FOUND,ERROR,FILE_NOT_FOUND) ;
        ERRMAP(ERROR_PATH_NOT_FOUND,ERROR,PATH_NOT_FOUND) ;
        ERRMAP(ERROR_BAD_NETPATH,ERROR,BAD_NETPATH) ;
        ERRMAP(WSAECONNREFUSED,ERROR,CONNECTFAIL) ;
        ERRMAP(WSAEADDRNOTAVAIL,ERROR,BAD_NETPATH) ;
        default:  {
            CS_LPRINTF(
                "Status = %ld, LastError = %ld\n",
                Status,GetLastError()) ;
            return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_UNSPECIFIED)) ;
        }
   }
}
#endif /* WNT */

#if !defined(GENERATED) || defined(VMS)
#if !defined(VMS)

#include <unistd.h>
#include <errno.h>

#else

#undef ERRMAP

#endif
#include "csintrnl.h"

#if !defined(VAXC)

#define ERRMAP(_sye,_css,_csr) \
    case _sye: { \
        return(RETURN_CODE(CS_STATUS_##_css,CS_REASON_##_csr)) ; \
    }

#else

#define ERRMAP(_sye,_css,_csr) \
    case _sye: { \
        return(RETURN_CODE(CS_STATUS_/**/_css,CS_REASON_/**/_csr)) ; \
    }

#endif


RETCODE
#if defined(VMS)
rCsErrnoToRetCode(
#else
rCsServStatToRetCode(
#endif
    SERVSTAT    Status                          /* I  - service status */
){
    switch (Status)  {
#if defined(EOK)
        ERRMAP(EOK,SUCCESS,UNSPECIFIED) ;       /* success */
#else
        ERRMAP(0,SUCCESS,UNSPECIFIED) ;
#endif
        ERRMAP(ENOENT,WARNING,NONEXISTENT) ;    /* no such file */
        ERRMAP(ESRCH,WARNING,NONEXISTENT) ;     /* no such process */
        ERRMAP(EPERM,ERROR,INSUF_PRIV) ;    /* priv viol */
        ERRMAP(EINVAL,ERROR,INVALID_FUNCTION) ;
#if defined(ECONNREFUSED)
        ERRMAP(ECONNREFUSED,ERROR,CONNECTFAIL) ;    /* connection refused (TCP) */
#endif
        default:  {
            CS_LPRINTF("errno %d: '%s'\n",Status,strerror(Status)) ;
            return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_UNSPECIFIED)) ;
        }
    }
}

#endif  /* !defined(GENERATED) */
