#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsFileIndependentControl - Common service independent control.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       RETCODE
*       rCsFileIndependentControl(
*           IO_CONTROL  *pIOCTL,                /* IO IO control block */
*           UWORD uwFunctionCode,               /* I  control operation */
*           ULONGWORD   lArgValue,              /* I  -  Argument value */
*           void        *pvArg                  /* IO -> Argument prt */
*       ) ;
*-  Description:
*       Preform independent control functions for files
*
*-  Algorithm:
*       For any file independent CSIOCTL function DO
*           IF the function requested is to SET an I/O parameter THEN
*               Set I/O the appropriate I/O paramater based on the
*                   CSIOCTL function.
*           ELSE
*           VMS:
*               IF the function is CSIOCTL_GET(CSIOCTL_TRANSFER_COUNT) THEN
*                   Add terminator size to I/O transfer size and store the
*                       result in the specified buffer.
*               ENDIF.
*           ENDIF.
*           ALL:
*               Return the appropriate I/O parameter in the specified buffer.
*       ENDFOR.
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       None
*              
*-  Messages Generated:
*       None
*              
*+  External Calls Referenced:
*       None
*              
*-  Screens Displayed:
*       None
*              
*-  Database Tables Accessed:
*       None
*              
*-  System Dependencies:
*       None
*              
*-  Notes:
*       None
*
*+  Revision History:
*       7-Oct-1996  S. Freyder      Do not add IOSB[3] to transfer count unless
*                                   it is a terminal device.  Specifically for
*                                   mailboxes it is the high 16 bits of the
*                                   sender PID!!!!
**************************************************************************
#endif

#include    "cs.h"
#include    "csintrnl.h"
#include    "csdib.h"                           /* device information block */

#if defined(__linux__)
#include <unistd.h>
#include <errno.h>
#endif

MODULE_ID;                                      /* module information */

