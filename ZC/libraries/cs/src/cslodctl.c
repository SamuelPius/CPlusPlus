#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsLowDeviceControl - Common service low level device control.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       RETCODE
*       rCsLowDeviceControl (
*           IO_CONTROL  *pIOCTL,                /* IO IO control block */
*           UWORD uwFunctionCode,               /* I  control operation */
*           ULONGWORD   lArgValue,              /* I  -  Argument value */
*           void        *pvArg                  /* IO -> Argument prt */
*       ) ;
*-  Description:
*       Perform control functions for devices.
*
*-  Algorithm:
*       IF CSIOCTL function is part of the independent control functions THEN
*           CALL ''rCsFileIndependentControl'' WITH a pointer to the I/O control,
*               function code, argument value, and the argument pointer.
*           RETURN status from call to ''rCsFileIndependentControl''.
*       ENDIF.
*       For any valid CSIOCTL function DO
*           IF the function requested is to SET an I/O parameter THEN
*               Set I/O the appropriate I/O paramater based on the
*                   CSIOCTL function.
*           ELSE
*               Return the appropriate I/O parameter in the specified buffer.
*           ENDIF.
*       ENDFOR.
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) - the control
*           function for the specified device was successfully performed.
*       RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNSPECIFIED) - the control
*           function for the specified device was unsuccessful.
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
*   
**************************************************************************
#endif

#include    <stdint.h>
#include    "cs.h"
#include    "csintrnl.h"
#include    "csdib.h"                           /* device information block */

#ifdef VMS
#include    <iodef.h>                           /* I/O definitions */
#include    <ssdef.h>                           /* System Service errors */
#endif

MODULE_ID;                                      /* module information */

RETCODE
rCsLowDeviceControl (
    IO_CONTROL  *pIOCTL,                        /* IO IO control block */
    UWORD uwFunctionCode,                       /* I  control operation */
    ULONGWORD   lArgValue,                      /* I  -  Argument value */
    void        *pvArg                          /* IO -> Argument prt */
){
    DIB         *pDIB ;                         /* device information block */
    IOPB        *pIOPB ;                        /* I/O parameter block */
    BOOLEAN     bSet ;                          /* Set function flag */

    if (uwFunctionCode > CSIOCTL_DEPENDENT_FUNCTIONS)  {
        return(rCsFileIndependentControl(
            pIOCTL,                             /* IO control block */
            uwFunctionCode,                     /* control operation */
            lArgValue,                          /* Argument value */
            pvArg                               /* Argument prt */
            )) ;
    }

    pDIB = pIOCTL->pvSystemSpecificImpureData ; /* get -> device information */
    pIOPB = &(pDIB->IOPB) ;                     /* get -> I/O parameter block */
    
    bSet = uwFunctionCode&1 ;                   /* if requested SET function */
    uwFunctionCode = CSIOCTL_DEC_FUNC(uwFunctionCode) ; /* decode function */

    switch(uwFunctionCode) {
        case CSIOCTL_DEC_FUNC(CSIOCTL_SEEK):  {
            if (bSet)  {
                if(fseek(pIOCTL->Fp, lArgValue, (intptr_t)pvArg)) {
                    rCsMsgPut(CS_IOERR_SEEK_FAILURE, "%d",
                        pIOCTL->FileNo);
                    return RETURN_CODE( CS_STATUS_ERROR,
                                        CS_IOERR_SEEK_FAILURE) ;
                }
            }
            pIOCTL->iEof = FALSE ;
            break ;
        }
        IOCTL_CASE(CSIOCTL_AUXBUF, char *,          /* aux. buffer */
            pIOPB->pvBuffer, pvArg) ;
        IOCTL_CASE(CSIOCTL_AUXBUFLEN, UWORD,        /* aux. buffer length */
            pIOPB->uwLength, lArgValue) ;
        case CSIOCTL_DEC_FUNC(CSIOCTL_SOURCE):  {
            if (!bSet)  {
                vCsTCPGetSourceAddress(pIOCTL,pvArg) ;
            }
            break ;
        }
#ifdef NOS
        case CSIOCTL_DEC_FUNC(CSIOCTL_CANCEL):  {   /* cancel I/O request */
            return(SERVSTAT_TO_RETCODE(wNOSCancelIo(   /* cancel the I/O */
                pDIB->uwChannel))) ;                /*  and return w/status */
        }
#endif

#if defined(CS_UNIX_IO)
        case CSIOCTL_DEC_FUNC(CSIOCTL_CANCEL):  {   /* cancel I/O request */
            return(rCsUnixCancelIo(pIOCTL)) ;       /* cancel and yield sts. */
        }
#endif /* CS_UNIX_IO */
    
#ifdef VMS
        case CSIOCTL_DEC_FUNC(CSIOCTL_RAW_DATA_MODE):  {    /* raw I/O */
            if (bSet)  {                            /* if setting */
                if (lArgValue)  {                   /* if turning it on */
                    pDIB->uwFlags |= CSIO_RAW ;     /* set raw mode in DIB */
                }
                else  {
                    pDIB->uwFlags &= (~CSIO_RAW) ;  /* clear raw mode in DIB */
                }
            }
            else  {                                 /* otherwise getting */
                *((BOOLEAN *)pvArg) = ((pDIB->uwFlags & CSIO_RAW) != 0) ;
            }
            break ;
        }
        case CSIOCTL_DEC_FUNC(CSIOCTL_CANCEL):  {   /* cancel I/O request */
            return(SERVSTAT_TO_RETCODE(sys$cancel(  /* cancel the I/O */
                pDIB->uwChannel))) ;                /*  and return w/status */
        }
        case CSIOCTL_DEC_FUNC(CSIOCTL_PURGE):  {    /* purge read buffer */
            char        cBuf ;                      /* temp buffer */
            SERVSTAT    Status ;                    /* I/O status */

            Status = sys$qio(                      /* queue the read */
                0, pDIB->uwChannel,
                IO$_READVBLK|IO$M_TIMED|IO$M_PURGE,
                pIOPB->puwIoStatus, 0, 0, &cBuf, 
                1, 0, 0, 0, 0) ;
            if (Status&1)  {                        /* if I/O was queued */
                Status = pIOPB->puwIoStatus[IOS_STATUS] ;   /* get I/O sts. */
                if (Status == SS$_TIMEOUT)  {       /* a TIMEOUT status is */
                    Status = SS$_NORMAL ;           /*  actually Good */
                }
                else  {
                    Status = sys$cancel(pDIB->uwChannel) ;
                }
            }
            return(SERVSTAT_TO_RETCODE(Status)) ;   /* yield return code */
        }
#endif /* VMS */
    }
    return(CS_RETCODE_SUCCESS) ;                    /* return w/status */
}
