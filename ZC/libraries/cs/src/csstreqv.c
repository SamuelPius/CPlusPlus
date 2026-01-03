#ifdef FILE_PROLOG
**************************************************************************
*-  File: csstreqv.c - equivalence string list manipulation functions
**************************************************************************
*   Copyright (c) 1991 - 2002 TransCore.  All rights reserved.
*
*-  Description:
*       This file contains functions that perform various operations on
*       equivalence string lists.
*
*+  Contents:
*       EXTERNAL vCsFreeOrNot - free allocated memory if non-NULL
*       INTERNAL vCsFreeStringEquiv - free String Equivalence structure safely
*
*       EXTERNAL psCsCreateStrList - create equivalence string list
*       EXTERNAL sCsStrListName - return name of equivalence string list
*       EXTERNAL vCsAppendStrEquiv - append string equivalence structure to list
*       INTERNAL pCsFindStrEquiv - find equivalence string
*       EXTERNAL bCsAddStrEquiv - add string equivalence pair to list
*       EXTERNAL vCsReplaceStrEquiv - replace string equivalence pair in list
*       EXTERNAL sCsStrEquiv - Return Equivalence String
*       EXTERNAL bCsDeleteStrEquiv - Delete Equivalence String pair   
*
*       EXTERNAL vCsResetStrEquivIteration - reset string list iterator
*       EXTERNAL bCsIterateStrEquiv - return next string pair in list
*
*       EXTERNAL vCsDestroyStrList - free memory used by string list
*       EXTERNAL ulCsStrListCount - return number of strings in string list
*       EXTERNAL pCsCloneStrList - create copy of string list
*       EXTERNAL bCsCompareStrList - compare string lists
*
*+  Revision History:
*       16-Mar-2000     M. Monaco,
*                       S. Freyder      - implement string equivalence functions
*       18-Sep-2002     M. Monaco       - implement:
*                                           vCsDestroyStrList()
*                                           ulCsStrListCount()
*                                           pCsCloneStrList()
*                                           bCsCompareStrList()
*       18-Sep-2003     M. Monaco       - implement safe string functions
*
***********************************************************************
#endif

#include "cs.h"
#include "csstreqv.h"
#include "cscstr.h"


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: vCsFreeOrNot - free allocated memory if non-NULL
***********************************************************************
*-  Description:
*
*       Frees memory pointed to by pvMem if pvMem is not NULL.
*
***********************************************************************
#endif

void
vCsFreeOrNot(
    void    *pvMem
){
    if (pvMem != NULL)  {
        free(pvMem) ;
    }
}


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: vCsReallocateString - reallocate string
***********************************************************************
*-  Description:
*
*       Frees memory currently allocated to the specified string then
*       allocates memory for the new contents, copies the new contents
*       to the newly allocated memory and returns a pointer to it.
*
***********************************************************************
#endif

void
vCsReallocateString(
    char            **psStr,
    const char      *sNewStr
){
    if ( *psStr != NULL ) {
        vCsFreeOrNot( *psStr ) ;
    }
    if ( sNewStr == NULL ) {
        *psStr = NULL ;
    }
    else {
        *psStr = sCsCloneStringOrDie( sNewStr ) ;
    }
}


#ifdef INTERNAL_PROLOG
***********************************************************************
*-  Name: vCsFreeStringEquiv - free String Equivalence structure safely
***********************************************************************
*-  Description:
*
*       Frees string equivalence structure passed to it and all of
*       its subordinate data structures.
*
*+  Revision History:
*       16-Mar-2000     S. Freyder      - original code
*
***********************************************************************
#endif

#define CS_STRLIST_VALUE_PTR(x)  ((x)->sValue-((x)->ucValOffset))

static void
vCsFreeStrEquiv(
    CS_STR_EQUIV *pStr
){
    if (pStr != NULL)  {
        vCsFreeOrNot(pStr->sName) ;
        vCsFreeOrNot(CS_STRLIST_VALUE_PTR(pStr)) ;
        vCsFreeOrNot(pStr) ;
    }
}


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: psCsCreateStrList - create equivalence string list
***********************************************************************
*-  Description:
*
*       Allocates and initializes a string equivalence list structure.
*
*-  Returns:
*       Pointer to initialized equivalence string list structure.
*
*+  Revision History:
*       16-Mar-2000     M. Monaco       - original code
*       20-Oct-2000     S. Freyder      - remove unnecessary zeroing
*
***********************************************************************
#endif

