#ifdef FILE_PROLOG
**************************************************************************
*- File:  cslomopn.c - Low level message handler "file" open routines.
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       Functions related to message handler "file" opening.
*
*+  Contents:
*       PRIVATE     rOpenStdMh      - Open standard message handler
*       INTERNAL    rCsLowMHOpen    - Low level MH open
*
*+  Revision History:
**************************************************************************
#endif

#include "cs.h"                                 /* CS definitions */
#include "csintrnl.h"                           /* CS internal definitions */
#include "mhintrnl.h"                           /* MH internal definitions */
#include    <string.h>                          /* string definitions */

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

static MH_STATUS MhDefaultStatus = {    /* initial status values */
    0,                                  /* dest id */
    0,                                  /* source id */
    0l,                                 /* sequence */
    0l,                                 /* message data length */
    1,                                  /* priority */
    { 0,0 },                            /* time stamp */
    MHTFM_NONE                          /* Don't route to transaction mgr. */
} ;

extern CS_CVT *pCsCvt ;                 /* -> CS CVT */

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsLowMHOpen - Message handler low level open.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*       #include "mhintrnl.h"
*
*       RETCODE rCsLowMHOpen(
*           IO_CONTROL *pIoControl,     /* IO io control block          */
*           OPEN_MODE OpenMode,         /* I  open mode                 */
*           UWORD uwFlags               /* I  flags                     */
*       ) ;
*
*-  Description:
*       This function performs the low level open for the Message Handler.
*
*-  Algorithm:
*       If MH shared memory does not exist THEN
*           RETURN(RETURN_CODE(CS_STATUS_ERROR,CS_NO_MH_SHMEM)).
*       ENDIF.
*       IF the file name is standard MH IN or OUT THEN
*           Set flag to indicate we are opening standard input/output.
*       ENDIF.
*       Allocate Impure data area.
*       IF allocation failure THEN
*           CALL rCsMsgPut for CS_FAILED_MEMORY_ALLOCATION
*           Return CS_STATUS_FATAL CS_FAILED_MEMORY_ALLOCATION
*       ENDIF.
*
*       Initialize the impure data error.
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       Return value from rCsMapMem
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_FATAL:
*           CS_FAILED_MEMORY_ALLOCATION
*              
*-  Messages Generated:
*       CS_NO_MH_SHMEM
*       CS_FAILED_MEMORY_ALLOCATION
*              
*+  External Calls Referenced:
*       rCsMapMem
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
**************************************************************************
#endif

RETCODE
rCsLowMHOpen(
    IO_CONTROL *pIoControl,             /* IO io control block          */
    OPEN_MODE OpenMode,                 /* I  open mode                 */
    UWORD uwFlags                       /* I  flags                     */
){
    RETCODE             rRetCode ;
    MH_SM_MAP           *pMhShrMem ;
    MHIO_IMPURE_DATA    *pMhImpure ;
    DIST_LIST           *pDistList ;

    pMhShrMem = pCsCvt->pvMhSharedMemory ;  /* get shared memory pointer */
    if (pMhShrMem == 0)  {                  /* if no shared memory */
        return(RETURN_CODE(CS_STATUS_ERROR,CS_NO_MH_SHMEM)) ;
    }
    /*********************************************************************
     * allocate the impure data area.
     *********************************************************************
     */
    pMhImpure =
        (MHIO_IMPURE_DATA *)CS_CALLOC(sizeof (MHIO_IMPURE_DATA)) ;

    if ( pMhImpure == NULL ) {
        rCsMsgPut(CS_FAILED_MEMORY_ALLOCATION, NULL) ;
        return RETURN_CODE(CS_STATUS_FATAL, CS_FAILED_MEMORY_ALLOCATION) ;
    }
    pIoControl->pvProcessSpecificImpureData = (void *)pMhImpure ;
    pIoControl->ProcessSpecificImpureSize = sizeof(MHIO_IMPURE_DATA) ;

    /*********************************************************************
     * initialize the impure data area.
     *********************************************************************
     */
    pMhImpure->DefaultStatus = MhDefaultStatus ;
    pMhImpure->CurrentStatus = MhDefaultStatus ;
    pMhImpure->pMhSharedMem  = pMhShrMem ;
    pMhImpure->FlagBlock = TRUE ;           /* set blocking I/O */

    if (bCsStrMatch(pIoControl->pFileInfo->sFileName,STDMHIN_FILENAME))  {
        return(rMhApplInit(pIoControl->pvProcessSpecificImpureData)) ;
    }
/*
 * we should look at open mode here - only Write should be allowed.
 */
    /*
     * find our own distribution list so that the source ID is properly stored
     * in the impure data area for the newly opened file.
     */
    if (CS_SUCCESS(rRetCode = MH_TASK_DIST(pMhImpure,pDistList))) {
        pMhImpure->pMhTaskDistList = pDistList ;
    }
    else {
        return rRetCode ;       
    }
    pMhImpure->DefaultStatus.SrcId  = pDistList->DestIdLow ;
    pMhImpure->CurrentStatus.SrcId  = pDistList->DestIdLow ;
    /*
     * If not STDMHOUT, look up the distribution list for the destination and
     * store the dest ID in the current/default statuses.
     */
    if (!bCsStrMatch(pIoControl->pFileInfo->sFileName,STDMHOUT_FILENAME))  {
        rRetCode = rMhGetDist(
            pMhImpure,
            pIoControl->pFileInfo->sFileName,
            &pDistList
        ) ;
        if (!CS_SUCCESS(rRetCode)) {
            OpenMode++ ; uwFlags++ ;            /* compiler quiet */
       
           return rRetCode ;        
        }
        pMhImpure->DefaultStatus.DestId = pDistList->DestIdLow ;
        pMhImpure->CurrentStatus.DestId = pDistList->DestIdLow ;
    }
   

    /*********************************************************************
     * we be done, return
     *********************************************************************
     */
    return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;

} 
