#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_timers.h - MPI6000 timer definitions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*   This file implements a package of event timers which are multiplexed
*   off of a single operating system timer event.
*
*+  Revision History:
*       12-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_timers
#define _mpi6000_timers

#include "csapi.h"


typedef void (*TimerHandler)(
    void            *pvContext,
    UWORD           uwTimerId
) ;

typedef struct {
    UWORD           uwTimerId ;
    ULONGWORD       ulInterval ;
    ULONGWORD       ulTicksRemaining ;
    TimerHandler    handler ;
    void            *pvContext ;
} Timer ;

typedef struct {
    UCHAR           ucMaxTimers ;
    UCHAR           ucNumTimers ;
    UWORD           uwBasicInterval ;
    Timer           TimerArray[ 1 ] ;
} MultiTimer ;


MultiTimer *pCreateMultiTimer(
    UCHAR           ucMaxTimers,
    UWORD           uwBasicInterval
) ;

void vTickTimers(
    MultiTimer      *pMT
) ;

Timer *pAllocateTimer(
    MultiTimer      *pMT,
    UWORD           uwTimerId,
    ULONGWORD       ulInterval,
    TimerHandler    handler,
    void            *pvContext
) ;

void vCancelTimer(
    Timer           *pTimer
) ;

void vStartTimer(
    Timer           *pTimer
) ;

void vFireTimer(
    Timer           *pTimer
) ;

void vAdjustTimer(
    Timer       *pTimer,
    ULONGWORD   ulNewInterval
) ;

#endif
