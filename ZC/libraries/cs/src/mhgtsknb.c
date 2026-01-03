#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rMhGetTaskNb - get task notification block
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "mhintrnl.h"
*
*       RETCODE rMhGetTaskNb(
*           DIST_LIST         *pDistList,   /* I distribution list */
*           INDEX             Index,        /* I TNB index */
*           TASK_NTFCN_BLOCK  **pTaskNb     /* O task notification block */
*       ) ;
*
*-  Description:
*       This function returns the "index''ed" task notification block
*       attached to pDistList.
*
*-  Algorithm:
*       IF Index is invalid THEN
*           return CS_STATUS_ERROR MH_INVALID_INDEX.
*       ENDIF.
*
*       Get address of the TNB indexed by "index"
*       return CS_STATUS_SUCCESS CS_REASON_UNSPECIFIED
*
*-  Implicit Inputs:
*       Message handler shared memory
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR:
*           MH_INVALID_INDEX
*              
*-  Messages Generated:
*       MH_INVALID_INDEX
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
#include "mhintrnl.h"
#include "csintrnl.h"
extern CS_CVT *pCsCvt;

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

RETCODE 
rMhGetTaskNb(
    DIST_LIST         *pDistList,       /* I distribution list */
    INDEX             Index,            /* I index of tnb */
    TASK_NTFCN_BLOCK  **pTaskNb         /* O task notification block */
){


    /*********************************************************************
     * ensure the index is valid
     *********************************************************************
     */
    if (Index == 0 || Index > pDistList->NtfcnQIndexes) {
        *pTaskNb = NULL ;        
        return RETURN_CODE(CS_STATUS_ERROR, MH_INVALID_INDEX) ;
    }


    *((P_SHMEM *)pTaskNb) = (P_SHMEM)DESTID_TO_PSHMEM(pDistList->DestIdLow) +
            *((OFFSET *)((P_SHMEM)pDistList + sizeof(DIST_LIST) +
            ((Index - 1) * sizeof(OFFSET)))) ;

    return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;
}
