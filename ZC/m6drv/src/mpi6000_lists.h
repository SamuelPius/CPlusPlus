#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_lists.h - MPI6000 object list definitions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions used by the object list functions.
*
*+  Revision History:
*       12-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_lists
#define _mpi6000_lists


/*
 * Define width of indexes and counters
 */
typedef UCHAR INDEX_T ;
#define MAX_LIST_INDEX      255


typedef struct {
    INDEX_T     iCapacity ;
    INDEX_T     iCount ;
    INDEX_T     iIterator ;
    BOOLEAN     bCreator ;
    void        *pvObjectList[ 1 ] ;
} ObjectList ;

ObjectList *pCreateObjectList(
    INDEX_T     iCapacity
) ;

ObjectList *pCopyObjectList(
    ObjectList  *pOriginalList
) ;

BOOLEAN bListEmpty(
    ObjectList  *pList
) ;

BOOLEAN bListFull(
    ObjectList  *pList
) ;

UCHAR ucListSize(
    ObjectList  *pList
) ;

void *pvListObject(
    ObjectList  *pList,
    INDEX_T     iIndex
) ;

BOOLEAN bObjectInList(
    ObjectList  *pList,
    void        *pvObject
) ;

BOOLEAN bAddObjectToList(
    ObjectList  *pList,
    void        *pvObject
) ;

BOOLEAN bRemoveObjectFromList(
    ObjectList  *pList,
    void        *pvObject
) ;

void vResetListIterator(
    ObjectList  *pList
) ;

BOOLEAN bIterateList(
    ObjectList  *pList,
    void        **pvObject
) ;

void *pvIterateList(
    ObjectList  *pList
) ;

#endif