CS_STR_LIST *
pCsCreateStrList(
    const CHAR *sListName
){
    CS_STR_LIST *p = pvCsAllocateOrDie( sizeof *p ) ;
    p->sListName = sCsCloneStringOrDie( sListName ) ;   /* save list name */
    return( p ) ; 
}


CS_STR_LIST *
pCsCreateStrListCountedValues(
    const CHAR *sListName
){
    CS_STR_LIST *p = pCsCreateStrList(sListName) ;

    if (p != NULL)  {           /* superfluous check w/current code, but.. */
        p->ucValOffset = 1 ;
    }
    return(p) ;
}


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: sCsStrListName - return name of equivalence string list
***********************************************************************
*-  Description:
*
*       Returns name of string list.
*
*-  Returns:
*       Pointer to string list name.
*
*+  Revision History:
*       16-Mar-2000     M. Monaco       - original code
*   
***********************************************************************
#endif

char *
sCsStrListName(
    CS_STR_LIST *pList
) {
    return( pList->sListName ) ;
}


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: vCsReplaceStrValue - replace equivalence string value
***********************************************************************
*-  Description:
*
*       Updates the value portion of the specified equivalence string
*       with the new value.
*
*+  Revision History:
*       16-Mar-2000     M. Monaco       - original code
*   
***********************************************************************
#endif
static void
vCsReplaceStrValue(
    CS_STR_EQUIV *p,
    const char *pcBuffer
){
    char *pcNew ;
    char *pcOld ;
    size_t stLen ;

    if (p->ucValOffset)  {
        pcNew = CS_COUNTSTR_ALLOC_HANDLE((char *)pcBuffer) ;
        stLen = CS_COUNTSTR_ALLOC_SIZE(pcBuffer) ;
        p->ucLen = CS_COUNTSTR_LEN(pcBuffer) ;
    }
    else  {
        pcNew = (char *)pcBuffer ;
        stLen = strlen(pcBuffer)+1 ;
    }

    if (p->sValue == NULL)  {
        p->sValue = pvCsAllocateOrDie(stLen) ;
        memcpy(p->sValue,pcNew,stLen) ;
    }
    else  {
        if (p->ucValOffset)  {
            pcOld = CS_COUNTSTR_ALLOC_HANDLE(p->sValue) ;
        }
        else  {
            pcOld = p->sValue ;
        }
        p->sValue = pvCsReAllocateOrDie( stLen, pcOld ) ;
        memcpy( p->sValue, pcNew, stLen ) ;
    }

    if (p->ucValOffset)  {
        p->sValue = CS_COUNTSTR_USER_HANDLE(p->sValue) ;
    }
}

static char *
sCsStrValue(
    CS_STR_EQUIV *p
){
    CS_DYNSTR_INFO Info ;

    if (p->vDynEval != NULL)  {     /* this is a dynamic string */
        Info.sName = p->sName ;
        Info.sValue = p->sValue ;
        Info.pvParam = p->pvDynParam ;
        (*(p->vDynEval))(&Info) ;
    }
    return(p->sValue) ;
}

#ifdef INTERNAL_PROLOG
***********************************************************************
*-  Name: vCsAppendStrEquiv - append string equivalence structure to list
***********************************************************************
*-  Description:
*
*       Appends new string equivalence pair to string equivalence list.
*
*+  Revision History:
*       16-Mar-2000     M. Monaco       - original code
*       20-Oct-2000     S. Freyder      - FIFO list support
*   
***********************************************************************
#endif

void
vCsAppendStrEquiv(
    CS_STR_LIST *pList,
    const CHAR *sName,
    const CHAR *sValue
) {
    CS_STR_EQUIV *p ;

    p = pvCsAllocateOrDie( sizeof *p ) ;

    p->sName = sCsCloneStringOrDie( sName ) ;
    p->ucValOffset = pList->ucValOffset ;
    vCsReplaceStrValue(p,sValue) ;
    if (pList->pFirst == NULL)  {   /* the list is empty */
        pList->pFirst = p ;
    }
    else  {
        pList->pLast->pNext = p ;   /* last entry -> new last entry */
    }
    pList->pLast = p ;
}


