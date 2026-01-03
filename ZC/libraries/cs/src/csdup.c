#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsDupCsFile - Duplicate a CS file handle.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rCsDupCsFile(
*           CS_FILE *pDup,                  /* O  -> duplicate file handle */
*           CS_FILE Source                  /* I  -  CS file handle to copy */
*       );
*
*-  Description:
*       Duplicate a CS file handle in order to have multiple
*       outstanding I/O requests to the same entity.
*
*-  Algorithm:
*       CALL ''CsIoGetIOC'' WITH the source CS file handle in order to get
*           a pointer to the source I/O control structure.
*       IF the call to ''CsIoGetIOC'' returns a NULL THEN
*           RETURN CS_STATUS_ERROR, CS_IOERR_INVALID_ARCS_NUM.
*       ENDIF.
*       CALL ''CsAllocIoControl'' in order to allocate a new I/O control
*           structure.
*       IF the call to ''CsAllocIoControl'' returns a NULL THEN
*           RETURN CS_STATUS_ERROR, CS_REASON_INSUF_MEMORY.
*       ENDIF.
*       Copy the I/O function pointer from the source I/O control structure
*           to the new I/O control structure.
*       Copy the I/O type from the source I/O control structure to the new
*           I/O control structure.
*       Copy the pointer to the file information block from the source I/O
*           control structure to the new I/O control structure.
*       Allocate a new system specific impure data area for the new I/O control
*           structure using the size specified in the source I/O control
*           structure.
*       IF the allocation of the memory failed THEN
*           Free the new I/O control structure.
*           RETURN CS_STATUS_ERROR, CS_REASON_INSUF_MEMORY.
*       ENDIF.
*       Allocate a new process specific impure data area for the new I/O control
*           structure using the size specified in the source I/O control
*           structure.
*       IF the allocation of the memory failed THEN
*           Free the new I/O control structure.
*           Free the new system specific impure data area.
*           RETURN CS_STATUS_ERROR, CS_REASON_INSUF_MEMORY.
*       ENDIF.
*       Copy the contents of the source system specific impure data area
*           to the new system specific data area.
*       Copy the contents of the source process specific impure data area
*           to the new system specific data area.
*       Increment the reference count in the file information block.
*       RETURN CS_STATUS_SUCCESS.
*
*-  Implicit Inputs:
*       pSourceIoControl->IoFunctions               -> low level I/O functions.
*       pSourceIoControl->eIoType                   -  I/O type
*       pSourceIoControl->pFileInfo                 -> file information
*       pSourceIoControl->SystemSpecificImpureSize  -> size of impure data area
*       pSourceIoControl->pvSystemSpecificImpureData-> impure data area
*       pSourceIoControl->ProcessSpecificImpureSize -> size of impure data area
*       pSourceIoControl->pvProcessSpecficImpureData-> impure data area
*       pSourceIoControl->pFileInfo->uwReferenceCount  - reference count
*
*-  Implicit Outputs:
*       pNewIoControl->IoFunctions                  -> low level I/O functions.
*       pNewIoControl->eIoType                      -  I/O type
*       pNewIoControl->pFileInfo                    -> file information
*       pNewIoControl->SystemSpecificImpureSize     -> size of impure data area
*       pNewIoControl->pvSystemSpecificImpureData   -> impure data area
*       pNewIoControl->ProcessSpecificImpureSize    -> size of impure data area
*       pNewIoControl->pvProcessSpecficImpureData   -> impure data area
*       pNewIoControl->pFileInfo->uwReferenceCount  -  reference count
*
*-  Return Values:
*       ERROR:
*           CS_REASON_INSUF_MEMORY                  - insuficiant memory
*           CS_IOERR_INVALID_ARCS_NUM               - invalid file number
*       SUCCESS:
*           CS_STATUS_SUCCESS                       - successful clone operation
*           
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*-  Notes:
*+  Revision History:
***************************************************************************
#endif

