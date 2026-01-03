#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_queues.c - MPI6000 message queueing functions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file implements a suite of generic object queueing functions.
*
*+  Revision History:
*       12-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"
#include "mpi6000_queues.h"

ObjectQueue *
pCreateObjectQueue(
    UCHAR ucCapacity
) {
    ObjectQueue *queue = (ObjectQueue*) pvCsAllocateOrDie( 
        sizeof *queue + ((ucCapacity - 1 ) * sizeof( void * ) ) ) ;
    queue->ucCapacity = ucCapacity ;
    vClearQueue( queue ) ;
    return( queue ) ;
}

void
vClearQueue(
    ObjectQueue             *pQueue
) {
    pQueue->ucCount = 0 ;
    pQueue->ucHead = 0 ;
    pQueue->ucTail = 0 ;
}

PRIVATE UCHAR
ucNextIndex(
    UCHAR   ucIndex,
    UCHAR   ucModulus
) {
    if ( ++ucIndex >= ucModulus ) {
        ucIndex = 0 ;
    }
    return( ucIndex ) ;
}

PRIVATE UCHAR
ucPreviousIndex(
    UCHAR   ucIndex,
    UCHAR   ucModulus
) {
    if ( ucIndex == 0 ) {
        return( (UCHAR) ( ucModulus - 1 ) ) ;
    }
    return( (UCHAR) ( ucIndex - 1 ) ) ;
}

UCHAR
ucObjectQueueCount(
    ObjectQueue             *pQueue
) {
    return( pQueue->ucCount ) ;
}

BOOLEAN
bQueueFull(
    ObjectQueue             *pQueue
) {
    if ( pQueue->ucCount == pQueue->ucCapacity ) {
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

BOOLEAN
bQueueEmpty(
    ObjectQueue             *pQueue
) {
    if ( pQueue->ucCount == 0 ) {
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

void *
pvQueueHead(
    ObjectQueue             *pQueue
) {
    if ( !bQueueEmpty( pQueue ) ) {
        void *pvObject = pQueue->pvObjectList[ pQueue->ucTail ] ;
        return( pvObject ) ;
    }
    return( NULL ) ;
}

void *
pvQueueTail(
    ObjectQueue             *pQueue
) {
    if ( !bQueueEmpty( pQueue ) ) {
        void *pvObject = pQueue->pvObjectList[ ucPreviousIndex( pQueue->ucHead, pQueue->ucCapacity ) ] ;
        return( pvObject ) ;
    }
    return( NULL ) ;
}

BOOLEAN
bDequeueObject(
    ObjectQueue             *pQueue,
    void                    **ppvObject
) {
    if ( !bQueueEmpty( pQueue ) ) {
        *ppvObject = pQueue->pvObjectList[ pQueue->ucTail ] ;
        pQueue->ucTail = ucNextIndex( pQueue->ucTail, pQueue->ucCapacity ) ; 
        pQueue->ucCount-- ;
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

void *
pvDequeueObject(
    ObjectQueue             *pQueue
) {
    void *pvObject = NULL ;
    bDequeueObject( pQueue, &pvObject ) ;
    return( pvObject ) ;
}

BOOLEAN
bEnqueueObject(
    ObjectQueue             *pQueue,
    void                    *pvObject
) {
    if ( !bQueueFull( pQueue ) ) {
        pQueue->pvObjectList[ pQueue->ucHead ] = pvObject ;
        pQueue->ucHead = ucNextIndex( pQueue->ucHead, pQueue->ucCapacity ) ;
        pQueue->ucCount++ ;
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

BOOLEAN
bEnqueueQueue(
    ObjectQueue             *pQueue,
    ObjectQueue             *pQueueToEnqueue
) {
    int i ;
    for ( i = 0 ; i < ucObjectQueueCount( pQueueToEnqueue ) ; i++ ) {
        if ( !bQueueFull( pQueue )  ) {
            bEnqueueObject( pQueue, pvDequeueObject( pQueueToEnqueue ) ) ;
        }
        else {
            return( FALSE ) ;
        }
    }
    return( TRUE ) ;
}

BOOLEAN
bPushObjectOntoQueue(
    ObjectQueue             *pQueue,
    void                    *pvObject
) {
    if ( !bQueueFull( pQueue ) ) {
        pQueue->ucTail = ucPreviousIndex( pQueue->ucTail, pQueue->ucCapacity ) ;
        pQueue->pvObjectList[ pQueue->ucTail ] = pvObject ;
        pQueue->ucCount++ ;
        return( TRUE ) ;
    }
    return( FALSE ) ;    
}

