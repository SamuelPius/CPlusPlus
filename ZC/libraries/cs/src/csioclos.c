#ifdef FILE_PROLOG
**************************************************************************
*-  File: csioclos.c - Common services close processing.
**************************************************************************
*
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved
*
*-  Description:
*       This file contains functions related to closing of CS files.
*       
*+  Contents:
*       INTFUNC  vCsFreeIoControl   - Free an I/O control block.
*       EXTFUNC  rCsIoClose         - Close a file.
*
***********************************************************************
#endif

#include "cs.h"
#include "csintrnl.h"

extern CS_CVT *pCsCvt;

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: vCsFreeIoControl - Free an I/O control block and associated data.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*
*       void
*       vCsFreeIoControl(
*           IO_CONTROL *pIoControl              /* I  -> I/O control block */
*       );
*
*-  Description:
*       Free''s the specified I/O control block.  If any auxilliary data
*       structures have been associated with the specified I/O control block,
*       they are freed as well.
*
*-  Algorithm:
*       IF there is a system specific impure data area allocated THEN
*           Free it.
*       ENDIF.
*       IF there is a process specific impure data area allocated THEN
*           Free it.
*       ENDIF.
*       IF there is an attached file information block THEN
*           Decrement the usage count in the file information block.
*           IF there are no more references to this file info THEN
*               Free the associated storage.
*           ENDIF.
*       ENDIF.
*       IF this IOCB was duplicated from another IOCB THEN
*           Decrement the duplicate count in that IOCB.
*       ENDIF.
*       Free the I/O control block.
*
*-  Implicit Inputs:
*-  Implicit Outputs:
*-  Return Values:
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*-  Notes:
*+  Revision History:
*       10-Oct-1996     S. Freyder          Remove CS_UNIX_IO conditional from
*                                           IOC free function call check.
**************************************************************************
#endif

void
vCsFreeIoControl(
    IO_CONTROL  *pIoControl                     /* I  -> I/O control block */
){
    if (pIoControl->vFreeIoc != NULL)   {
        (*(pIoControl->vFreeIoc))(pIoControl) ;
    }
    if (pIoControl->pvSystemSpecificImpureData != NULL) {
        CS_FREE(pIoControl->pvSystemSpecificImpureData) ;
        pIoControl->pvSystemSpecificImpureData = NULL ;
    }

    if (pIoControl->pvProcessSpecificImpureData != NULL) {
        CS_FREE(pIoControl->pvProcessSpecificImpureData) ;
        pIoControl->pvProcessSpecificImpureData = NULL ;
    }

    if (pIoControl->pFileInfo != 0)  {          /* if have file info */
        pIoControl->pFileInfo->uwReferenceCount-- ;
        if (pIoControl->pFileInfo->uwReferenceCount == 0)  {
            if (pIoControl->pFileInfo->sFileName != NULL)  {
                CS_FREE(pIoControl->pFileInfo->sFileName) ;
            }
            CS_FREE(pIoControl->pFileInfo) ;
            pIoControl->pFileInfo = NULL ;
        }
    }

    if (pIoControl->pDupIoControl != NULL)  {       /* if this is a dup */
        pIoControl->pDupIoControl->iDupCount-- ;    /* decrement count */
    }

    /*******************************************************************
     * Make the arcs file number available
     *******************************************************************
     */
    if (pIoControl->FileNo != 0)  {         /* if a file number was assigned */
        pCsCvt->pArcsFiles[pIoControl->FileNo].pIoControl = NULL ;
    }

    CS_FREE(pIoControl) ;
}

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsIoClose - Close ARCS file
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*
*       RETCODE CsIoClose(
*           CS_FILE FileNum             /* I ARCS opened file number    */
*       );
*
*-  Description:
*       This function closes a file/device/message handler node opened by
*       CsIoFileOpen.  The actual close is performed by a CsLowxxxxClose
*       function, specific to the device type of the open, and is
*       established by CsIoFileOpen "xxxx" is one of the following:
*
*           File   - for disk files
*           Device - for a device
*           MH     - for a message handler node
*
*-  Algorithm:
*       IF FileNum not an opened file THEN
*           RETURN CS_IO_INVALID_ARCS_NUM
*       ENDIF.
*
*       CALL CsIoxxxxClose to close the ARCS file
*       Indicate ARCS file number is closed
*       free IO_CONTROL block
*       RETURN RETCODE from CsIoxxxxClose to caller
*
*-  Implicit Inputs:
*       Common Services CVT
*       IO_CONTROL table linked list
*       CS_FILE open file table
*       
*              
*-  Implicit Outputs:
*       IO_CONTROL table linked list
*       CS_FILE open file table
*              
*-  Return Values:
*       CS_IO_INVALID_ARCS_NUM 
*       Reason code from CsLowxxxClose
*       CS_REASON_UNSPECIFIED
*
*-  Messages Generated:
*       None.
*              
*+  External Calls Referenced:
*       None.
*              
*-  Screens Displayed:
*       None.
*              
*-  Database Tables Accessed:
*       None.
*              
*-  System Dependencies:
*       None.
*              
*-  Notes:
*       None.
*
*+  Revision History:
*   
**************************************************************************
#endif

RETCODE
rCsIoClose(
    CS_FILE filenum                     /* I ARCS opened file number    */
){

    IO_CONTROL *pIoControl;
    RETCODE rRetCode;
 
    /*******************************************************************
     * locate the IO_CONTROL block for the ARCS file number
     *******************************************************************
     */
    if ( (pIoControl = CsIoGetIOC(filenum)) == NULL) {
        return RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_INVALID_ARCS_NUM) ;
    } 
    if (pIoControl->iDupCount != 0)  {          /* if file is duplicated */
        return(RETURN_CODE(CS_STATUS_ERROR,CS_IOERR_CLOSE)) ;
    }
    /*******************************************************************
     * Call the low level close routine established by open processing.
     *******************************************************************
     */
    rRetCode = pIoControl->IoFunctions->rCsLowLevelClose(pIoControl) ;

    vCsFreeIoControl(pIoControl) ;              /* free I/O control block */

    return rRetCode ;
}
