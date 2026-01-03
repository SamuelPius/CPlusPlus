#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  CsGetLocalTime - Get local time
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*+
*   time_t
*   CsGetLocalTime(
*       time_t *pTime   /* I  -> to time data storage */
*   )  ;
*-
*       Macro call:
*           CS_TIME(
*           time_t *pTime   /* I  -> to time data storage */
*           ) ;
*
*-  Description:
*   This function supplies the local time to the caller.
*
*-  Algorithm:
*
*   CALL vCsGetTime to get the UTC time.
*
*   if a NOS CPU THEN
*       CALL CS_LOCAL_TIME to convert the UTC time to local time.
*   ELSE
*       Get the calendar time (local) time from the Time Data..
*   ENDIF.
*
*   If the input argument is NOT NULL THEN
*       Set the var pointed at to the new local time.
*   ENDIF.
*
*   Return the local time.
*
*-  Implicit Inputs:
*       UTC time 
*
*-  Implicit Outputs:
*       None 
*
*-  Return Values:
*       time_t format for local time
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*   vCsGetTime
*   CS_LOCAL_TIME
*
*-  Screens Displayed:
*       None
*
*-  Database Tables Accessed:
*       None
*
*-  System Dependencies:
*       None
*
*-  Notes:
*
***************************************************************************
#endif

#include <time.h>
#include "cs.h"

static const COMP_ID CompId = CS ;

time_t
CsGetLocalTime(
    time_t *pTime   /* I  -> to time data storage */
)  {
    CS_DEF_FUNCNAME("CsGetLocalTime") ;
    RETCODE      rResult ;
    time_t   TempTime ;
    CS_TIME_T    TimeData ;

    CS_ENTER( sFuncName ) ;

    rResult = RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED ) ;

    vCsGetTime(&TimeData);

    TempTime = CS_LOCAL_TIME(TimeData) ;

    if ( pTime != NULL )  {
        *pTime = TempTime ;
    }

    CS_EXIT( sFuncName, rResult ) ;

    return TempTime ;

}

