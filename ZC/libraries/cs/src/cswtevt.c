#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsWaitEvents - Wait for any of a list of events.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rCsWaitEvents(
*           UWORD   uwEvent1,                   /* I  - first event number */
*           ...                                 /* I  - remainder of events */
*       ) ;
*
*-  Description:
*       Suspends execution of the calling task until any of the specified
*       events has occurred.
*
*-  Algorithm:
*       Zero the event wait mask.
*       FOR each specified event LOOP
*           IF the specified event number is invalid THEN
*               RETURN RETURN_CODE(CS_STATUS_ERROR,
*                   CS_REASON_INVALID_EVENT).
*           ENDIF.
*           OR the bit associated with this event into the event wait mask.
*       ENDFOR.
*       NOS:
*           CALL ''wNOSWaitFlags'' WITH the first event number, and the event
*               wait mask.
*           RETURN ''SERVSTAT_TO_RETCODE(status from ''wNOSWaitFlags'')''.
*       VMS:
*           CALL ''SYS$WFLOR'' WITH the first event number, and the event
*               wait mask.
*           RETURN ''SERVSTAT_TO_RETCODE(status from ''SYS$WFLOR'')''.
*
*-  Implicit Inputs:
*-  Implicit Outputs:
*-  Return Values:
*       CS_STATUS_ERROR:
*           CS_REASON_INVALID_EVENT         - at least one of the specified
*                                             event numbers was invalid.
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED           - the wait is over, one of the
*                                             specified events has occurred.
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       NOS - wNOSWaitFlags
*       VMS - SYS$WFLOR
*-  Notes:
*+  Revision History:
***************************************************************************
#endif

#include    "csapi.h"                              /* CS definitions */
#include    "csintrnl.h"                        /* CS internal definitions */
#include    "csextern.p"
#include    <stdarg.h>                          /* variable arg. definitions */
#include    <string.h>

/*
 * this routine is called by all of the exported wait routines to perform
 * the low-level wait.
 */

RETCODE
rCsDoWaitX(
    UWORD uwEvent1,
    __CS_EVENT_T *EventWaitMask
){
    extern CS_CVT *pCsCvt ;

    if (EventWaitMask != pCsCvt->EventWaitMask &&
        pCsCvt->pCsApi != NULL)  {              /* use CSAPI to do the wait */
        unsigned i ;
        RETCODE rc ;

        /*
         * OR the specified wait mask into the one in the CVT so that DoEvent
         * will wake up when any of them is set.
         */
        for (i=0 ; i<__CS_NEVA ; i++)  {
            pCsCvt->EventWaitMask[i] |= EventWaitMask[i] ;
        }
        rc = rCsDoEvent() ;
        /*
         * clear the caller events out of the CVT mask.
         */
        for (i=0 ; i<__CS_NEVA ; i++)  {
            pCsCvt->EventWaitMask[i] &= ~EventWaitMask[i] ;
        }
        return(rc) ;
    }
#if defined(NOS)
        return(SERVSTAT_TO_RETCODE(
            wNOSWaitFlags(uwEvent1,ulEventMask))) ; /* wait on flags */
#endif

#ifdef VMS
        return(SERVSTAT_TO_RETCODE(
            sys$wflor(uwEvent1,EventWaitMask[0]))) ; /* wait for logical or */
#endif

#if !defined(NOS) || !defined(VMS)
    // unused parameters
    (void)uwEvent1;
#endif

#if defined(CS_UNIX_IO)
    vCsUnixWaitEvents(EventWaitMask) ;
    return(CS_RETCODE_SUCCESS) ;
#endif

}

RETCODE
rCsWaitEvents(
    UWORD   uwEvent1,                           /* I  - first event number */
    ...                                         /* I  - remainder of events */
){
    __CS_EVENT_T EventWaitMask[__CS_NEVA] ;     /* mask of events to wait on */
    UWORD       uwEventNumber ;                 /* current event number */
    va_list     ap ;                            /* variable arg. pointer */

    memset(EventWaitMask,0,sizeof EventWaitMask) ;
    uwEventNumber = uwEvent1 ;                  /* start at the start */
    va_start(ap,uwEvent1) ;                     /* set the argument pointer */
    while (uwEventNumber != CS_NULLEVENT)  {    /* while more event numbers */
        if (uwEventNumber > CS_MAX_EVENT_NUMBER) {  /* if invalid event */
            return(RETURN_CODE(CS_STATUS_ERROR,     /* then say so */
                               CS_REASON_INVALID_EVENT)) ;
        }
        __CS_EVENT_SET(EventWaitMask,uwEventNumber) ;
        uwEventNumber = va_arg(ap,int) ;        /* get next event number */
    }
    va_end(ap) ;                                /* finish off argument list */
    return(rCsDoWaitX(uwEvent1,EventWaitMask)) ;
}

RETCODE
rCsWaitMultipleEvents(
    int     iNumEvents,
    UWORD   *puwEvents                  /* I  -> array of event #'s */
){
    int     i ;
    __CS_EVENT_T EventWaitMask[__CS_NEVA] ; /* mask of events to wait on */
    UWORD   uwEvent1 ;                  /* first valid event we see */
    int     iEvents = 0 ;

    memset(EventWaitMask,0,sizeof EventWaitMask) ;
    for (i=0 ; i<iNumEvents ; i++)  {   /* for each possible event */
        if (puwEvents[i] != CS_NULLEVENT)  {    /* if not a null event */
            if (iEvents == 0)  {
                uwEvent1 = puwEvents[i] ;           /* remember first one */
            }
            __CS_EVENT_SET(EventWaitMask,puwEvents[i]) ;
            iEvents++ ;
        }
    }
    if (iEvents == 0)  {                /* nothing to wait for! */
        return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_NO_EVENT)) ;
    }
    return(rCsDoWaitX(uwEvent1,EventWaitMask)) ;
}
