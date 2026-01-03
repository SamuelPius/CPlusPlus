#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name:   rCsLowDeviceRead - Read from a device
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*       RETCODE
*       rCsLowDeviceRead(
*           void    *pvBuffer,                  /* IO -> buffer */
*           size_t  ItemSize,                   /* I  -  size of item to read */
*           size_t  NumItemsToRead,             /* I  -  number of items */
*           size_t  *pNumItemsRead,             /* O  -  number of items read */
*           IO_CONTROL *pIOCTL                  /* I  -> I/O control */
*       );
*-  Description:
*       Read from a device the specified number of items.
*
*-  Algorithm:
*       IF ItemSize is greater than one byte THEN
*           RETURN ''RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INVALID_ITEM_SIZE)''.
*       ENDIF.
*       NOS:
*           IF the length of the write buffer in the IOPB is non-zero THEN
*               Set the I/O function code to IO_WRITE_READ.
*           ELSE
*               Set the I/O function code to IO_READ.
*           ENDIF.
*           CALL ''wNOSQueueIo'' WITH the I/O function code, the channel to
*               the device, a pointer to the read buffer, number of items to
*               read, and a pointer to an IOPB.
*       ENDNOS.
*       VMS:
*           IF the length of the write buffer in the IOPB is non-zero THEN
*               Set the I/O function code to IO$_TTYREADPALL with modifiers
*                   of IO$M_ESCAPE and IO$M_NOECHO.
*           ELSE
*               Set the I/O function code to IO$_TTYREADALL with modifiers
*                   of IO$M_ESCAPE and IO$M_NOECHO.
*           ENDIF.
*           IF I/O read is blocking THEN
*               CALL ''SYS$QIOW'' WITH the I/O function code set above, the
*                   channel to the device, a pointer to the read buffer, number
*                   of items to read, a pointer to an I/O status block,
*                   which is part of the IOPB, a pointer to the VMS terminator
*                   table, a pointer to the prompt buffer and the length of
*                   the prompt buffer.
*           ELSE
*               CALL ''SYS$QIO'' WITH the I/O function code set above, the
*                   channel to the device, a pointer to the read buffer, number
*                   of items to read, a pointer to an I/O status block,
*                   which is part of the IOPB, a pointer to the VMS terminator
*                   table, a pointer to the prompt buffer and the length of
*                   the prompt buffer.
*           ENDIF.
*       ENDVMS.
*       IF the status returned from the queue I/O call is SUCCESS AND
*           the read is blocking THEN
*           IF the pointer to NumItemsRead is NON-NULL THEN
*               Store the number of items read in NumItemsRead.
*           ENDIF.
*           RETURN ''SERVSTAT_TO_RETCODE(status in the IOPB)''.
*       ENDIF.
*       IF the pointer to NumItemsRead is NON-NULL THEN
*           Set the number of items read to 0.
*       ENDIF.
*       RETURN ''SERVSTAT_TO_RETCODE(status from the queue I/O call)''.
*       
*-  Implicit Inputs:
*       NumItemsToRead                   -  number of items to red
*       NumItemsRead                     -  number of items read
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
*       NumItemsRead                     -  number of items read
*
*-  Return Values:
*       RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) - the read from
*           the specified device was successfully queued.
*       RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INVALID_ITEM_SIZE) - an invalid
*           item size was specified.
*       RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNSPECIFIED) - an unspecified
*           system specific error has occured.
*              
*-  Messages Generated:
*       None
*              
*+  External Calls Referenced:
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
#include    "csdib.h"                            /* device information block */

#ifdef VMS
#include <iodef.h>                              /* I/O definitions */
#endif  /* VMS */

RETCODE
rCsReturnIoStatus(
    IO_CONTROL  *pIoControl,
    SERVSTAT    Status,
    size_t      *pNumItemsTransferred
){
/*
 * this function is called after low-level I/O is initiated to
 * obtain and return the required status information.  it uses the standard
 * I/O control interface to obtain the information.
 */
    RETCODE     rc ;
    UWORD       uwTransferCount ;
    P_IOPB      pIOPB = pIoControl->pvSystemSpecificImpureData ;

    rc = SERVSTAT_TO_RETCODE(Status) ;
    if (CS_SUCCESS(rc) && pIOPB->bBlocking)  {
        rCsIoControl(pIoControl->FileNo,CSIOCTL_GET(CSIOCTL_TRANSFER_COUNT),
            0,&uwTransferCount) ;
        if (pNumItemsTransferred != NULL)  {
            *pNumItemsTransferred = (size_t)uwTransferCount ;
        }
        rCsIoControl(pIoControl->FileNo,CSIOCTL_GET(CSIOCTL_STATUS),0,&rc) ;
    }
    else  {
        if (pNumItemsTransferred != NULL)  {    /* if want transfer info */
            *pNumItemsTransferred = 0 ;     /* nothing transferred */
        }
    }
    return(rc) ;
}

