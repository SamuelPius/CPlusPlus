#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: CsGetDestId - obtain MH dest ID for a dest name.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*
*       DESTID CsGetDestId(
*           CHAR *sName                 /* I dest name */
*       ) ;
*
*-  Description:
*       This function obtains and returns to the caller the Message
*       Handler destination ID for sName.  If sName is unknown, zero
*       is returned to the caller.
*
*-  Algorithm:
*       Build a dummy message handler impure data area and insert the pointer
*           to the shared memory from the CVT.
*       CALL rMhGetDist to obtain DIST List.
*       IF error THEN
*           Return 0.
*       ENDIF.
*
*       Return dest id in DIST List.
*
*-  Implicit Inputs:
*       DIST List for sName
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       DESTID if DIST List found.
*       Otherwise zero.
*              
*-  Messages Generated:
*       None
*              
*+  External Calls Referenced:
*       rMhGetDist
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

#include "cs.h"                         /* CS definitions */
#include "csintrnl.h"                   /* CS internal definitions */
#include "mhintrnl.h"                   /* MH internal definitions */

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

extern CS_CVT *pCsCvt ;                 /* -> CS CVT */

DESTID
CsGetDestId(
    CHAR *sName                         /* I dest name */
) {
    MHIO_IMPURE_DATA  MhImpureData ;    /* impure data structure */
    DIST_LIST *pDistList = NULL ;

    MhImpureData.pMhSharedMem = pCsCvt->pvMhSharedMemory ;
    
    if (!(CS_SUCCESS(rMhGetDist(&MhImpureData, sName, &pDistList)))) {
        return (DESTID)0;       
    }

    return pDistList->DestIdLow ;
}
