#ifdef FILE_PROLOG
**************************************************************************
*- File: csiomisc.c
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved
*
*-      Description:
*       This file contains support functions internal to Commons Services
*       IO.
*
*-      Contents:
*       INTFUNC CsIoGetIoc       - Get ARCS file IO_CONTROL
*       INTFUNC CsFileTableAlloc - Allocate ARCS file table
*      
**************************************************************************
#endif

#include <string.h>

#include "cs.h"
#include "csintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

extern CS_CVT *pCsCvt;

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: CsIoGetIoc - Return IO_CONTROL for ARCS file.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*
*-  Description:
*
*-  Algorithm:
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
*       CS_IO_INVALID_ARCS_NUM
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

IO_CONTROL *
CsIoGetIOC (
    CS_FILE filenum                     /* ARCS file number             */
){

    /*********************************************************************
     * if the file number is out of range or if a io control block is not
     * attached to the ARCS file number, return NULL
     *********************************************************************
     */
    if ( filenum >= pCsCvt->wFileCount ||
        pCsCvt->pArcsFiles[filenum].pIoControl== NULL) {
        rCsMsgPut(CS_IOERR_INVALID_ARCS_NUM, "%d", filenum) ;
        return NULL ;
    }
    else {
        return pCsCvt->pArcsFiles[filenum].pIoControl ;
    }
}

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: CsFileTableAlloc
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*
*       RETCODE rCsFileTableAlloc (
*           INT16 wCount                  /* I number of entries to alloc */
*       );
*
*-  Description:
*
*-  Algorithm:
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       CS_STATUS_SUCCESS  CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR    CS_IOERR_ARCSFILE_ALLOC
*              
*-  Messages Generated:
*       CS_IOERR_ARCSFILE_ALLOC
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

RETCODE
rCsFileTableAlloc ( 
    INT16 wCount                         /* I number of entries to alloc */
){

    struct _arcsfile *pTempFiles ;

    /*********************************************************************
     * Allocate the ARCS file table
     *********************************************************************
     */
    pTempFiles = CS_CALLOC( sizeof(struct _arcsfile) * wCount) ;

    if (pTempFiles == NULL) {
        rCsMsgPut(CS_IOERR_ARCSFILE_ALLOC, NULL) ;
        return RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_ARCSFILE_ALLOC) ;
    }

    /*********************************************************************
     * If a previous table exists, copy the previous table to the new
     * table, then free the old table
     *********************************************************************
     */
    if (pCsCvt->pArcsFiles != NULL) {
        memcpy(pTempFiles, pCsCvt->pArcsFiles,
                pCsCvt->wFileCount * sizeof(struct _arcsfile)) ;
        CS_FREE(pCsCvt->pArcsFiles);
    }

    /*********************************************************************
     * update the CVT
     *********************************************************************
     */
    pCsCvt->pArcsFiles = pTempFiles ;
    pCsCvt->wFileCount = wCount ;

    return CS_RETCODE_SUCCESS ;
}
