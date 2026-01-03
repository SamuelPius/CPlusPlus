#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_queues.h - MPI6000 message queueing definitions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains the definitions of functions exported by the
*   object queueing package.
*
*+  Revision History:
*       12-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_queues
#define _mpi6000_queues


typedef struct {
    UCHAR       ucCapacity ;
    UCHAR       ucCount ;
    UCHAR       ucHead ;
    UCHAR       ucTail ;
    void        *pvObjectList[ 1 ] ;
} ObjectQueue ;


ObjectQueue *pCreateObjectQueue(
    UCHAR       ucCapacity
) ;

void vClearQueue(
    ObjectQueue             *pQueue
) ;

BOOLEAN bQueueEmpty(
    ObjectQueue *pQueue
) ;

BOOLEAN bQueueFull(
    ObjectQueue *pQueue
) ;

UCHAR ucObjectQueueCount(
    ObjectQueue             *pQueue
) ;

void *pvQueueHead(
    ObjectQueue *pQueue
) ;

BOOLEAN bDequeueObject(
    ObjectQueue  *pQueue,
    void         **ppvObject
) ;

void *pvDequeueObject(
    ObjectQueue *pQueue
) ;

BOOLEAN bEnqueueObject(
    ObjectQueue *pQueue,
    void        *pvObject
) ;

BOOLEAN bEnqueueQueue(
    ObjectQueue             *pQueue,
    ObjectQueue             *pQueueToEnqueue
) ;

BOOLEAN bPushObjectOntoQueue(
    ObjectQueue             *pQueue,
    void                    *pvObject
) ;

#endif
