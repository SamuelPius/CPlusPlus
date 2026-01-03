#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rMhSameNode - Tell if dest id is on current network node
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "mhintrnl.h"
*
*       BOOLEAN bMhSameNode(
*           MH_SM_MAP *pMhSmMap,         /* I -> MH shared memory base */
*           DESTID    DestId            /* I destination id to search for */
*       ) ;
*
*-  Description:
*       This function says whether a given destintion id is on the 
*       current node.
*
*-  Algorithm:
*       Find the distribution list for given desination id.
*       IF its eType is TASK THEN
*           Return TRUE.
*       ELSE
*           Return FALSE.
*       ENDIF
*
*-  Implicit Inputs:
*       Message handler shared memory.
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       TRUE or FALSE
*              
*-  Messages Generated:
*       MH_INVALID_DESTID
*              
*+  External Calls Referenced:
*       rMhGetDestList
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

BOOLEAN
bMhSameNode(
    DESTID    DestId                   /* I destination list */
) {
    DIST_LIST *pDistList;

    rMhGetDestList(DestId,&pDistList);
    if(pDistList==NULL || pDistList->etType!=DIST_TASK){
        return (FALSE);
    }else{
        return (TRUE);
    }
}
