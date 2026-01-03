#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_eventcounterss.c - General purpose event counting functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*   This file contains functions which implement simple event counters.
*
*+  Revision History:
*       21-Dec-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_eventcounters.h"

typedef struct {
    UWORD       uwEvent ;
    ULONGWORD   ulCount ;
} EventSlot ;

typedef struct {
    CHAR        *sName ;
    UWORD       uwMemoryUsage ;
    BOOLEAN     bChanged ;
    UWORD       uwNumberOfEventSlots ;
    UWORD       uwNumberOfEventTypes ;
    UWORD       uwTotalEvents ;
    EventSlot   pEventCounts[ 1 ] ;
} EventCounter ;

EventCounter *
pCreateEventCounter(
    CHAR        *sName,
    UWORD       uwNumberOfEventSlots
) {
    UWORD       uwMemoryUsage = ( sizeof( EventCounter ) + ( uwNumberOfEventSlots * sizeof( EventSlot ) ) ) ;

    EventCounter *p = (EventCounter*) pvCsAllocateOrDie( uwMemoryUsage ) ;
    p->uwMemoryUsage = uwMemoryUsage ;
    p->bChanged = FALSE ;
    p->sName = sName ;
    p->uwNumberOfEventSlots = uwNumberOfEventSlots ;
    p->uwNumberOfEventTypes = 0 ;
    p->uwTotalEvents = 0 ;
    return( p ) ;
}

PRIVATE UWORD
uwFindEventSlot(
    EventCounter    *pEventCounter,
    UWORD           uwEvent
) {
    UWORD i ;
    for ( i = 1 ; i <= pEventCounter->uwNumberOfEventTypes ; i++ ) {
        if ( pEventCounter->pEventCounts[ i ].uwEvent == uwEvent ) {
            return( i ) ;
        }
    }
    return( 0 ) ;
}

PRIVATE UWORD
uwAllocateEventSlot(
    EventCounter    *pEventCounter,
    UWORD           uwEvent
) {
    uwEvent = uwEvent ;
    if ( pEventCounter->uwNumberOfEventSlots > pEventCounter->uwNumberOfEventTypes ) {
        UWORD i = pEventCounter->uwNumberOfEventTypes ;
        pEventCounter->uwNumberOfEventTypes++ ;
        return( i ) ;
    }
    return( 0 ) ;
}

void
vCountEvent(
    EventCounter    *pEventCounter,
    UWORD           uwEvent
) {
    UWORD p = uwFindEventSlot( pEventCounter, uwEvent ) ;
    if ( p == 0 ) {
        p = uwAllocateEventSlot( pEventCounter, uwEvent ) ;
        /*
         * If allocate failed due to being out of slots, zero is returned.
         * Slot zero counts all "other" events not enumerated specifically.
         */
    }
    pEventCounter->pEventCounts[ p ].ulCount++ ;
    pEventCounter->uwTotalEvents++ ;
    pEventCounter->bChanged = TRUE ;
}

ULONGWORD
ulEventCount(
    EventCounter    *pEventCounter,
    UWORD           uwEvent
) {
    UWORD p = uwFindEventSlot( pEventCounter, uwEvent ) ;
    if ( p != 0 ) {
        return( pEventCounter->pEventCounts[ p ].ulCount ) ;
    }
    return( 0 ) ;
}

BOOLEAN
bEventCountChanged(
    EventCounter    *pEventCounter
) {
    if ( pEventCounter->bChanged ) {
        pEventCounter->bChanged = FALSE ;
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

void
vClearEventCounters(
    EventCounter    *pEventCounter
) {
    UWORD i ;
    for ( i = 0 ; i <= pEventCounter->uwNumberOfEventTypes ; i++ ) {
        pEventCounter->pEventCounts[ i ].ulCount = 0 ;
    }
    pEventCounter->uwTotalEvents = 0 ;
}

void
vClearEvents(
    EventCounter    *pEventCounter
) {
    vClearEventCounters( pEventCounter ) ;
    pEventCounter->uwNumberOfEventTypes = 0 ;
}

void
vDisplayEventCounts(
    EventCounter    *pEventCounter
) {
    UWORD i ;
    for ( i = 1 ; i < pEventCounter->uwNumberOfEventTypes ; i++ ) {
        CS_LPRINTF( "Event #%u %-8lu.\n",
            pEventCounter->pEventCounts[ i ].uwEvent, 
            pEventCounter->pEventCounts[ i ].ulCount ) ;
    }
    CS_LPRINTF( "Other events %lu.\n", pEventCounter->pEventCounts[ 0 ].ulCount ) ;
}
