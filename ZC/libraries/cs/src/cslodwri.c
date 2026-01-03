#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name:   rCsLowDeviceWrite - Write to a device
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       RETCODE
*       rCsLowDeviceWrite(
*           void    *pvBuffer,                  /* IO -> buffer */
*           size_t  ItemSize,                   /* I  -  size of item */
*           size_t  NumItemsToWrite,            /* I  -  number of items */
*           size_t  *pNumItemsWritten,          /* O  -  items written */
*           IO_CONTROL *pIOCTL                  /* I  -> I/O control */ 
*       );
*-  Description:
*       Write to a device the specified number of items.
*
*-  Algorithm:
*       IF ItemSize is greater than one byte THEN
*           RETURN CS_REASON_INVALID_ITEM_SIZE.
*       ENDIF.
*       NOS:
*           CALL ''wNOSQueueIo'' WITH the I/O function code of IO_WRITE, the
*               channel to the device, a pointer to the write buffer, number
*               of items to write, and a pointer to an IOPB.
*       ENDNOS.
*       VMS:
*           IF the write request is blocking THEN
*               CALL ''SYS$QIOW'' WITH the I/O function code of IO$_WRITEVBLK
*                   and function modifier of IO$M_NOFORMAT, the channel to 
*                   the device, a pointer to the write buffer, number of 
*                   items to write, and a pointer to the I/O status block 
*                   which is part of the IOPB.
*           ELSE
*               CALL ''SYS$QIO'' WITH the I/O function code of IO$_WRITEVBLK
*                   and function modifier of IO$M_NOFORMAT, the channel to 
*                   the device, a pointer to the write buffer, number of 
*                   items to write, and a pointer to the I/O status block 
*                   which is part of the IOPB.
*           ENDIF.
*       ENDVMS.
*       IF the status returned from the queue I/O call is successful AND
*           the write is blocking THEN
*           Store the number of items written in NumItemsWritten.
*           RETURN ''SSERR_TO_RETCODE(status in the IOPB)''.
*       ENDIF.
*       Set the number of items written to 0.
*       RETURN ''SSERR_TO_RETCODE(status from the queue I/O call)''.
*       
*-  Implicit Inputs:
*       NumItemsToWrite                  -  number of items to write
*       NumItemsWritten                  -  number of items written
*       pIOCTL                           -> I/O control information
*           ->pvSystemSpecificImpureData -> DIB
*       pDIB->IOPB                       -> IOPB
*           ->uwChannel                  -  channel for device 
*       pIOPB->pvBuffer                  -> write buffer
*           ->puwIoStatus                -> I/O status
*
*-  Implicit Outputs:
*       pvBuffer                         ->  user read buffer
*       pIOCTL                           ->  I/O control information
*       NumItemsWritten                  -  number of items written
*
*-  Return Values:
*       RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) - the write to
*           the specified device was successfull.
*       RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INVALID_ITEM_SIZE) - an invalid
*           item size was specified.
*       RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNSPECIFIED) - an unspecified
*           system specific error has occured.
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

#include "cs.h"
#include "csintrnl.h"
#include    "csdib.h"                           /* device information block */

#ifdef VMS
#include <iodef.h>                              /* I/O definitions */

#endif  /* VMS */

MODULE_ID;

RETCODE
rCsLowDeviceWrite(
    void    *pvBuffer,                          /* IO -> buffer */
    size_t  ItemSize,                           /* I  -  size of item */
    size_t  NumItemsToWrite,                    /* I  -  number of items */
    size_t  *pNumItemsWritten,                  /* O  -  items written */
    IO_CONTROL *pIOCTL                          /* I  -> I/O control */
){
    SERVSTAT    Status ;                        /* system service status */

#if defined(VMS) || defined(NOS)
    DIB         *pDIB ;                         /* -> device information */
    P_IOPB      pIOPB ;                         /* -> I/O parameter block */
#endif

#ifdef VMS
    int         (*VmsQueueIo)() ;               /* action routine */
    int         iFunctionCode ;                 /* I/O function code */
    extern      sys$qio() ;                     /* SYS$QIO - non-blocking */
    extern      sys$qiow() ;                    /* SYS$QIOW - blocking */
#endif  /* VMS */

#if defined(VMS) || defined(NOS)
    pDIB = pIOCTL->pvSystemSpecificImpureData ; /* device information block */
    pIOPB = &(pDIB->IOPB) ;                     /* get -> IOPB */
#endif

    if (ItemSize > sizeof(char))  {             /* if item size too big */
        return(RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INVALID_ITEM_SIZE)) ;
    }

#ifdef NOS
    Status = wNOSQueueIo(IO_WRITE,              /* queue the I/O */
        pDIB->uwChannel, pvBuffer, NumItemsToWrite, pIOPB) ;
#endif  /* NOS */

#ifdef VMS
    if (pIOPB->bBlocking)  {                    /* if blocking read */
        VmsQueueIo = sys$qiow ;                 /* set routine to blocking */
    }
    else  {                                     /* otherwise... */
        VmsQueueIo = sys$qio ;                  /*  non-blocking */
    }
    if (pDIB->uwFlags & IO_TTY_DEVICE)  {       /* if this is a terminal */
        iFunctionCode = IO$_WRITEVBLK|IO$M_NOFORMAT ;   /* raw output */
    }
    else  {
        iFunctionCode = IO$_WRITEVBLK ;         /* otherwise just WRITEVBLK */
        /*
         * if immediate I/O to mailbox device, set IO$M_NOW and IO$M_NORSWAIT
         * in the function code.
         */
        if (pIOPB->bImmediate && (pDIB->uwFlags&IO_MBX_DEVICE))  {
            iFunctionCode |= IO$M_NOW|IO$M_NORSWAIT ;   /* no-wait I/O */
        }
    }
    Status = (SERVSTAT) (VmsQueueIo)(pIOPB->uwEventFlag, pDIB->uwChannel,
            iFunctionCode, pIOPB->puwIoStatus, pIOPB->pvASTAdr,
            pIOPB->pvASTPrm, pvBuffer, NumItemsToWrite, 0, 0, 0, 0) ;
#endif  /* VMS */

#if defined(CS_UNIX_IO)
    Status = CsUnixQueueIo(CS_UIO_HANDLER_WRITE,
        pIOCTL,pvBuffer,(UWORD)NumItemsToWrite) ;

#if defined(__linux__)

    {
        void vCsLinuxCheckBroadcast(IO_CONTROL *,void *,size_t) ;

        if (pIOCTL->Flags.bBroadEmu)  {
            vCsLinuxCheckBroadcast(pIOCTL,pvBuffer,NumItemsToWrite) ;
        }

    }

#endif

#endif

    return(rCsReturnIoStatus(pIOCTL,Status,pNumItemsWritten)) ;    
}