RETCODE
rCsLowDeviceRead(
    void    *pvBuffer,                          /* IO -> buffer */
    size_t  ItemSize,                           /* I  -  size of item to read */
    size_t  NumItemsToRead,                     /* I  -  number of items */
    size_t  *pNumItemsRead,                     /* O  -  number of items read */
    IO_CONTROL *pIOCTL                          /* I  -> I/O control */
){
    SERVSTAT    Status ;                        /* system service status */
   
#if defined(VMS) || defined(NOS)
    DIB         *pDIB ;                         /* -> device information */
    P_IOPB      pIOPB ;                         /* -> I/O parameter block */
    int         iFunctionCode ;                 /* function code */
#endif

#ifdef VMS
    int         iEscapeModifier ;               /* IO$M_ESCAPE or 0 */
    int         (*VmsQueueIo)() ;               /* action routine */
    extern      sys$qio() ;                     /* SYS$QIO - non-blocking */
    extern      sys$qiow() ;                    /* SYS$QIOW - blocking */
#endif  /* VMS */

#if defined(VMS) || defined(NOS)
    pDIB = pIOCTL->pvSystemSpecificImpureData ; /* device information */
    pIOPB = &(pDIB->IOPB) ;                     /* get -> IOPB */
#endif

    if (ItemSize > sizeof(char))  {             /* if item size too big */
        return(RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INVALID_ITEM_SIZE)) ;
    }

#ifdef NOS
    if (pIOPB->uwLength != 0)  {                /* if something to write */
        iFunctionCode = IO_WRITE_READ ;         /* read with prompt */
    }
    else  {                                     /* otherwise... */
        iFunctionCode = IO_READ ;               /* read */
    }
    Status = wNOSQueueIo(iFunctionCode,         /* queue the I/O */
        pDIB->uwChannel, pvBuffer, NumItemsToRead, pIOPB) ;
#endif  /* NOS */

#ifdef VMS
    if (pDIB->uwFlags & IO_TTY_DEVICE)  {       /* if this is a terminal */
        iEscapeModifier = IO$M_ESCAPE ;         /* assume escape sequences */
        if ((pDIB->uwFlags & CSIO_RAW) != 0)  { /* if in raw mode */
            iEscapeModifier = 0 ;               /* don't process escseq's */
        }
        if (pIOPB->uwLength != 0)  {            /* if something to write */
            iFunctionCode =                     /* then use read with prompt */
                IO$_TTYREADPALL|iEscapeModifier|IO$M_NOECHO ;
        }
        else  {                                 /* otherwise... */
            iFunctionCode =                     /* read */
                IO$_TTYREADALL|iEscapeModifier|IO$M_NOECHO ;
        }
    }
    else  {                                     /* not a terminal */
        iFunctionCode = IO$_READVBLK ;          /*  so use a standard read */
        /*
         * if immediate I/O to mailbox device, set IO$M_NOW and IO$M_NORSWAIT
         * in the function code.
         */
        if (pIOPB->bImmediate && (pDIB->uwFlags&IO_MBX_DEVICE))  {
            iFunctionCode |= IO$M_NOW|IO$M_NORSWAIT ;   /* no-wait I/O */
        }
    }    
    if (pIOPB->bBlocking)  {                    /* if blocking read */
        VmsQueueIo = sys$qiow ;                 /* set routine to blocking */
    }
    else  {                                     /* otherwise... */
        VmsQueueIo = sys$qio ;                  /* set routine to nonblocking */
    }
    Status = (SERVSTAT) (VmsQueueIo)(pIOPB->uwEventFlag, pDIB->uwChannel,
            iFunctionCode, pIOPB->puwIoStatus,
            pIOPB->pvASTAdr, 
            pIOPB->pvASTPrm, pvBuffer, NumItemsToRead, 0, 
            pIOPB->pTermTable, pIOPB->pvBuffer, pIOPB->uwLength) ;
#endif  /* VMS */

#if defined(CS_UNIX_IO)
    Status = CsUnixQueueIo(CS_UIO_HANDLER_READ,pIOCTL,pvBuffer,
        (UWORD)NumItemsToRead) ;
#endif  /* defined(CS_UNIX_IO) */

    return(rCsReturnIoStatus(pIOCTL,Status,pNumItemsRead)) ;
}
