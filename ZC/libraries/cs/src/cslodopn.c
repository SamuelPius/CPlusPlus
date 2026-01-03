#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name:   rCsLowDeviceOpen - Common services open device.
***************************************************************************
*   Copyright (c) 1991, 1995 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       RETCODE
*       rCsLowDeviceOpen(
*           IO_CONTROL *pIoControl,             /* IO -> I/O control */
*           OPEN_MODE mode                      /* I  -  mode for open */
*       );
*
*-  Description:
*
*-  Algorithm:
*   NOS:
*           Allocate a Device Information Block (DIB).
*           IF allocation of the DIB failed THEN
*               RETURN ''NOS_INSUF_MEM'' using SSERR_TO_RECODE.
*           ENDIF.
*           Copy the pointer to the DIB into the I/O Control block.
*           CALL ''wNOSAssignChannel'' WITH a pointer a UWORD which will
*               contain the channel number upon return and a
*               pointer to the device name from the I/O control block.
*           RETURN status from ''wNOSAssignChannel'' using SERVSTAT_TO_RETCODE.
*       VMS:
*           Allocate a Device Information Block (DIB).
*           IF allocation of the DIB failed THEN
*               RETURN ''CS_STATUS_ERROR'' with reason ''CS_REASON_INSUF_MEMORY''.
*           ENDIF.
*           Copy the pointer to the DIB into the I/O Control block.
*           CALL ''SYS$ASSIGN'' WITH a pointer to a UWORD which will
*               contain the channel number upon return.
*           IF can''t assign a channel THEN
*               RETURN system independent status.
*           ENDIF
*           CALL SYS$GETDVIW to obtain the device characteristics.
*           Update DIB flags based on whether device is a terminal or mailbox.
*           IF the device is a terminal server (LAT) device THEN
*               Issue CONNECT QIOW to establish connection to the actual
*                   (remote) device.
*               IF the QIOW succeeded THEN
*                   IF the status in the IOSB is SS$_ABORT THEN
*                       Write debug to log file indicating the failure and
*                           the LAT rejection code.
*                   ENDIF
*               ELSE
*                   IF the failure was ''Illegal Function Code'' THEN
*                       Convert failure into success code.
*                   ENDIF.
*               ENDIF.
*           ENDIF.
*           RETURN system independent success/failure status.
*
*-  Implicit Inputs:
*       pIoControl->pFileInfo->sFileName -> device name 
*              
*-  Implicit Outputs:
*       pIoControl                       ->  I/O control information
*           ->pvSystemSpecificImpureData ->  system  specific information
*           ->pvSystemSpecificImpureDataSize -  system specific data size
*               ->uwChannel              -  channel assigned to device
*              
*-  Return Values:
*       RETURN_CODE(CS_STATUS_ERROR, NOS_INSUF_MEM) - insufficient memory
*           was available on NOS.
*       RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INSUF_MEMORY) - insufficient
*           memory was available on VMS.
*       RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) - the open of
*           the specified device was successfull.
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
*       22-May-1995 M.Ginsburg, Greenway PTR 566
*           The channel obtained for a LAT device failed to be deassigned
*           if the sys$qio/IO$M_LT_CONNECT call failed.  This inhibited
*           other processes from attaching to the device.  Removed the code
*           that replaced the return status from the qio with the LAT
*           rejection code thereby retaining the SS$_ABORT status from the
*           qio.  Added debug that writes the device name and LAT rejection
*           code to the log file upon sys$qio/IO$M_LT_CONNECT call failure.
*       26-May-1995 M.Ginsburg, Greenway PTR 566
*           In order to reduce the volume of debug written to the log file,
*           changed debug that writes the device name and LAT rejection
*           code to the log file upon sys$qio/IO$M_LT_CONNECT call failure
*           from CS_MSG_BEGIN/CS_MSG_END to
*           CS_COMMENT_BEGIN/CS_COMMENT_END.
*   
**************************************************************************
#endif

#include    "cs.h"
#include    "csintrnl.h"
#include    "csdib.h"                           /* device information block */
#include    <stdlib.h>                          /* standard definitions */
#include    <string.h>

