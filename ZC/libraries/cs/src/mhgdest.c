#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rMhGetDestList - get dist list for dest id
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "mhintrnl.h"
*
*       RETCODE rMhGetDestList(
*           MH_SM_MAP *pMhSmMap,         /* I -> MH shared memory base */
*           DESTID    DestId,            /* I destination id to search for */
*           DIST_LIST **pDistList        /* O distribution list */
*       ) ;
*
*-  Description:
*       This function searches the distribution lists in the the message
*       handler shared memory for a distribution list matching the
*       destination ID.
*
*-  Algorithm:
*       WHILE not end of distribution list chain LOOP
*           IF current list matched DistId THEN
*               Return SUCCESS.
*           END.
*       ENDWHILE.
*
*       IF a default route distribution list was found THEN
*           return success.
*       ENDIF.
*
*       CALL rCsMsgPut for MH_INVALID_DESTID
*       Return CS_STATUS_ERROR MH_INVALID_DESTID 
*       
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
#include "csintrnl.h"
extern CS_CVT *pCsCvt;
typedef struct  {
    OFFSET  Offset ;
    DESTID  DestId ;
} DIST_SEARCH_INFO ;

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: iMhDistCompare - Compare two distribution lists for DestId match.
**************************************************************************
*
*-  Description:
*       Given two pointers to dist list offsets, compare for DestId
*       match.
*
*-  Notes
*       This is a comparison routine for bsearch().  normally bsearch()
*       wants the object of search to be of the same type as the objects
*       being searched.  That is not feasible in this implementation
*       because the array we''re searching is an array of offsets from
*       the MH shared memory base address, and the object of search is
*       in an auto variable - and cannot reasonably be translated into an
*       offset from the MH shared memory.  Plus, the object of search is
*       a single value, where the objects being searched are RANGES.  So,
*       a special offset value of ZERO is used to indicate that the object
*       being pointed to is not an OFFSET, but rather a DIST_SEARCH_INFO
*       object - which contains the object of search - and not a range to
*       be searched.
**************************************************************************
#endif

static int
iMhDistCompare(
    const void *p1,
    const void *p2
){
    OFFSET  oDist1 = *((OFFSET *)p1) ;
    OFFSET  oDist2 = *((OFFSET *)p2) ;
    DIST_LIST *pDist ;
    DESTID  DestId ;
    
    if (oDist2 != 0)  {                 /* references an array element */
        pDist = MH_SM_ADDRESS(oDist2,pCsCvt->pvMhSharedMemory) ;
        DestId = ((DIST_SEARCH_INFO *)p1)->DestId ;
    }
    else if (oDist1 != 0)  {            /* references an array element */
        pDist = MH_SM_ADDRESS(oDist1,pCsCvt->pvMhSharedMemory) ;
        DestId = ((DIST_SEARCH_INFO *)p2)->DestId ;
    }
    else  {
        /*
         * if we get here, then neither of the objects has a zero offset, this
         * means something is very wrong.
         */
        CS_LPRINTF("FATAL - Internal logic error in MHGDEST\n") ;
        exit(20) ;
    }
    /*
     * at this point, pDist points to the distribution list we're testing,
     * and DestId is the value to be compared against the low and high
     * range of that distribution list.
     */
    if (DestId < pDist->DestIdLow)  {   /* if below low end of range */
        return(-1) ;
    }
    if (DestId > pDist->DestIdHigh)  {  /* if above high end of range */
        return(1) ;
    }
    return(0) ;
}

RETCODE
rMhGetDestListN(
    DESTID    DestId,                   /* I destination list */
    DIST_LIST **pDistList               /* O distribution list */
) {
    MH_SM_MAP *pMhSmBase;               /* MH shared memory base address */
    DIST_SEARCH_INFO SearchInfo ;
    OFFSET      *pDistIndex ;           /* -> dist list index */
    OFFSET      *pOffset ;

    pMhSmBase = DESTID_TO_PSHMEM(DestId);   /* -> MH shared memory base */

    if (pMhSmBase == NULL)  {           /* no shared memory */
        goto no_shmem ;
    }
    SearchInfo.Offset = 0 ;             /* flag this is object of search */
    SearchInfo.DestId = DestId ;        /* store the object */

    pDistIndex = MH_SM_ADDRESS(pMhSmBase->oDistIndex,pMhSmBase) ;
    pOffset = bsearch(&SearchInfo,pDistIndex,pMhSmBase->uwNumDistLists,
        sizeof *pDistIndex,iMhDistCompare) ;
    if (pOffset != NULL)  {
        *pDistList = MH_SM_ADDRESS(*pOffset,pMhSmBase) ;
    }
    else  {
no_shmem: ;
        *pDistList = NULL ;
        return RETURN_CODE(CS_STATUS_ERROR, MH_INVALID_DESTID) ;
    }
    return(CS_RETCODE_SUCCESS) ;
}

RETCODE
rMhGetDestList(
    DESTID    DestId,                   /* I destination list */
    DIST_LIST **pDistList               /* O distribution list */
) {
    RETCODE rc = rMhGetDestListN(DestId,pDistList) ;

    if (!CS_SUCCESS(rc))  {
        rCsMsgPut(MH_INVALID_DESTID, "%s %d", "ID", DestId) ;
    }
    return(rc) ;
}
