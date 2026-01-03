#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rMhGetDist - get dist list for dest name
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "mhintrnl.h"
*
*       RETCODE rMhGetDist(
*           MHIO_IMPURE_DATA    *pMhImpure, /* I  -> impure data area */
*           CHAR      *sTaskName,           /* I task name to find */
*           DIST_LIST **pDistList           /* O distribution list */
*       ) ;
*
*-  Description:
*       This function searches the distribution list chain in the
*       message handler shared memory for a distribution list whose
*       name matches sTaskName.
*
*-  Algorithm:
*       WHILE not end of distribution list chain LOOP
*           IF current list matched sTaskName THEN
*               Return SUCCESS.
*           END.
*       ENDWHILE.
*
*       CALL rCsMsgPut for MH_INVALID_DESTID
*       Return CS_STATUS_ERROR MH_INVALID_DESTID 
*
*-  Implicit Inputs:
*       Message handler shared memory.
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR:
*           MH_INVALID_DESTID
*              
*-  Messages Generated:
*       MH_INVALID_DESTID
*              
*+  External Calls Referenced:
*       rCsMsgPut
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
#include "mhintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

RETCODE 
rMhGetDistInternal(
    MHIO_IMPURE_DATA    *pMhImpure,     /* I  -> impure data area */
    CHAR      *sTaskName,               /* I task name to find */
    DIST_LIST **pDistList               /* O distribution list */
){
    DIST_LIST *pTempList ;
    MH_SM_MAP       *pMhSmBase = NULL;

    /*********************************************************************  
     * get the shared memory base
     *********************************************************************  
     */
    pMhSmBase = pMhImpure->pMhSharedMem ;   /* get shared memory pointer */

    /*********************************************************************
     * point to the first distribution list
     *********************************************************************
     */
    SHMEM_PTR(pTempList) = (void *) ((P_SHMEM)pMhSmBase + 
                                          pMhSmBase->oFirstDist) ;

    /*********************************************************************
     * loop through the distribution list searching for a list that
     * matches sTaskId
     *********************************************************************
     */
    while(TRUE) {
        if (bCsStrMatch(sTaskName, pTempList->sDestName)) {
            *pDistList = pTempList ;
            return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;
        }       
        
        if (pTempList->LenNext == 0) {
            break ;         
        }

        SHMEM_PTR(pTempList) = 
            (void *)((P_SHMEM)pTempList + pTempList->LenNext) ;
    }

    *pDistList = NULL ;

    return RETURN_CODE(CS_STATUS_ERROR, MH_INVALID_DESTID) ;
}

RETCODE 
rMhGetDist(
    MHIO_IMPURE_DATA    *pMhImpure,     /* I  -> impure data area */
    CHAR      *sTaskName,               /* I task name to find */
    DIST_LIST **pDistList               /* O distribution list */
){
    RETCODE rc ;

    rc = rMhGetDistInternal(pMhImpure,sTaskName,pDistList) ;
    /*********************************************************************
     * a distribution list matching the task name was not found. make a
     * note of it in ARCS.LOG and return an error
     *********************************************************************
     */
    if (rc == RETURN_CODE(CS_STATUS_ERROR, MH_INVALID_DESTID))  {
        rCsMsgPut(MH_INVALID_DESTID, "%s %s", "name", sTaskName) ;
    }
    return(rc) ;
}
