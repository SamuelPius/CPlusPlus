#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name:   rCsLowDeviceClose - Common services low level device close.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       RETCODE
*       rCsLowDeviceClose(
*           IO_CONTROL *pIOCTL                      /* I  -> I/O control */
*       );
*-  Description:
*       Close a device.
*
*-  Algorithm:
*       Deassign the channel to the device.
*       RETURN status from deasign using SERVSTAT_TO_RECODE.
*
*-  Implicit Inputs:
*       pIOCTL                           ->  I/O control information
*           ->pvSystemSpecificImpureData ->  system  specific information
*               ->uwChannel              -  channel assigned to device
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       SUCCESS:
*           CS_STATUS_SUCCESS                   - device was closed.
*       ERROR:
*           CS_STATUS_ERROR                     - device was not closed.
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
#include    <stdlib.h>                          /* standard definitions */
#ifdef VMS
#include    <iodef.h>                           /* I/O definitions */
#endif
#if defined(CS_UNIX_IO) &&  !defined(WNT)
#include <unistd.h>
#endif

MODULE_ID;

RETCODE
rCsLowDeviceClose(
    IO_CONTROL *pIOCTL                          /* I  -> I/O control */
){
#ifdef NOS
    DIB     *pDIB ;

    if (pIOCTL->pDupIoControl != NULL)  {       /* if duplicated handle */
        return(CS_RETCODE_SUCCESS) ;            /* don't close the channel */
    }
    pDIB = pIOCTL->pvSystemSpecificImpureData ; /* get DIB pointer */
    return(SERVSTAT_TO_RETCODE(wNOSDeassignChannel(pDIB->uwChannel))) ;
#endif  /* NOS */

#ifdef VMS
    DIB     *pDIB ;
    P_IOPB  pIOPB ;

    if (pIOCTL->pDupIoControl != NULL)  {       /* if duplicated handle */
        return(CS_RETCODE_SUCCESS) ;            /* don't close the channel */
    }
    pDIB = pIOCTL->pvSystemSpecificImpureData ; /* get DIB pointer */
    pIOPB = &(pDIB->IOPB) ;                     /* get -> IOPB */
    if (pDIB->uwFlags & IO_LAT_DEVICE)  {       /* if LAT device */
        sys$qiow(0, pDIB->uwChannel, (IO$_TTY_PORT|IO$M_LT_DISCON),
            pIOPB->puwIoStatus, 0, 0, 0, 0, 0, 0, 0, 0) ;
    }
    return(SERVSTAT_TO_RETCODE(sys$dassgn(pDIB->uwChannel))) ;
#endif  /* VMS */

#if defined(CS_UNIX_IO)
/*
 * note that we don't make a check for a duplicated file - that is handled
 * by rCsUnixCloseFile.
 */
    return(rCsUnixCloseFile(pIOCTL)) ;

#endif
}