#ifdef INTERNAL_PROLOG
***********************************************************************
*-  Name: pCsFindStrEquiv - create equivalence string list
***********************************************************************
*-  Description:
*
*       Searches string equivalence list for a matching keyword.
*
*       If found, a pointer to the matching string equivalence structure
*       is returned.
*
*-  Returns:
*       Pointer to matching string equivalence structure, if found.
*       NULL otherwise
*
*+  Revision History:
*       16-Mar-2000     M. Monaco       - original code
*   
***********************************************************************
#endif

static CS_STR_EQUIV *
pCsFindStrEquiv(
    CS_STR_LIST *pList,
    const CHAR *sName
) {
    CS_STR_EQUIV *p ;

    for ( p = pList->pFirst ; p != NULL ; p = p->pNext ) {
        if ( strcmp( p->sName, sName ) == 0 ) {
            return( p ) ;
        }
    }
    return( NULL ) ;    /* not found */
}


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: bCsAddStrEquiv - add string equivalence pair to list
***********************************************************************
*-  Description:
*
*       Adds specified string equivalence pair to equivalence list.
*
*       Returns TRUE if the equivalence pair was unique and added
*       successfully. 
*
*-  Returns:
*       TRUE if equivalence pair successfully added to list
*       FALSE otherwise
*
*+  Revision History:
*       16-Mar-2000     M. Monaco       - original code
*   
***********************************************************************
#endif

BOOLEAN
bCsAddStrEquiv(
    CS_STR_LIST *pList,
    const CHAR *sName,
    const CHAR *sValue
) {
    CS_STR_EQUIV *p ;

    p = pCsFindStrEquiv( pList, sName ) ;
    if ( p != NULL ) {  /* Key string already in table, fail */
        return( FALSE ) ;
    }
    /*
     * append (unique) equivalence pair
     */
    vCsAppendStrEquiv( pList, sName, sValue ) ;
    return( TRUE ) ;
}


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: vCsReplaceStrEquiv - replace string equivalence pair in list
***********************************************************************
*-  Description:
*
*       Replaces the specified string equivalence pair in the equivalence 
*       list.  If the keyword does not already exist in the list it is 
*       added.  If it exists, the value string is updated for the keyword.
*
*+  Revision History:
*       16-Mar-2000     M. Monaco       - original code
*   
***********************************************************************
#endif

