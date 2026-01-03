#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_events.h - MPI6000 driver event handling definitions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for symbols exported by the
*   mpi6000_events.c module.
*
*+  Revision History:
*       1-May-2005      M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_events
#define _mpi6000_events

/* 
 * Prototypes
 */
 
CHAR *sOpState( 
    CommandInterface    *pCI,
    OpState             eOpState
) ;

void vSetOpState(
    CommandInterface    *pCI,
    OpState             newOpState
) ;

CHAR *sOpEvent( 
    CommandInterface    *pCI,
    OpEvent             eOpEvent
) ;

void vDeclareOperationalEvent(
    CommandInterface    *pCI,
    OpEvent             eOpEvent
) ;

void vOperationTimeoutHandler( 
    void                *pvContext,
    UWORD               uwTimerId
) ;


#endif