#include    "cs.h"                          /* standard CS definitions */
#include    "csintrnl.h"                    /* CS internal definitions */
#include    "csdib.h"                       /* device information block */
#include    <string.h>                      /* string functions */

RETCODE
rCsDupCsFile(
    CS_FILE     *pDup,                      /* O  -> duplicate file handle */
    CS_FILE     Source                      /* I  -  CS file handle to copy */
){
    IO_CONTROL  *pSourceIoControl ;         /* -> source I/O control */
    IO_CONTROL  *pNewIoControl ;            /* -> newly allocated I/O control */

    if ((pSourceIoControl = CsIoGetIOC(Source)) == NULL)  { /* get I/O ctl. */
        return RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_INVALID_ARCS_NUM) ;
    }
    if (pSourceIoControl->pDupIoControl != NULL)  { /* duping a dup */
        pSourceIoControl = pSourceIoControl->pDupIoControl ;    /* -> orig */
    }
    if ((pNewIoControl = CsAllocIoControl()) == NULL)  {  /* if error alloc. */
        return RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INSUF_MEMORY) ;
    }

    pNewIoControl->IoFunctions = pSourceIoControl->IoFunctions ;
    pNewIoControl->eIoType = pSourceIoControl->eIoType ;
    CS_FREE(pNewIoControl->pFileInfo) ;         /* drop file info block */
    pNewIoControl->pFileInfo = pSourceIoControl->pFileInfo ;
    pNewIoControl->Flags = pSourceIoControl->Flags ;    /* copy flags */
    pNewIoControl->SystemSpecificImpureSize =   /* copy size of memory */
        pSourceIoControl->SystemSpecificImpureSize ;
    if (pNewIoControl->SystemSpecificImpureSize != 0)  {
        pNewIoControl->pvSystemSpecificImpureData = /* allocate impure data */
            CS_MALLOC(pSourceIoControl->SystemSpecificImpureSize) ; /* area */
        if (pNewIoControl->pvSystemSpecificImpureData == NULL)  { 
            vCsFreeIoControl(pNewIoControl) ;       /* free I/O control */
            return RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INSUF_MEMORY) ;
        }
        memcpy(pNewIoControl->pvSystemSpecificImpureData,
            pSourceIoControl->pvSystemSpecificImpureData,
            pNewIoControl->SystemSpecificImpureSize) ;
    }
    pNewIoControl->ProcessSpecificImpureSize =      /* copy size of impure */
        pSourceIoControl->ProcessSpecificImpureSize ;   /* data area */
    if (pNewIoControl->ProcessSpecificImpureSize != 0)  {
        pNewIoControl->pvProcessSpecificImpureData = /* allocate impure data */
            CS_MALLOC(pSourceIoControl->ProcessSpecificImpureSize) ; /* area */
        if (pNewIoControl->pvProcessSpecificImpureData == NULL)  {
            vCsFreeIoControl(pNewIoControl) ;       /* free I/O control */
            return RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INSUF_MEMORY) ;
        }
        memcpy(pNewIoControl->pvProcessSpecificImpureData,
            pSourceIoControl->pvProcessSpecificImpureData,
            pNewIoControl->ProcessSpecificImpureSize) ;
    }

    pNewIoControl->pFileInfo->uwReferenceCount++ ;  /* increment count */

    *pDup = CsGetArcsNum(pNewIoControl) ;           /* get the CS file number */

    pSourceIoControl->iDupCount++ ;                 /* count another dup */
    pNewIoControl->pDupIoControl = pSourceIoControl ;   /* link to orig. */

#if defined(CS_UNIX_IO)
    {
        RETCODE rc ;

        if (!CS_SUCCESS(rc=rCsUnixDuplicateFile(pNewIoControl)))  {
            vCsFreeIoControl(pNewIoControl) ;
        }
        return(rc) ;
    }
#else
    return (CS_RETCODE_SUCCESS) ;                   /* return w/status */
#endif

}