RETCODE
rCsFileIndependentControl (
    IO_CONTROL  *pIOCTL,                        /* IO IO control block */
    UWORD uwFunctionCode,                       /* I  control operation */
    ULONGWORD   lArgValue,                      /* I  -  Argument value */
    void        *pvArg                          /* IO -> Argument prt */
){
    DIB         *pDIB ;                         /* device information block */
    IOPB        *pIOPB ;                        /* I/O parameter block */
    BOOLEAN     bSet ;                          /* Set function flag */

    pDIB = pIOCTL->pvSystemSpecificImpureData ; /* get -> device information */
    pIOPB = &(pDIB->IOPB) ;                     /* get -> I/O parameter block */

    bSet = uwFunctionCode&1 ;                   /* if requested SET function */
    uwFunctionCode = CSIOCTL_DEC_FUNC(uwFunctionCode) ; /* decode function */

    switch(uwFunctionCode) {
        case CSIOCTL_DEC_FUNC(CSIOCTL_IGNORE_WRITE_ECHO):  {
            if (bSet)  {                        /* if setting */
                pIOCTL->Flags.bIgnoreWriteEcho = lArgValue ;
            }
            else  {                             /* otherwise getting */
                *((BOOLEAN *)pvArg) = pIOCTL->Flags.bIgnoreWriteEcho ;
            }
            break ;
        }
#if defined(VMS) || defined(CS_UNIX_IO)
        case CSIOCTL_DEC_FUNC(CSIOCTL_TRANSFER_COUNT):  {
            if (!bSet)  {                       /* if getting */
                *((UWORD *)pvArg) = pIOPB->puwIoStatus[IOS_TRANSFER_COUNT]+
#if defined(VMS)
                ((pDIB->uwFlags&IO_TTY_DEVICE) ?
#endif
                    pIOPB->puwIoStatus[IOS_TERMINATOR_SIZE]
#if defined(VMS)
                     : 0)
#endif
                     ;
            }
            break ;
        }
#else
        IOCTL_CASE(CSIOCTL_TRANSFER_COUNT, UWORD,   /* I/O transfer count */
            pIOPB->puwIoStatus[IOS_TRANSFER_COUNT], lArgValue) ;
#endif

        case CSIOCTL_DEC_FUNC(CSIOCTL_EVENT_NUMBER):  {
            if (bSet)  {                        /* if setting */
                if ((UWORD)lArgValue > CS_MAX_EVENT_NUMBER)  {
                    return(RETURN_CODE(CS_STATUS_ERROR,
                        CS_REASON_INVALID_EVENT)) ;
                }
                else  {
                    pIOPB->uwEventFlag = (UWORD)lArgValue ;
                    pIOPB->Flags.bFreeEventOnClose = FALSE ;
                }
            }
            else  {                             /* otherwise getting */
                *((UWORD *)pvArg) = pIOPB->uwEventFlag ;
            }
            break ;
        }
        IOCTL_CASE(CSIOCTL_BLOCKING, BOOLEAN,   /* I/O blocking/nonblocking */
            pIOPB->bBlocking, lArgValue) ;
        IOCTL_CASE(CSIOCTL_TERM_BITMAP, TERM_TABLE *,   /* terminator bitmap */
            pIOPB->pTermTable, pvArg)

#if defined(__linux__)
        case CSIOCTL_DEC_FUNC(CSIOCTL_IMMEDIATE):  {
            if (bSet)  {                        /* if setting */
                /*
                 * do not do anything if the IMMEDIATE state matches what
                 * is being set.  this is an optimization for handlers which
                 * might be unconditionally turning off immediate mode.
                 * turning ON immediate mode is a rare occurrence compared to
                 * turning it off - at least we think so!
                 */
                if ((BOOLEAN)lArgValue != pIOPB->bImmediate)  {
                    pIOPB->bImmediate = (BOOLEAN)lArgValue ;
                    if (pIOCTL->Flags.bIsDio)  {    /* DIO device */
                        while (lseek(pIOCTL->Fd,lArgValue&1,SEEK_SET) < 0)  {
                            if (errno == EINTR)  {
                                continue ;
                            }
                            return(SERVSTAT_TO_RETCODE(errno)) ;
                        }
                    }
                }
            }
            else  {                             /* otherwise getting */
                *((BOOLEAN *)pvArg) = pIOPB->bImmediate ;
            }
            break ;
        }
#else
        IOCTL_CASE(CSIOCTL_IMMEDIATE, BOOLEAN,  /* Immediate I/O */
            pIOPB->bImmediate, lArgValue)

#endif  /* defined(__linux__) */

        case CSIOCTL_DEC_FUNC(CSIOCTL_STATUS):  {
            if (!bSet)  {                       /* if getting status */
#if !defined(CS_UNIX_IO)
#if defined(VMS)
/*
 * VMS-MultiNet yields success w/zero bytes transferred on an EOF.
 * check for this and correct it.
 */
                if (pIOCTL->Flags.bIsSocket)  { /* if TCP socket */
                    if (pIOPB->puwIoStatus[IOS_STATUS] != 0 &&
                        pIOPB->puwIoStatus[IOS_TRANSFER_COUNT] == 0)  {
                        *((RETCODE *)pvArg) = RETURN_CODE(CS_STATUS_ERROR,
                            CS_IOERR_EOF) ;
                        break ;
                    }
                }
#endif  /* VMS */
                *((RETCODE *)pvArg) = SERVSTAT_TO_RETCODE(    /* map status */
                    pIOPB->puwIoStatus[IOS_STATUS]) ;         /* to RETCODE */
#else
        /*
         * for Unix, the I/O status is stored as a RETCODE value
         * instead of a SERVSTAT.
         */
         *((RETCODE *)pvArg) = pIOPB->rIoStatus ;  /* store status */
#endif /* !CS_UNIX_IO */
            }
            /*
             * note that CSIOCTL_SET(CSIOCTL_STATUS) is a no-op.
             */
            break ;
        }
    }
    return(CS_RETCODE_SUCCESS) ;                /* return w/status */
}
