#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsFreeEventNumber - Free an event number.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rCsFreeEventNumber(
*           UWORD   uwEventNumber               /* I  - event # to free */
*       ) ;
*
*-  Description:
*       Frees the specified event number.
*
*-  Algorithm:
*       NOS:
*           IF the specified event number is invalid THEN
*               RETURN ''RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INVALID_EVENT)''.
*           ENDIF.
*           IF the specified event number is not in use THEN
*               RETURN ''RETURN_CODE(CS_STATUS_ERROR,CS_REASON_NO_EVENT)''.
*           ENDIF.
*           Mark the specified event number as available.
*           RETURN ''RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)''.
*       VMS:
*           CALL LIB$FREE_EF with the event number.
*           Return success/failure indication based on status from LIB$FREE_EF.
*
*-  Implicit Inputs:
*       pCsCvt->ulEventNumbers  - The longword mask of available event numbers
*-  Implicit Outputs:
*       pCsCvt->ulEventNumbers  - The longword mask of available event numbers
*                                 updated if an event was freed.
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED       - Success
*       CS_STATUS_ERROR:
*           CS_REASON_NO_EVENT          - The event number was not in use.
*           CS_REASON_INVALID_EVENT     - The event number was invalid.
*
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*-  Notes:
*       For both VMS and NOS, event number is synonymous with a local event
*       flag number.
*+  Revision History:
***************************************************************************
#endif

#ifdef VMS
#include <lib$routines.h>
#endif

#include    "cs.h"                              /* CS definitions */
#include    "csintrnl.h"                        /* CS internal definitions */
#include "csextern.p"

extern CS_CVT *pCsCvt ;                         /* -> CS "CVT" */

RETCODE
rCsFreeEventNumber(
    UWORD   uwEventNumber                       /* I  - event # to free */
){
#ifdef VMS
    LONGWORD    lEventNumber ;              /* the event number */
#endif

    if (uwEventNumber > CS_MAX_EVENT_NUMBER)  { /* if invalid event # */
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INVALID_EVENT)) ;
    }
#if CS_MIN_EVENT_NUMBER != 0
    if (uwEventNumber < CS_MIN_EVENT_NUMBER)  { /* if invalid event # */
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INVALID_EVENT)) ;
    }
#endif
    if (__CS_EVENT_ISCLR(pCsCvt->EventNumbers,uwEventNumber))  {  /* if not in use */
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_NO_EVENT)) ;
    }
    __CS_EVENT_CLR(pCsCvt->EventNumbers,uwEventNumber) ;

#ifdef VMS
    lEventNumber = uwEventNumber ;          /* store event number */
    lib$free_ef(&lEventNumber) ;            /* free the event */
#endif
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)) ;
}
