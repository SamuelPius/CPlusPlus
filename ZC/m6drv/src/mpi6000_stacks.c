#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_stacks.c - Generic object stack functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file implements a suite of generic object stack manipulation
*   functions.
*
*+  Revision History:
*       12-Aug-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"
#include "mpi6000_stacks.h"

ObjectStack *
pCreateObjectStack(
    UCHAR ucCapacity
) {
    ObjectStack *stack = (ObjectStack*) pvCsAllocateOrDie( 
        sizeof *stack + ((ucCapacity - 1 ) * sizeof( void * ) ) ) ;
    stack->ucCapacity = ucCapacity ;
    stack->ucCount = 0 ;
    return( stack ) ;
}

BOOLEAN bStackEmpty(
    ObjectStack *pStack
) {
    if ( pStack->ucCount == 0 ) {
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

BOOLEAN bStackFull(
    ObjectStack *pStack
) {
    if ( pStack->ucCount == pStack->ucCapacity ) {
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

UCHAR ucObjectStackCount(
    ObjectStack *pStack
) {
    return( pStack->ucCount ) ;
}

void *pvTopOfStack(
    ObjectStack *pStack
) {
    if ( pStack->ucCount > 0 ) {
        return( pStack->pvObjectList[ pStack->ucCount - 1 ] ) ;
    }
    return( NULL ) ;
}

BOOLEAN bPopObject(
    ObjectStack *pStack,
    void        **ppvObject
) {
    *ppvObject = pvPopObject( pStack ) ;
    if ( *ppvObject != NULL ) {
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

void *pvPopObject(
    ObjectStack *pStack
) {
    if ( pStack->ucCount > 0 ) {
        pStack->ucCount = (UCHAR) ( pStack->ucCount - 1 ) ;
        return( pStack->pvObjectList[ pStack->ucCount ] ) ;
    }
    return( NULL ) ;    
}

BOOLEAN bPushObject(
    ObjectStack *pStack,
    void        *pvObject
) {
    if ( pStack->ucCount < pStack->ucCapacity ) {
        pStack->pvObjectList[ pStack->ucCount ] = pvObject ;
        pStack->ucCount = (UCHAR) ( pStack->ucCount + 1 ) ;
        return( TRUE ) ;
    }
    return( FALSE ) ;
}
