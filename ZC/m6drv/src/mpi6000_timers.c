#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_timers.c - MPI6000 timer functions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file implements a suite of functions that manages a set
*   of timers using a single underlying operating system timer.
*
*+  Revision History:
*       12-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "mpi6000_timers.h"

MultiTimer *
pCreateMultiTimer(
    UCHAR           ucMaxTimers,
    UWORD           uwBasicInterval
) {
    MultiTimer *pMT = (MultiTimer*) pvCsAllocateOrDie(
        sizeof *pMT + ( ( ucMaxTimers - 1 ) * sizeof( Timer ) ) ) ;
    pMT->ucMaxTimers = ucMaxTimers ;
    pMT->ucNumTimers = 0 ;
    pMT->uwBasicInterval = uwBasicInterval ;
    return( pMT ) ;
}

void
vTickTimers(
    MultiTimer      *pMT
) {
    UCHAR i ;
    Timer *p = &pMT->TimerArray[0] ;
    for ( i = 0 ; i < pMT->ucNumTimers ; i++, p++ ) {
        if ( p->ulTicksRemaining != 0 ) {
            if ( p->ulTicksRemaining <= pMT->uwBasicInterval ) {
                p->ulTicksRemaining = 0 ;                   /* disable timer */
                p->handler( p->pvContext, p->uwTimerId ) ;  /* call handler */
            }
            else {
                p->ulTicksRemaining = (ULONGWORD) ( p->ulTicksRemaining - pMT->uwBasicInterval ) ;
            }
        }
    }
}

Timer *
pAllocateTimer(
    MultiTimer      *pMT,
    UWORD           uwTimerId,
    ULONGWORD       ulInterval,
    TimerHandler    handler,
    void            *pvContext
) {
    if ( pMT->ucNumTimers < pMT->ucMaxTimers ) {
        Timer *p = &pMT->TimerArray[ pMT->ucNumTimers++ ] ;
        p->uwTimerId = uwTimerId ;
        p->ulInterval = ulInterval ;
        p->ulTicksRemaining = 0 ;
        p->handler = handler ;
        p->pvContext = pvContext ;
        return( p ) ;
    }
    return( NULL ) ;
}

void
vCancelTimer(
    Timer           *pTimer
) {
    pTimer->ulTicksRemaining = 0 ;
}

void
vStartTimer(
    Timer           *pTimer
) {
    pTimer->ulTicksRemaining = pTimer->ulInterval ;
}

void
vFireTimer(
    Timer       *pTimer
) {
    pTimer->handler( pTimer->pvContext, pTimer->uwTimerId ) ;
}

void
vAdjustTimer(
    Timer       *pTimer,
    ULONGWORD   ulNewInterval
) {
    pTimer->ulInterval = ulNewInterval ;
}
