#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsGetEventNumber - Get next available event number.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rCsGetEventNumber(
*           UWORD   *puwEventNumber             /* O  -> resulting event # */
*       ) ;
*
*-  Description:
*       Finds the next available event number.
*
*-  Algorithm:
*       NOS:
*           FOR each event number LOOP
*               IF the event number is not in use THEN
*                   Mark the event number as in use.
*                   Clear the event.
*                   RETURN ''RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED))''.
*               ENDIF.
*           ENDFOR.
*           RETURN ''RETURN_CODE(CS_STATUS_ERROR,CS_REASON_NO_EVENT))''.
*       VMS:
*           CALL LIB$GET_EF.
*           IF no event availble THEN
*               RETURN ''RETURN_CODE(CS_STATUS_ERROR,CS_REASON_NO_EVENT))''.
*           ENDIF.
*           Clear the event.
*           Mark event in use in CVT.
*           RETURN ''RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED))''.
*
*-  Implicit Inputs:
*       pCsCvt->ulEventNumbers  - The longword mask of available event numbers
*-  Implicit Outputs:
*       pCsCvt->ulEventNumbers  - The longword mask of available event numbers
*                                 updated if an event was available.
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED       - Success
*       CS_STATUS_ERROR:
*           CS_REASON_NO_EVENT          - No event numbers were available.
*
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*-  Notes:
*+  Revision History:
***************************************************************************
#endif

#ifdef VMS
#include <lib$routines.h>
#endif

#include    "cs.h"                              /* CS definitions */
#include    "csintrnl.h"                        /* CS internal definitions */

extern CS_CVT *pCsCvt ;                         /* -> CS "CVT" */

RETCODE
rCsGetEventNumber(
    UWORD   *puwEventNumber                     /* O  -> resulting event # */
){
#ifndef VMS
    ULONGWORD   ulEventMask ;                   /* event number mask */
    UWORD       uwEventNumber ;                 /* event number */

    ulEventMask = 1 ;                           /* begin with event 0 */
    for (uwEventNumber = CS_MIN_EVENT_NUMBER ; 
        uwEventNumber <= CS_MAX_EVENT_NUMBER ;
        uwEventNumber++)  {                     /* for each event number */
        if (__CS_EVENT_ISCLR(pCsCvt->EventNumbers,uwEventNumber))  {
            *puwEventNumber = uwEventNumber ;   /* store event number */
            __CS_EVENT_SET(pCsCvt->EventNumbers,uwEventNumber) ;
            rCsClearEvent(uwEventNumber) ;      /* clear the event */
            return(CS_RETCODE_SUCCESS) ;        /* success */
        }
        ulEventMask <<= 1 ;                     /* shift the mask over */
    }
    return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_NO_EVENT)) ;
#else
    LONGWORD    lEventNumber ;

    lib$get_ef(&lEventNumber) ;             /* try to get an event */
    if (lEventNumber < 0)  {                /* if we failed */
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_NO_EVENT)) ;
    }
    else  {
        rCsClearEvent(lEventNumber) ;       /* clear the event */
        *puwEventNumber = lEventNumber ;    /* store the event */
        __CS_EVENT_SET(pCsCvt->EventNumbers,lEventNumber) ;
        return(CS_RETCODE_SUCCESS) ;        /* success */
    }
#endif
}
