#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsSetTimer - Set a timer.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rCsSetTimer(
*           UWORD       uwEvent,                /* I  - event  */
*           ULONGWORD   ulNumTicks,             /* I  - # of 10ms ticks */
*           ULONGWORD   ulTimerId               /* I  - timer ID */
*       ) ;
*
*-  Description:
*       Sets a timer.  After the specified number of ticks, the specified
*       event will be set.
*
*-  Algorithm:
*       IF ticks is 0 THEN
*           Set the specified event number.
*           RETURN status from set event.
*       ENDIF
*       NOS:
*           CALL ''wNOSSetTimer'' WITH the specified event number, number of
*               ticks, and timer id.
*           RETURN ''SERVSTAT_TO_RETCODE(status from ''wNOSSetTimer'')''.
*       VMS:
*           Convert the specified number of ticks to VMS delta time format.
*           CALL ''SYS$SETIMR'' WITH the specified event number, VMS delta time
*               value, and timer id.
*           RETURN ''SERVSTAT_TO_RETCODE(status from ''SYS$SETIMR'')''.
*
*-  Implicit Inputs:
*-  Implicit Outputs:
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED       - The timer was successfully started.
*       CS_STATUS_ERROR:
*           CS_REASON_INVALID_EVENT     - the specified event number was
*                                         invalid - timer not started.
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       VMS - LIB$EMUL, SYS$SETIMR
*       NOS - wNOSSetTimer
*-  Notes:
*+  Revision History:
***************************************************************************
#endif

#include    "cs.h"                              /* CS definitions */
#include    "csintrnl.h"                        /* CS internal definitions */

#if defined(CS_UNIX_IO)
extern CS_CVT *pCsCvt ;
#endif

#if defined(VMS)
#define MS_TO_VMS   (-100000L)                  /* ms -> VMS Delta time */
#include <lib$routines.h>
#endif /* VMS */

RETCODE
rCsSetTimer(
    UWORD       uwEvent,                        /* I  - event  */
    ULONGWORD   ulNumTicks,                     /* I  - # of 10ms ticks */
    ULONGWORD   ulTimerId                       /* I  - timer ID */
){

#ifdef VMS
    LONGWORD    plDeltaTime[2] ;                /* VMS delta time */
#endif

    if(ulNumTicks==0){
        return(rCsSetEvent(uwEvent));
    }

#if defined(CS_UNIX_IO)
    return(rCsUnixSetTimer(uwEvent,ulNumTicks,ulTimerId)) ;
#endif
    
#ifdef NOS
    return(SERVSTAT_TO_RETCODE(wNOSSetTimer(uwEvent,ulNumTicks,ulTimerId))) ;
#endif

#ifdef VMS

    lib$emul(&ulNumTicks,&MS_TO_VMS,&0,plDeltaTime) ;   /* convert ms->VMS */
    return(SERVSTAT_TO_RETCODE(sys$setimr(
        uwEvent,                                /* efn */
        plDeltaTime,                            /* delta time */
        0,                                      /* astadr */
        ulTimerId,                              /* timer id */
        0                                       /* flags */
        ))) ;
#endif
}

RETCODE
rCsSetHighResTimer(
    UWORD       uwEvent,                        /* I  - event  */
    CS_HIGHRES_TIME_T *pTime,                   /* I -> time information */
    ULONGWORD   ulTimerId,                      /* I  - timer ID */
    int         iFlags
){
#if defined(__QNX4__) || defined(__linux__)
    return(rCsUnixSetHighResTimer(uwEvent,pTime,ulTimerId,iFlags)) ;
#else
    /*
     * convert to ticks and use rCsSetTimer.  not very accurate, but good
     * enough for testing purposes.
     */
    ULONGWORD ulNumTicks ;
    time_t Seconds ;
    time_t Now ;

    Seconds = pTime->Seconds ;              /* get seconds */
    if (iFlags & CS_TIME_ABSOLUTE)  {       /* absolute timer */
        time(&Now) ;
        if (Now > Seconds)  {               /* time has already passed */
            return(rCsSetEvent(uwEvent)) ;  /* timer expired */
        }
        Seconds -= Now ;                    /* delta seconds */
    }
    ulNumTicks = (Seconds*CS_TPS)+(pTime->NanoSeconds/(1000000000UL/CS_TPS)) ;
    return(rCsSetTimer(uwEvent,ulNumTicks,ulTimerId)) ;
#endif
}