void
vCsReplaceStrEquiv(
    CS_STR_LIST *pList,
    const CHAR *sName,
    const CHAR *sValue
) {

    CS_STR_EQUIV *p ;

    p = pCsFindStrEquiv( pList, sName ) ;
    if ( p != NULL ) {
        /*
         * Key string already in table,
         * replace current value
         */
        vCsReplaceStrValue(p,sValue) ;
    }
    else {
        /*
         * append (unique) equivalence pair
         */
        vCsAppendStrEquiv( pList, sName, sValue ) ;
    }
    return ;
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: sCsStrEquiv - Return Equivalence String
***********************************************************************
*-  Description:
*
*       Returns the equivalence string for the specified keyword. 
*   If no equivalence value exists for the specified keyword then
*   the empty string ("") is returned.
*
*-  Returns:
*       Equivalence string, if found
*       "" otherwise
*
*+  Revision History:
*       16-Mar-2000     M. Monaco       - original code
*       20-Mar-2000     S. Freyder      - return empty string if a
*                                         NULL list is passed
*
***********************************************************************
#endif

CHAR *
sCsStrEquiv(
    CS_STR_LIST *pList,
    const CHAR *sName
) {
    static CHAR *sEmptyString = "" ;
    CS_STR_EQUIV *p ;

    if (pList == NULL)  {
        return( sEmptyString ) ;
    }
    p = pCsFindStrEquiv( pList, sName ) ;
    if ( p != NULL ) {
        return( sCsStrValue(p) ) ;
    }
    else {
        return( sEmptyString ) ;
    } 
}


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: bCsDeleteStrEquiv - Delete Equivalence String pair
***********************************************************************
*-  Description:
*
*       Deletes the specifed keyword and its value from the equivalence
*   string list, if found.  Returns TRUE if the equivalence pair
*   is deleted successfullly.
*
*-  Returns:
*       TRUE if specifid equivalence pair deleted from list
*       FALSE otherwise
*
*+  Revision History:
*       16-Mar-2000     M. Monaco       - original code
*       20-Oct-2000     S. Freyder      - FIFO list support
*   
***********************************************************************
#endif

BOOLEAN
bCsDeleteStrEquiv(
    CS_STR_LIST *pList,
    const CHAR *sName
) {

    CS_STR_EQUIV *p ;
    CS_STR_EQUIV *pPrev = NULL ;

    for ( p = pList->pFirst ; p != NULL ; p = p->pNext ) {
        if ( strcmp( p->sName, sName ) == 0 ) {
            if ( pPrev == NULL ) {
                pList->pFirst = p->pNext ;
            }
            else {
                pPrev->pNext = p->pNext ;
            }
            if (p->pNext == NULL)  {    /* last entry */
                pList->pLast = pPrev ;  /* set new last */
            }
            vCsFreeStrEquiv( p ) ;
            return( TRUE ) ;
        }
        pPrev = p ;
    }
    return( FALSE ) ;    /* not found */
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: vCsResetStrEquivIteration - reset string list iterator
***********************************************************************
*-  Description:
*
*       Resets the iteration function for for the specified string
*   equivalence list to the first element.  Used to initialize
*   loops which iterate over the entire contents of the string list.
*
*+  Revision History:
*       16-Mar-2000     M. Monaco       - original code
*   
***********************************************************************
#endif

void
vCsResetStrEquivIteration(
    CS_STR_LIST *pList
) {
    pList->pIterationContext = pList->pFirst ;
}


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: bCsIterateStrEquiv - return next string pair in list
***********************************************************************
*-  Description:
*
*       Returns keyword and equivalence string for current
*       element in the string list iteration and advances to the
*       next element in the list for the next iteration.
*
*-  Returns:
*       TRUE if the end of the list has not been reached
*       FALSE when there are no further equivalence pairs.
*
*+  Revision History:
*       16-Mar-2000     M. Monaco       - original code
*   
***********************************************************************
#endif

BOOLEAN
bCsIterateStrEquiv(
    CS_STR_LIST *pList,
    const CHAR **psName,
    const CHAR **psValue
) {
    /*
     * if context is already NULL return FALSE and null strings, otherwise
     * return current strings and advance to the next equivalence structure.
     */
    if ( pList->pIterationContext != NULL ) {
        *psName = pList->pIterationContext->sName ;
        *psValue = sCsStrValue(pList->pIterationContext) ;
        pList->pIterationContext = pList->pIterationContext->pNext ;
        return( TRUE ) ;
    }
    else {
        *psName = NULL ;
        *psValue = NULL ;
        return( FALSE ) ;
    }
}

void
vCsAddDynamicStrEquiv(
    CS_STR_LIST *pList,
    const CHAR *sName,
    size_t stValueSize,
    void (*vDynEval)(CS_DYNSTR_INFO *),
    void *pvParam
){
    CS_STR_EQUIV *p ;

    p = pvCsAllocateOrDie( sizeof *p ) ;

    p->sName = sCsCloneStringOrDie( sName ) ;
    p->sValue = pvCsAllocateOrDie(stValueSize) ;
    p->pvDynParam = pvParam ;
    p->vDynEval = vDynEval ;
    p->ucValOffset = pList->ucValOffset ;
    if (pList->pFirst == NULL)  {   /* the list is empty */
        pList->pFirst = p ;
    }
    else  {
        pList->pLast->pNext = p ;   /* last entry -> new last entry */
    }
    pList->pLast = p ;
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: vCsDestroyStrList - free memory used by string list
***********************************************************************
*-  Description:
*
*       Deallocates all of the memory allocated for a string list
*       and its subordinate structures.
*
*+  Revision History:
*       18-Sep-2002     M. Monaco       - original code
*   
***********************************************************************
#endif

void
vCsDestroyStrList(
    CS_STR_LIST     *pStrList
){
    CS_STR_EQUIV    *p ;
    CS_STR_EQUIV    *pNext ;

    if ( pStrList != NULL ) {
        for ( p = pStrList->pFirst ; p != NULL ; ) {
            pNext = p->pNext ;
            vCsFreeStrEquiv( p ) ;
            p = pNext ;
        }
        vCsFreeOrNot( pStrList->sListName ) ;
        vCsFreeOrNot( pStrList ) ;
    }
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: ulCsStrListCount - return number of strings in string list
***********************************************************************
*-  Description:
*
*       Returns the number of strings in the specified string list.
*
*+  Revision History:
*       18-Sep-2002     M. Monaco       - original code
*   
***********************************************************************
#endif

ULONGWORD
ulCsStrListCount(
    CS_STR_LIST     *pStrList
){
    const CHAR      *sKey ;
    const CHAR      *sValue ;
    ULONGWORD       i = 0 ;

    vCsResetStrEquivIteration( pStrList ) ;
    while ( bCsIterateStrEquiv( pStrList, &sKey, &sValue ) ) {
        i++ ;
    }
    return( i ) ;
}


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: pCsCloneStrList - create copy of string list
***********************************************************************
*-  Description:
*
*       Creates a copy of the specified string list.
*
*+  Revision History:
*       18-Sep-2002     M. Monaco       - original code
*   
***********************************************************************
#endif

CS_STR_LIST *
pCsCloneStrList(
    CS_STR_LIST     *pList
){
    const CHAR      *sKey ;
    const CHAR      *sValue ;
    CS_STR_LIST     *pNewList = pCsCreateStrList( sCsStrListName( pList ) ) ;

    if ( pNewList != NULL ) {
        vCsResetStrEquivIteration( pList ) ;
        while ( bCsIterateStrEquiv( pList, &sKey, &sValue ) ) {
            vCsAppendStrEquiv( pNewList, sKey, sValue ) ;
        }
    }
    return( pNewList ) ;
}


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: bCsCompareStrList - compare string lists
***********************************************************************
*-  Description:
*
*       Compares two string lists and returns TRUE if the lists are
*       equivalent.
*
*+  Revision History:
*       18-Sep-2002     M. Monaco       - original code
*   
***********************************************************************
#endif

BOOLEAN
bCsCompareStrList(
    CS_STR_LIST     *pList1,
    CS_STR_LIST     *pList2
){
    BOOLEAN         bEqual = FALSE ;
    const CHAR      *sKey ;
    const CHAR      *sValue ;
    CS_STR_EQUIV    *p ;

    if ( ulCsStrListCount( pList1 ) == ulCsStrListCount( pList2 ) ) {
        bEqual = TRUE ;
        vCsResetStrEquivIteration( pList1 ) ;
        while ( bCsIterateStrEquiv( pList1, &sKey, &sValue ) ) {
            p = pCsFindStrEquiv( pList2, sKey ) ;
            if ( p == NULL ) {
                bEqual = FALSE ;
                break ;
            }
            else {
                if ( strcmp( p->sValue, sValue ) != 0 ) {
                    bEqual = FALSE ;
                    break ;
                }
            } 
        }
    }
    return( bEqual ) ;
}

void
vCsSafeStringAppend(
    CHAR            *sDest,
    CHAR            *sSource,
    ULONGWORD       ulMaxLen
) {
    ULONGWORD       ulCurrentLen = strlen( sDest ) ;
    LONGWORD        lAddedLen = strlen( sSource ) ;
    LONGWORD        lSpaceLeft = ulMaxLen - ( ulCurrentLen + 1 ) ;
    if ( lSpaceLeft < 0 ) {
        lSpaceLeft = 0 ;        /* Just in case */
    }
    if ( lSpaceLeft < lAddedLen ) {
        lAddedLen = lSpaceLeft ;
        /*
         * This would be where to raise the red flag...
         */
    }
    strncpy( &sDest[ulCurrentLen], sSource, lAddedLen ) ;
    sDest[(ulCurrentLen + lAddedLen)] = '\0' ;
}


/************************************************************************
 * Safe String Functions
 ************************************************************************
 */

void
vCsSafeStrClear(
    CS_SAFE_STR     *pSS
) {
    pSS->sStr[0] = '\0' ;
    pSS->ulLen = 0 ;
    pSS->bTruncated = FALSE ;
    return ;
}

CS_SAFE_STR *
pCsSafeStrCreate(
    ULONGWORD       ulMaxLen
) {
    CS_SAFE_STR     *pSS = pvCsAllocateOrDie( sizeof *pSS + ulMaxLen ) ;
    pSS->ulMaxLen = ulMaxLen ;
    vCsSafeStrClear( pSS ) ;
    return( pSS ) ;
}

void
vCsSafeStrAppend(
    CS_SAFE_STR     *pSS,
    CHAR            *s
) {
    CHAR            *dst = pSS->sStr + pSS->ulLen ;
    CHAR            c = 1 ;

    while ( pSS->ulLen <= pSS->ulMaxLen ) {
        c = *s++ ;
        *dst++ = c ;
        if ( c == 0 ) {
            break ;
        }
        pSS->ulLen++ ;
    }
    if ( c != 0 ) { /* copy not completed */
        pSS->sStr[pSS->ulMaxLen] = '\0' ;
        pSS->ulLen-- ;
        pSS->bTruncated = TRUE ;
    }
    return ;
}

void
vCsSafeStrAppendBinary(
    CS_SAFE_STR     *pSS,
    CHAR            *s,
    ULONGWORD       ulLen
) {
    CHAR            *dst = pSS->sStr + pSS->ulLen ;

    while ( ( pSS->ulLen < pSS->ulMaxLen ) && ( ulLen > 0 ) )  {
        *dst++ = *s++ ;
        pSS->ulLen++ ;
        ulLen-- ;
    }
    if ( ulLen != 0 ) { /* copy not completed */
        pSS->sStr[pSS->ulMaxLen] = '\0' ;
        pSS->bTruncated = TRUE ;
    }
    return ;
}

CHAR *
sCsSafeStrGet(
    CS_SAFE_STR     *pSS
) {
    return( pSS->sStr ) ;
}

void
vCsSafeStrGetBinary(
    CS_SAFE_STR     *pSS,
    CHAR            **sStr,
    ULONGWORD       *pulLen
) {
    *sStr = pSS->sStr ;
    *pulLen = pSS->ulLen ;
    return ;
}

BOOLEAN
bCsSafeStrTruncated(
    CS_SAFE_STR     *pSS
) {
    BOOLEAN bWasTruncated = pSS->bTruncated ;
    pSS->bTruncated = FALSE ;
    return( bWasTruncated ) ;
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: vCsSafeStrAppendQuoted - append printable copy of binary string
***********************************************************************
*-  Description:
*
*       This function is sort of like strcpy() except that it also
*   converts non-printable (control) characters to a printable form using
*   the same format recognized by the C compiler.
*
*+  Revision History:
*       21-Nov-2003 M. Monaco       - original code
*
***********************************************************************
#endif

void
vCsSafeStrAppendQuoted( 
    CS_SAFE_STR *pSS,
    const CHAR  *sIn,           /* I -> data source */
    ULONGWORD   ulInSize        /* I -> number of bytes to print */
) {
    CHAR        s[20] ;
    ULONGWORD   i ;

    for ( i = 0 ; i < ulInSize ; i++ ) {
        switch ( *sIn ) {
            case '\n' : {
                vCsSafeStrAppend( pSS, "\\n" ) ;
                break ;
            }
            case '\t' : {
                vCsSafeStrAppend( pSS, "\\t" ) ;
                break ;
            }
            case '\r' : {
                vCsSafeStrAppend( pSS, "\\r" ) ;
                break ;
            }
            case '\f' : {
                vCsSafeStrAppend( pSS, "\\f" ) ;
                break ;
            }
            case '\\' : {
                vCsSafeStrAppend( pSS, "\\\\" ) ;
                break ;
            }
            case '\"' : {
                vCsSafeStrAppend( pSS, "\\\"" ) ;
                break ;
            }
            default : {
                if ( ( *sIn >= ' ' ) && ( *sIn < 127 ) ) {
                    s[0] = *sIn ;
                    s[1] = '\0' ;
                    vCsSafeStrAppend( pSS, s ) ;
                }
                else {
                    sprintf( s, "\\x%02x", *sIn ) ;
                    vCsSafeStrAppend( pSS, s ) ;
                }
                break ;
            }
        }
        sIn++ ;
    }
}


CS_STRUCT_LIST *
pCsCreateStructList(
    const CHAR      *sListName,
    size_t          stStructSize
){
    CS_STRUCT_LIST *p = pvCsAllocateOrDie( sizeof *p ) ;
    p->sListName = sCsCloneStringOrDie( sListName ) ;
    p->stStructSize = stStructSize ;
    return( p ) ; 
}

CHAR *
sCsStructListName(
    CS_STRUCT_LIST  *pList
) {
    return( pList->sListName ) ;
}

void *
pvCsAppendStruct(
    CS_STRUCT_LIST  *pList,
    const CHAR      *sName
)  {
    CS_STRUCT_LIST_MEMBER *p = pvCsAllocateOrDie( sizeof *p ) ;
    p->pvStruct = pvCsAllocateOrDie( pList->stStructSize ) ;
    p->sName = sCsCloneStringOrDie( sName ) ;
    if (pList->pFirst == NULL)  {   /* the list is empty */
        pList->pFirst = p ;
    }
    else  {
        pList->pLast->pNext = p ;   /* last entry -> new last entry */
    }
    pList->pLast = p ;
    return( p->pvStruct ) ;
}

void
vCsAppendStruct(
    CS_STRUCT_LIST  *pList,
    const CHAR      *sName,
    void            *pvData
) {
    void *pvStruct = pvCsAppendStruct( pList, sName ) ;
    memcpy( pvStruct, pvData, pList->stStructSize ) ;
}

static CS_STRUCT_LIST_MEMBER *
pCsFindStruct(
    CS_STRUCT_LIST  *pList,
    const CHAR      *sName
) {
    CS_STRUCT_LIST_MEMBER *p ;

    for ( p = pList->pFirst ; p != NULL ; p = p->pNext ) {
        if ( strcmp( p->sName, sName ) == 0 ) {
            return( p ) ;
        }
    }
    return( NULL ) ;
}

BOOLEAN
bCsAddStruct(
    CS_STRUCT_LIST  *pList,
    const CHAR      *sName,
    void            *pvData
) {
    CS_STRUCT_LIST_MEMBER *p = pCsFindStruct( pList, sName ) ;
    if ( p != NULL )  {
        return( FALSE ) ;
    }
    vCsAppendStruct( pList, sName, pvData ) ;
    return( TRUE ) ;
}

void
vCsReplaceStruct(
    CS_STRUCT_LIST  *pList,
    const CHAR      *sName,
    void            *pvData
) {
    CS_STRUCT_LIST_MEMBER *p = pCsFindStruct( pList, sName ) ;
    if ( p != NULL )  {
        memcpy( p->pvStruct, pvData, pList->stStructSize ) ;
    }
    else  {
        vCsAppendStruct( pList, sName, pvData ) ;
    }
}

void
vCsResetStructListIteration(
    CS_STRUCT_LIST  *pList
) {
    pList->pIterationContext = pList->pFirst ;
}

BOOLEAN
bCsIterateStructList(
    CS_STRUCT_LIST  *pList,
    const CHAR      **psName,
    void            **ppvStruct
) {
    if ( pList->pIterationContext != NULL ) {
        *psName = pList->pIterationContext->sName ;
        *ppvStruct = pList->pIterationContext->pvStruct ;
        pList->pIterationContext = pList->pIterationContext->pNext ;
        return( TRUE ) ;
    }
    else {
        *psName = NULL ;
        *ppvStruct = NULL ;
        return( FALSE ) ;
    }
}

void
vCsDestroyStructList(
    CS_STRUCT_LIST  *pList
) {
    CS_STRUCT_LIST_MEMBER *p ;
    CS_STRUCT_LIST_MEMBER *pNext ;

    if ( pList != NULL )  {
        for ( p = pList->pFirst; p != NULL ; )  {
            pNext =p->pNext ;
            vCsFreeOrNot( p->sName ) ;
            vCsFreeOrNot( p->pvStruct ) ;
            vCsFreeOrNot( p ) ;
            p = pNext ;
        }
        vCsFreeOrNot( pList->sListName ) ;
        vCsFreeOrNot( pList ) ;
    }
}
