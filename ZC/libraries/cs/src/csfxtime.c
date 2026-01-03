#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  vCsFixTime - Get Time Services Time 
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*       #include    "csintrnl.h"
*+
*       void
*       vCsFixTime(
*           CS_TIME_T   *pTimeData1,    /* I  -> TimeData */
*           CS_TIME_T   *pTimeData2     /* I  -> TimeData */
*       )  ;
*
*-  Description:
*       This function is used to fix a CS_TIME_T time if it has been
*       gathered when the Daylight Savings Time (DLST) was invalid.
*
*       This function accepts two arguments which are pointers to
*       caller held data.  The data pointed to by the first argument
*       (pTimeData1) is unchanged by this function. The data structure
*       pointed to by argument( pTimeData2) will receive the resulting data.
*       If both arguments point to the same data area then the time portion
*       of the structure will be preserved.
*
*       The DLST/Time Zone data will only change if the original time is
*       invalid.
*
*-  Algorithm:
*       IF the DLST data is invalid THEN
*           Save the original CalendarTime ;
*           CALL vCsGetTime and place the data into the data area pointed
*           to by argument pTimeData2.
*           
*           SET the new time data calendar time to the original time.
*       ELSE
*           SET the Second data area to the first ;
*       ENDIF.
*
*-  Implicit Inputs:
*       GpTimeServices - Pointer to the Time Services shared memory.
*
*-  Implicit Outputs:
*       The DLST status, time zone offset and calendar time.
*
*-  Return Values:
*       NONE
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       vCsGetTime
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


void
vCsFixTime(
    CS_TIME_T   *pTimeData1,    /* I  -> TimeData */
    CS_TIME_T   *pTimeData2     /* I  -> TimeData */
)  {
    time_t      SaveCalendarTime ;

    if ( CS_INVALID_DLST( *pTimeData1 ) )  {
        SaveCalendarTime = pTimeData1->CalendarTime ;
        vCsGetTime( pTimeData2 ) ;
        pTimeData2->CalendarTime = SaveCalendarTime ;
    }
    else  {
        *pTimeData2 = *pTimeData1 ;
    }


}