#ifdef VMS
#include    <descrip.h>                         /* descriptor definitions */
#include    <iodef.h>                           /* I/O definitions */
#include    <dvidef.h>                          /* device definitions */
#include    <ssdef.h>                           /* system service definitions */
#include    <starlet.h>

#define DEVICE_NAME_SIZE    64                  /* coz DEC says so */
#define LTA_DEVICE_NAME     "_LTA"              /* physical lat device */
struct  item_list_3  {                          /* item list definition */
    short int  uwlength ;
    short int  uwcode ;
    char      *sBufPointer ;
    int       *pulRetLength ;
} ;
#endif

#define CompId CS

#if defined(CS_UNIX_IO)
extern CS_CVT *pCsCvt ;
#endif

#if defined(WNT)
RETCODE rCsNtDeviceOpen(IO_CONTROL *) ;
#endif  /* defined(WNT) */

RETCODE
rCsLowDeviceOpen(
    IO_CONTROL *pIoControl,                     /* IO io control block */
    OPEN_MODE   mode,
    UWORD       uwFlags                         /* Flags               */
){
    DIB     *pDIB ;                             /* -> device information */

#if defined(NOS) || defined(CS_UNIX_IO)
#if defined(NOS)
    SERVSTAT    Status ;                        /* system service status */
#endif

    pDIB = pIoControl->pvSystemSpecificImpureData = /* allocate a DIB */
        CS_CALLOC(sizeof (DIB)) ;
    if (pDIB == 0)  {                           /* if allocation failed */
        mode++ ;                                /* compiler quiet */
        uwFlags++ ;                             /* compiler quiet */
        return( RETURN_CODE( CS_STATUS_ERROR,   /* return error status */
                CS_REASON_INSUF_MEMORY ) ) ;
    }
    pIoControl->SystemSpecificImpureSize = sizeof (DIB) ;
    pDIB->IOPB.bBlocking = TRUE ;               /* default to blocking I/O */
    
#if defined(NOS)
    
    Status = wNOSAssignChannel(&pDIB->uwChannel,   /* open the device */
        pIoControl->pFileInfo->sFileName) ;
    return(SERVSTAT_TO_RETCODE(Status)) ;       /* return w/status */
    
#endif

#if defined(CS_UNIX_IO)
    pDIB->IOPB.ReadBuf.uwAllocated = CS_UIO_READ_SIZE ; /* set read buf size */
    return(rCsUnixOpenDevice(pIoControl)) ;
        
#endif /* defined(CS_UNIX_IO)&&!defined(WNT) */

#endif /* defined(NOS) || defined(CS_UNIX_IO) */

#ifdef VMS
    SERVSTAT    Status ;                        /* system service status */
    RETCODE     rRetCode ;                      /* return code */
    struct      dsc$descriptor AccessDesc ;     /* access descriptor */
    P_IOPB      pIOPB ;                         /* -> I/O parameter block */
    char        sDevName[DEVICE_NAME_SIZE+1] ;
    ULONGWORD   ulIsTerminal ;                  /* terminal device flag */
    ULONGWORD   ulIsMailbox ;                   /* mailbox device flag */
    struct      item_list_3 termdvilist[] = {
        { DEVICE_NAME_SIZE, DVI$_TT_PHYDEVNAM, 0, 0},
        { sizeof (ULONGWORD), DVI$_TRM, 0, 0},
        { sizeof (ULONGWORD), DVI$_MBX, 0, 0},
        { 0,0,0,0 }
    } ;

    termdvilist[0].sBufPointer = (char *) sDevName; 
    termdvilist[1].sBufPointer = (char *) &ulIsTerminal;    
    termdvilist[2].sBufPointer = (char *) &ulIsMailbox;

    pDIB = pIoControl->pvSystemSpecificImpureData = /* allocate a device */
        CS_CALLOC(sizeof (DIB)) ;               /* information block */
    if (pDIB == 0)  {                           /* if allocation failed */
        mode++ ;                                /* compiler quiet */
        uwFlags++ ;                             /* compiler quiet */
        return( RETURN_CODE( CS_STATUS_ERROR,   /* return error status */
                CS_REASON_INSUF_MEMORY ) ) ;
    }
    pIOPB = &(pDIB->IOPB) ;                     /* get -> IOPB */
    pIoControl->SystemSpecificImpureSize = sizeof (DIB) ;
    pDIB->IOPB.bBlocking = TRUE ;               /* default to blocking I/O */
    AccessDesc.dsc$a_pointer = pIoControl->pFileInfo->sFileName ;   /* set -> */
    AccessDesc.dsc$b_dtype = DSC$K_DTYPE_T ;    /* text */
    AccessDesc.dsc$b_class = DSC$K_CLASS_S ;    /* static */
    AccessDesc.dsc$w_length = strlen(AccessDesc.dsc$a_pointer) ;    /* length */

    Status = sys$assign(&AccessDesc, &pDIB->uwChannel, 0, 0) ;
    if (!(Status&1))  {                         /* if error then */
        return(SERVSTAT_TO_RETCODE(Status)) ;   /* return W/status */
    }

    Status = sys$getdviw(0,pDIB->uwChannel,0,termdvilist,0,0,0,0) ;
    if (!(Status&1))  {
        sys$dassgn(pDIB->uwChannel) ;           /* drop the channel */
        return(SERVSTAT_TO_RETCODE(Status)) ;   /* if can't get device info */
    }

    if (ulIsTerminal)  {                        /* if device is a terminal */
        pDIB->uwFlags |= IO_TTY_DEVICE ;        /* remember so */
    }
    else if (ulIsMailbox)  {                    /* if it's a mailbox */
        pDIB->uwFlags |= IO_MBX_DEVICE ;        /* remember it's a mailbox */
    }

    if (strncmp(LTA_DEVICE_NAME,sDevName,sizeof LTA_DEVICE_NAME-1) == 0)  {
        pDIB ->uwFlags |= IO_LAT_DEVICE ;       /* remember LAT device */
        Status = sys$qiow(0, pDIB->uwChannel, (IO$_TTY_PORT|IO$M_LT_CONNECT),
            pIOPB->puwIoStatus, 0, 0, 0, 0, 0, 0, 0, 0) ;
        if (Status&1)  {                            /* if success */
/* 
 * If the $QIOW status indicates success, then we check the status in the
 * IOSB, if the IOSB returns SS$_ABORT then the status has really been
 * placed in the IOSB+2.  I don't know why DEC did this but they did, sigh.
 * remember - the +2 is a byte offset, so we use [IOS_STATUS+1].
 */
            Status = pIOPB->puwIoStatus[IOS_STATUS] ;   /* get status */
            if (Status == SS$_ABORT)  {         /* if special LAT abort sts. */
                rCsMsgPut(CS_SYSCALL_LAT_ABORT, "%s %d", 
                   sDevName, pIOPB->puwIoStatus[IOS_STATUS+1] );
#if 0
                /*
                 * S. Freyder 30-Jun-1997
                 *
                 * This line of code was missing, and it should be here
                 * according to the above comment.  leave it disabled for
                 * now until this is tested - so as to not screw up anything
                 * that is depending receiving an abort indication as opposed
                 * to whatever the "real" error is.  also, I don't believe
                 * logging ANYTHING to the log file is appropriate in this
                 * routine but I am leaving the MsgPut call alone for the
                 * same reason.
                 */
                Status = pIOPB->puwIoStatus[IOS_STATUS+1] ; /* get status */
#endif
            }
        }
/*
 * if the status from the qio was bad, check to see if it was an illegal I/O
 * function code.  if so, and since the I/O function code in the qio is 
 * a constant (and cannot possibly be illegal) we know it means that this
 * device does not need a connect function and therefore we ignore this 
 * error.
 */
        else  {
            if (Status == SS$_ILLIOFUNC)  { /* else not queued port */
               Status = SS$_NORMAL ;        /* say ok */
            }
        }
    }
    if (!(Status&1))  {                         /* if we failed */
        sys$dassgn(pDIB->uwChannel) ;           /* drop the channel */
    }
    return(SERVSTAT_TO_RETCODE(Status)) ;       /* return W/status */

#endif
}
