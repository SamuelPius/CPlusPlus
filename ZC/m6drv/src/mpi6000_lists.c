#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_lists.c - generic object list functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file implements a suite of generic object list functions.
*
*+  Revision History:
*       12-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"
#include "mpi6000_lists.h"

ObjectList *
pCreateObjectList(
    INDEX_T     iCapacity
) {
    ObjectList *pList ;
    if ( iCapacity >= (INDEX_T) MAX_LIST_INDEX ) {
        return( NULL ) ;
    }
    pList = (ObjectList*) pvCsAllocateOrDie(
        sizeof *pList + ((iCapacity - 1 ) * sizeof( void * ) ) ) ;
    pList->iCapacity = iCapacity ;
    pList->iCount = 0 ;    
    pList->bCreator = TRUE ;
    return( pList ) ;
}

ObjectList *
pCopyObjectList(
    ObjectList  *pOriginalList
) {
    ObjectList  *pList ;
    int         i ;

    pList = pCreateObjectList( pOriginalList->iCapacity ) ;
    for ( i = 0 ; i < pOriginalList->iCount ; i++ ) {
        pList->pvObjectList[ i ] = pOriginalList->pvObjectList[ i ] ;
    }
    pList->iCount = pOriginalList->iCount ;    
    return( pList ) ;
}

BOOLEAN
bListEmpty(
    ObjectList  *pList
) {
    if ( pList->iCount > 0 ) {
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

BOOLEAN
bListFull(
    ObjectList  *pList
) {
    if ( pList->iCount == pList->iCapacity ) {
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

UCHAR 
ucListSize(
    ObjectList  *pList
) {
    return( pList->iCount ) ;
}

void *
pvListObject(
    ObjectList  *pList,
    INDEX_T     iIndex
) {
    if ( iIndex < pList->iCount ) {
        return( pList->pvObjectList[ iIndex ] ) ;
    }
    return( NULL ) ;
}

PRIVATE INDEX_T
iObjectIndex(
    ObjectList  *pList,
    void        *pvObject
) {
    void **p = pList->pvObjectList ;
    INDEX_T i ;

    for ( i = 0 ; i < pList->iCount ; i++, p++ ) {
        if ( *p == pvObject ) {
            return( i ) ;
        }
    }
    return( MAX_LIST_INDEX ) ;
}

BOOLEAN
bObjectInList(
    ObjectList  *pList,
    void        *pvObject
) {
    if ( iObjectIndex( pList, pvObject ) != MAX_LIST_INDEX ) {
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

BOOLEAN
bAddObjectToList(
    ObjectList  *pList,
    void        *pvObject
) {
    if ( pList->iCount < pList->iCapacity ) {
        pList->pvObjectList[ pList->iCount++ ] = pvObject ;
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

PRIVATE void
vCompactList(
    ObjectList  *pList,
    INDEX_T     iIndex
) {
    INDEX_T     i ;
    if ( iIndex < pList->iCount - 1 ) {
        for ( i = iIndex ; i < pList->iCount ; i++ ) {
            pList->pvObjectList[ i ] = pList->pvObjectList[ i + 1 ] ;
        }
    }
}

BOOLEAN 
bRemoveObjectFromList(
    ObjectList  *pList,
    void        *pvObject
) {
    INDEX_T i = iObjectIndex( pList, pvObject ) ;
    if ( i != MAX_LIST_INDEX ) {
        vCompactList( pList, i ) ;
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

void vResetListIterator(
    ObjectList  *pList
) {
    pList->iIterator = MAX_LIST_INDEX ;
}

BOOLEAN 
bIterateList(
    ObjectList  *pList,
    void        **pvObject
) {
    if ( pList->iIterator == MAX_LIST_INDEX ) {
        pList->iIterator = 0 ;
    }
    else {
        pList->iIterator++ ;
    }
    if ( pList->iIterator < pList->iCount ) {
        *pvObject = pList->pvObjectList[ pList->iIterator ] ;
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

void *
pvIterateList(
    ObjectList  *pList
) {
    void        *pvObj ;
    if ( bIterateList( pList, &pvObj ) ) {
        return( pvObj ) ;
    }
    return( NULL ) ;
}

