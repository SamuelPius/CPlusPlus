#ifdef FILE_PROLOG
**************************************************************************
*- File:  csdlst.c - Daylight Savings Time Determination
**************************************************************************
*  Copyright (c) 1992, 1993 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       Daylight Savings Time State Management.
*
*+  Contents:
*       EXTERNAL bCsItIsUSDLST -It is US Daylight Savings Time Based On UTC Time
*       EXTERNAL bCsItIsHomeDLST - It is Home Daylight Savings
*       EXTERNAL CsUTCCalTimeLastUSDLSTChange - Determine Last US DLST Change
*       EXTERNAL iDayLastSundayOctoberGivenYear - Return the day number 
*                of the last Sunday in October for the current year.
*       EXTERNAL iDayFirstSundayAprilGivenYear - Return the day number 
*                of the first Sunday in April for the given year.
*       EXTERNAL bCsItIsHomeDLST2 - Is it Home DLST Based On Home Time
*
*+  Revision History:
*   07-Oct-1994         HawkinsJ        Add bCsItIsHomeDLST2
*   21-Aug-1997         PhanS           LeeDOT PTR 214.
*                                       Fixed bCsItIsHomeDLST to work on QNX
**************************************************************************
#endif


#include "cs.h"
#include "csintrnl.h"


#define WEEKDAY_COUNT_SUNDAY     0
#define OCTOBER_MONTH_DAYS       31
#define OCTOBER_MONTH_NUMBER     9      /* 0->11 count for localtime */
#define APRIL_MONTH_NUMBER       3      /* 0->11 count for localtime */
#define WEEK_DAYS                7
#define CS_US_DLST_CHANGE_HOUR   0      /* US changes at midnight */
#define CS_HOME_DLST_CHANGE_HOUR 2      /* Home changes at 2 AM */

static COMP_ID CompId = CS ;

BOOLEAN
bCsItIsUSDLST(
    time_t      UTCCalendarTime         /* I  UTC Calendar time */
)  ;

BOOLEAN
bCsItIsHomeDLST(
    time_t      UTCCalendarTimeNow,     /* I  Current UTC Calendar time */
    INT16       wTimeZoneOffsetHours    /* I  Time Zone Offset in hours */    
)  ;

time_t
CsUTCCalTimeLastUSDLSTChange(
    time_t      UTCCalendarTime         /* I  UTC Calendar time */
)  ;

int
iDayFirstSundayAprilGivenYear(
    int iYear           /* I  Year number or (-1 = Use Current year) */
                        /*    Year number == (Year-1900)  */
)  ;

int
iDayLastSundayOctoberGivenYear(
    int iYear           /* I  Year number or (-1 = Use Current year) */
                        /*    Year number == (Year-1900)  */
)  ;


#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name:  bCsItIsUSDLST - It is US Daylight Savings Time Based On UTC Time
***************************************************************************
*   Copyright (C) 1993, 1994 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*+
*       BOOLEAN
*       bCsItIsUSDLST(
*           time_t      UTCCalendarTime         /* I  UTC Calendar time */
*       ) ;
*
*-  Description:
*       This function is used to determine the US DLST period based on 
*       UTC time.
*
*-  Algorithm:
*
*       Select the Daylight Savings period based on the UTC 
*           month, day and hour.
*
*       SET return value based on the appropriate period.
*
*       RETURN.
*
*-  Implicit Inputs:
*       CS_US_DLST_CHANGE_HOUR
*
*-  Implicit Outputs:
*       None
*
*-  Return Values:
*       TRUE - It is US Daylight Savings Time
*       FALSE - It is US Standard Time
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       localtime
*       iDayFirstSundayAprilGivenYear
*       iDayLastSundayOctoberGivenYear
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
*+  Revision History
*   13-MAY-1994         HawkinsJ        Initial creation.
*   09-AUG-1994         HawkinsJ        Changed to Boolean function and made
*                                       a CS function.
***************************************************************************
#endif



BOOLEAN
bCsItIsUSDLST(
    time_t      UTCCalendarTime         /* I  UTC Calendar time */
)  {
    CS_DEF_FUNCNAME("bCsItIsUSDLST") ;
    RETCODE                     rResult ;
    struct tm                   UTCLocalTime ;
    int                         iChangeHour ;
    int                         iTheDay ;
    BOOLEAN                     bItIsUSDLST ;

    CS_ENTER( sFuncName ) ;

    rResult = RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED ) ;

    /*\
    |*| Get localtime format of the Home time.
    \*/
    UTCLocalTime = *localtime( &UTCCalendarTime ) ;

    iChangeHour = CS_US_DLST_CHANGE_HOUR ;

    /*\
    |*| Narrow down the moment of change using month, day, hour.
    \*/
    switch( UTCLocalTime.tm_mon )  {

        case 0:                     /* Jan. */
        case 1:                     /* Feb. */
        case 2:                     /* Mar. */
        case 10:                    /* Nov. */
        case 11:                    /* Dec. */
            bItIsUSDLST = FALSE ;
            break ;
        case 4:                     /* May  */
        case 5:                     /* Jun. */
        case 6:                     /* Jul. */
        case 7:                     /* Aug. */
        case 8:                     /* Sep. */
            bItIsUSDLST = TRUE ;
            break ;
        case 3:                     /* Apr. */
            /*\
            |*| Get the day of the first Sunday in April.
            \*/
            iTheDay = 
                iDayFirstSundayAprilGivenYear( UTCLocalTime.tm_year )  ;

            /*\
            |*| Are we before, after, or at the day of change?
            \*/
            if ( UTCLocalTime.tm_mday < iTheDay )  {
                bItIsUSDLST  = FALSE ;
            }
            else if ( UTCLocalTime.tm_mday > iTheDay )  {
                bItIsUSDLST = TRUE ;
            }
            else  {                 /* The change day */
                /*\
                |*| Are we before the hour of change?
                \*/
                if ( UTCLocalTime.tm_hour < iChangeHour )  {
                    bItIsUSDLST = FALSE ;
                }
                else  {
                    /*\
                    |*| After the hour of change.
                    \*/
                    bItIsUSDLST = TRUE ;
                }
            }
            break ;
        case 9:                     /* Oct. */
            iTheDay = 
                iDayLastSundayOctoberGivenYear( UTCLocalTime.tm_year )  ;

            if ( UTCLocalTime.tm_mday < iTheDay )  {
                /*\
                |*| Before the day of change.
                \*/
                bItIsUSDLST = TRUE ;
            }
            else if ( UTCLocalTime.tm_mday > iTheDay )  {
                /*\
                |*| After the day of change.
                \*/
                bItIsUSDLST = FALSE ;
            }
            else  {
                if ( UTCLocalTime.tm_hour < iChangeHour )  {
                    /*\
                    |*| Before the repeat hour.
                    \*/
                    bItIsUSDLST = TRUE ;
                }
                else  {
                    /*\
                    |*| After the change hour.
                    \*/
                    bItIsUSDLST = FALSE ;
                }
            }
            break ;

    }  /* End switch */

    CS_EXIT( sFuncName, rResult ) ;

    return bItIsUSDLST ;
}


#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  bCsItIsHomeDLST - It is Home Daylight Savings
***************************************************************************
*   Copyright (C) 1993, 1994 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*+
*       BOOLEAN
*       bCsItIsHomeDLST(
*           time_t UTCCalendarTimeNow,  /* I  Current UTC Calendar time */
*           INT16   wTimeZoneOffsetHours /* I  Time Zone Offset in hours */    
*       ) ;
*
*-  Description:
*       This function is used to determine the HOME Daylight Savings state.
*
*       ONLY CALL THIS FUNCTION IF DLST IS OBSERVED.
*
*-  Algorithm:
*       Get the Time Zone Offset in seconds.
*
*       Get the Calendar time of the last US DLST change.
*
*       Compute the adjustment for being nearer to Greenwich from April
*           to October.
*
*       Get the difference between the UTC Calendar Time now and the UTC
*
*       Calendar time of the last US DLST change.
*
*       If the time difference is greater then the sum of the Time Zone Offset
*       and the Home Change Hour (2 AM) then it has been a long enough time
*       for the effect of US DLST to reach the local time zone. 
*       
*       IF difference GREATER THEN TimeZoneOffset + ChangeHour THEN
*
*           The local Time Zone now matches the US DLST state.
*
*       ELSE
*
*
*           The local Time Zone is still different from the US DLST state.
*
*       ENDIF
*
*-  Implicit Inputs:
*       Home DLST Change Hour
*
*-  Implicit Outputs:
*       None
*
*-  Return Values:
*       TRUE = It is Home DLST
*       FALSE = It is Home Standard Time
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       None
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
*+  Revision History
*   09-AUG-1994         HawkinsJ        Initial creation.
*   26-OCT-1994         HawkinsJ        Add adjustment for being one hour
*                                       closer to Greenwich during the April
*                                       to October period.
*   21-Aug-1997         PhanS           LeeDOT PTR 214.
*                                       Fixed bCsItIsHomeDLST to work on QNX
*   20-Feb-1998         KuoC/PhanS      LeeDOT PTR 214
*                                       Added check for wTimeZoneOffsetHours
*                                       parameter.  If time zone is different
*                                       from home machine, revert back to old
*                                       logic.  Removed <tab>''s from file.
***************************************************************************
#endif


BOOLEAN
bCsItIsHomeDLST(
    time_t      UTCCalendarTimeNow,     /* I  Current UTC Calendar time */
    INT16       wTimeZoneOffsetHours    /* I  Time Zone Offset in hours */    
)  {
    CS_DEF_FUNCNAME("bCsItIsHomeDLST") ;
    RETCODE     rResult ;
    BOOLEAN     bItIsHomeDLST ;
    LONGWORD    lTimeZoneOffsetSeconds ;
    LONGWORD    lTimeDifference ;
    time_t      lUTCCalLastChange ;
    LONGWORD    lAdjust ;
    struct tm   UTCBrokenDown ;

    CS_ENTER( sFuncName ) ;

    rResult = RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED ) ;

#if defined(SYSCLOCK_TZSET)
    /*\
    |*| LeeDOT PTR 214, Lee2 PTR 44.
    |*| bCsItIsHomeDLST was originally coded with the assumption that
    |*| localtime() and other system time functions did NOT adjust for
    |*| DLST.  QNX localtime() DOES adjust for DLST by making use of the
    |*| TZ environment variable.  If the TZ variable AND shared memory
    |*| (i.e. arcs.cfg) AND wTimeZoneOffsetHours concur, then use the
    |*| system call to figure out whether DLST is in effect.
    |*| See also cstsinit.c.
    \*/
    if ( wTimeZoneOffsetHours == CS_TIME_ZONE_C( CS_DLST_TZ ) )  {
        UTCBrokenDown = *localtime( &UTCCalendarTimeNow ) ;
        bItIsHomeDLST = ( UTCBrokenDown.tm_isdst > 0 ) ? TRUE : FALSE ;

        CS_EXIT( sFuncName, rResult ) ;
        return( bItIsHomeDLST ) ;
    }
#endif

    /*\
    |*| Get the Time Zone Offset in seconds.
    \*/
    lTimeZoneOffsetSeconds = (LONGWORD) 
        ( wTimeZoneOffsetHours * CS_SECONDS_IN_AN_HOUR ) ;

    /*\
    |*| Get the UTC Calendar time of the last US DLST change.
    \*/
    lUTCCalLastChange = CsUTCCalTimeLastUSDLSTChange( UTCCalendarTimeNow ) ;

    /*\
    |*| Break the UTC Calendar time into its components.
    \*/
    UTCBrokenDown = *localtime( &lUTCCalLastChange ) ;

    /*\
    |*| Determine the adjustment. If the last DLST change was in October then
    |*| the change was only (TimeZone - 1 + 2) hours away for the Home location.
    |*| If the last DLST change was in April the change was (TimeZone + 2)
    |*| hours away.
    \*/
    if ( UTCBrokenDown.tm_mon == OCTOBER_MONTH_NUMBER )  {
        lAdjust = CS_SECONDS_IN_AN_HOUR ;
    }
    else  {
        lAdjust = 0 ;
    }

    /*\
    |*| Get the difference between the UTC Calendar Time now and the UTC
    |*| Calendar time of the last US DLST change.
    \*/
    lTimeDifference = UTCCalendarTimeNow - lUTCCalLastChange ;

    /*\
    |*| If the time difference is greater then the sum of the Time Zone Offset
    |*| and the Home Change Hour (2 AM) then it has been a long enough time
    |*| for the effect of US DLST to reach the local time zone. (Example:
    |*| 
    |*| The US DLST change starts at 00:00 hours UTC time. 
    |*|         The effect is not felt on the East coast until 
    |*|         (FALL   (5 -1 + 2 = 6 ) )
    |*|         (SPRING (5    + 2 = 7 ) )
    |*|         The effect is not felt on the West Coast until
    |*|         (FALL   (8 -1 + 2 = 9 ) )
    |*|         (SPRING (8    + 2 = 10) )
    |*|
    \*/
    if ( lTimeDifference >=
        ( lTimeZoneOffsetSeconds - lAdjust + 
        (LONGWORD) (CS_HOME_DLST_CHANGE_HOUR * CS_SECONDS_IN_AN_HOUR) ) ) {

        /*\
        |*| The local Time Zone now matches the US DLST state.
        \*/
        bItIsHomeDLST = bCsItIsUSDLST( UTCCalendarTimeNow );

    }
    else  {

        /*\
        |*| The local Time Zone is still different from the US DLST state.
        \*/
        bItIsHomeDLST = ! bCsItIsUSDLST( UTCCalendarTimeNow );
    }

    CS_EXIT( sFuncName, rResult ) ;
    return( bItIsHomeDLST ) ;
}



#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  CsUTCCalTimeLastUSDLSTChange - UTC Cal Time Last US DLST Change
***************************************************************************
*   Copyright (C) 1993, 1994 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*+
*       time_t
*       CsUTCCalTimeLastUSDLSTChange(
*           time_t      UTCCalendarTime /* I  UTC Calendar time */
*       ) ;
*
*-  Description:
*       This function is used to determine the UTC Calendar time of the
*       last US DLST change.
*
*-  Algorithm:
*
*       Determine the year, month and day based on the current UTC time.
*
*       SET return value to appropriate Calendar Time.
*
*       RETURN Calendar time.
*
*-  Implicit Inputs:
*       CS_US_DLST_CHANGE_HOUR
*
*-  Implicit Outputs:
*       None
*
*-  Return Values:
*       0 if error
*       Calendar time of last US DLST change
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       localtime
*       iDayFirstSundayAprilGivenYear
*       iDayLastSundayOctoberGivenYear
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
*+  Revision History
*   26-MAY-1994         HawkinsJ        Initial creation.
***************************************************************************
#endif



time_t
CsUTCCalTimeLastUSDLSTChange(
    time_t      UTCCalendarTime         /* I  UTC Calendar time */
)  {
    CS_DEF_FUNCNAME("CsUTCCalTimeLastUSDLSTChange") ;
    RETCODE                     rResult ;
    struct tm                   UTCLocalTime ;
    time_t                      UTCCalLastUSDLSTChange ;
    int                         iChangeHour ;
    int                         iTheDay ;
    int                         iTargetYear;
    int                         iTargetMonth ;
    int                         iTargetDay ;

    CS_ENTER( sFuncName ) ;

    rResult = RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED ) ;

        /*\
        |*| Get localtime format of the UTC time.
        \*/
        UTCLocalTime = *localtime( &UTCCalendarTime ) ;

        iChangeHour = CS_US_DLST_CHANGE_HOUR ;

        /*\
        |*| Narrow down the moment of change using month, day, hour.
        \*/
        switch( UTCLocalTime.tm_mon )  {

            case 0:                     /* Jan. */
            case 1:                     /* Feb. */
            case 2:                     /* Mar. */
                iTargetYear = UTCLocalTime.tm_year - 1 ;
                iTargetMonth = OCTOBER_MONTH_NUMBER ;
                iTargetDay = 
                    iDayLastSundayOctoberGivenYear( iTargetYear )  ;
                break ;
            case 10:                    /* Nov. */
            case 11:                    /* Dec. */
                iTargetYear = UTCLocalTime.tm_year ;
                iTargetMonth = OCTOBER_MONTH_NUMBER ;
                iTargetDay = 
                    iDayLastSundayOctoberGivenYear( iTargetYear )  ;
                break ;
            case 4:                     /* May  */
            case 5:                     /* Jun. */
            case 6:                     /* Jul. */
            case 7:                     /* Aug. */
            case 8:                     /* Sep. */
                iTargetYear = UTCLocalTime.tm_year ;
                iTargetMonth = APRIL_MONTH_NUMBER ;
                iTargetDay = 
                    iDayFirstSundayAprilGivenYear( iTargetYear )  ;
                break ;
            case 3:                     /* Apr. */
                /*\
                |*| Get the day of the first Sunday in April.
                \*/
                iTheDay = 
                    iDayFirstSundayAprilGivenYear( UTCLocalTime.tm_year )  ;

                /*\
                |*| Are we before, after, or at the day of change?
                \*/
                if ( UTCLocalTime.tm_mday < iTheDay )  {
                    iTargetYear = UTCLocalTime.tm_year - 1 ;
                    iTargetMonth = OCTOBER_MONTH_NUMBER ;
                    iTargetDay = 
                        iDayLastSundayOctoberGivenYear( iTargetYear )  ;
                }
                else if ( UTCLocalTime.tm_mday > iTheDay )  {
                    iTargetYear = UTCLocalTime.tm_year ;
                    iTargetMonth = APRIL_MONTH_NUMBER ;
                    iTargetDay = 
                        iDayFirstSundayAprilGivenYear( iTargetYear )  ;
                }
                else  {                 /* The change day */
                    /*\
                    |*| Are we before the hour of change?
                    \*/
                    if ( UTCLocalTime.tm_hour < iChangeHour )  {
                        iTargetYear = UTCLocalTime.tm_year - 1 ;
                        iTargetMonth = OCTOBER_MONTH_NUMBER ;
                        iTargetDay = 
                            iDayLastSundayOctoberGivenYear( iTargetYear )  ;
                    }
                    else  {
                        /*\
                        |*| After the hour of change.
                        \*/
                        iTargetYear = UTCLocalTime.tm_year ;
                        iTargetMonth = APRIL_MONTH_NUMBER ;
                        iTargetDay = 
                            iDayFirstSundayAprilGivenYear( iTargetYear )  ;
                    }
                }
                break ;
            case 9:                     /* Oct. */
                iTheDay = 
                    iDayLastSundayOctoberGivenYear( UTCLocalTime.tm_year )  ;

                if ( UTCLocalTime.tm_mday < iTheDay )  {
                    /*\
                    |*| Before the day of change.
                    \*/
                    iTargetYear = UTCLocalTime.tm_year ;
                    iTargetMonth = APRIL_MONTH_NUMBER ;
                    iTargetDay = 
                        iDayFirstSundayAprilGivenYear( iTargetYear )  ;
                }
                else if ( UTCLocalTime.tm_mday > iTheDay )  {
                    /*\
                    |*| After the day of change.
                    \*/
                    iTargetYear = UTCLocalTime.tm_year ;
                    iTargetMonth = OCTOBER_MONTH_NUMBER ;
                    iTargetDay = 
                        iDayLastSundayOctoberGivenYear( iTargetYear )  ;
                }
                else  {
                    if ( UTCLocalTime.tm_hour < iChangeHour )  {
                        /*\
                        |*| Before the repeat hour.
                        \*/
                        iTargetYear = UTCLocalTime.tm_year ;
                        iTargetMonth = APRIL_MONTH_NUMBER ;
                        iTargetDay = 
                        iDayFirstSundayAprilGivenYear( iTargetYear )  ;
                    }
                    else  {
                        /*\
                        |*| After the change hour.
                        \*/
                        iTargetYear = UTCLocalTime.tm_year ;
                        iTargetMonth = OCTOBER_MONTH_NUMBER ;
                        iTargetDay = 
                            iDayLastSundayOctoberGivenYear( iTargetYear )  ;
                    }
                }
                break ;

        }  /* End switch */

    /*\
    |*| Capture the target data.
    \*/
    UTCLocalTime.tm_year        = iTargetYear ;
    UTCLocalTime.tm_mon         = iTargetMonth ;
    UTCLocalTime.tm_mday        = iTargetDay ;
    UTCLocalTime.tm_hour        = CS_US_DLST_CHANGE_HOUR ;
    UTCLocalTime.tm_min         = 0 ;
    UTCLocalTime.tm_sec         = 0 ;

    /*\
    |*| Convert to UTC Calendar time from localtime format.
    \*/
    UTCCalLastUSDLSTChange = mktime(&UTCLocalTime) ;

    CS_EXIT( sFuncName, rResult ) ;

    return UTCCalLastUSDLSTChange ;
}


#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  iDayFirstSundayAprilGivenYear - Return the day number of the first 
*                                          Sunday in April for the given year.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       int
*       iDayFirstSundayAprilGivenYear(
*           int iYear           /* I  Year number or (-1 = Use Current year) */
*                               /*    Year number == (Year-1900)  */
*       )  ;
*
*-  Description:
*       This function finds and returns the day number (1-7) of the
*       first Sunday in April for the given year. If the supplied
*       year is equal to -1, the current year will be used.
*
*-  Algorithm:
*       CALL time to get the current calendar time.
*
*       CALL localtime to get the broken down time.
*
*       Force the month to be April and the day to be the 1st.
*
*       IF the supplied year is not equal to -1 THEN
*
*           Set the year to the supplied year value.
*
*       ENDIF.
*
*       CALL mktime to convert to calendar time.
*
*       CALL localtime to convert to broken down time.
*
*       IF the day_of_the_week is Sunday THEN
*           Return 1 because the 1st is Sunday.
*
*       ELSE the first is not Sunday THEN
*
*           Subtract the week_day_number from the number of days in a week.
*
*           Add 1 to get the day number which corresponds to the first 
*               Sunday.
*       ENDIF.
*
*-  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*       None 
*
*-  Return Values:
*       The day number that corresponds to the first Sunday in April for
*           the given year. This will ALWAYS be in the range 1-->7.
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       time
*       localtime
*       mktime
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
*+  Revision History:
***************************************************************************
#endif



int
iDayFirstSundayAprilGivenYear(
    int iYear           /* I  Year number or (-1 = Use Current year) */
                        /*    Year number == (Year-1900)  */
)  {
    time_t CalendarTime ;
    struct tm LocalTime ;

    /*\
    |*| Get the current year.
    \*/
    CalendarTime = time( NULL ) ;
    LocalTime = *localtime( & CalendarTime ) ;

    /*\
    |*| Adjust to April 1, this year.
    \*/
    LocalTime.tm_mday = 1 ;    /* 1st day of the month */
    LocalTime.tm_hour = 1 ;    /* Early hour */
    LocalTime.tm_sec  = 0 ;
    LocalTime.tm_min  = 0 ;
    LocalTime.tm_mon  = APRIL_MONTH_NUMBER ;    /* 0->11 count */

    /*\
    |*| Adjust year if not equal to -1.
    \*/
    if ( iYear != -1 )  {
        LocalTime.tm_year = iYear ;
    }

    /*\
    |*| Convert to calendar time and back to localtime ;
    \*/
    CalendarTime = mktime( & LocalTime ) ;
    LocalTime = *localtime( & CalendarTime ) ;

    /*\
    |*| Find the day number of the first Sunday in April.
    \*/
    if ( LocalTime.tm_wday == WEEKDAY_COUNT_SUNDAY )  {

        /*\
        |*| The first is a Sunday.
        \*/
        return 1 ;

    }
    else  {    /*The first is not a Sunday */

        /*\
        |*| Compute the date of the first Sunday.
        \*/
        return ( (WEEK_DAYS - LocalTime.tm_wday) + 1 ) ;

    }

}


#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  iDayLastSundayOctoberGivenYear - Return the day number of the last 
*                                     Sunday in October for the current year.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       int
*       iDayLastSundayOctoberGivenYear(
*           int iYear           /* I  Year number or (-1 = Use Current year) */
*                               /*    Year number == (Year-1900)  */
*       )  ;
*
*-  Description:
*       This function finds and returns the day number (25-31) of the
*       last Sunday in October. If the supplied year is equal to -1, 
*       the current year will be used.
*
*-  Algorithm:
*       CALL time to get the current calendar time.
*
*       CALL localtime to get the broken down time.
*
*       Force the month to be October and the day to be the 31st.
*
*       IF the supplied year is not equal to -1 THEN
*
*           Set the year to the supplied year value.
*
*       ENDIF.
*
*       CALL mktime to convert to calendar time.
*
*       CALL localtime to convert to broken down time.
*
*       Subtract the week_day_number from the number of days in October.
*
*       Return the computed value.
*
*-  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*       None 
*
*-  Return Values:
*       The day number that corresponds to the last Sunday in October for
*           the given year. This will ALWAYS be in the range 25-->31.
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       time
*       localtime
*       mktime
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
*+  Revision History:
***************************************************************************
#endif



int
iDayLastSundayOctoberGivenYear(
    int iYear           /* I  Year number or (-1 = Use Current year) */
                        /*    Year number == (Year-1900)  */
)  {
    time_t CalendarTime ;
    struct tm LocalTime ;

    /*\
    |*| Get the current year.
    \*/
    CalendarTime = time( NULL ) ;
    LocalTime = *localtime( & CalendarTime ) ;

    /*\
    |*| Adjust to October 31, this year.
    \*/
    LocalTime.tm_mday = 31 ;   /* Last day of the month */
    LocalTime.tm_hour = 1 ;    /* Early hour */
    LocalTime.tm_sec  = 0 ;
    LocalTime.tm_min  = 0 ;
    LocalTime.tm_mon  = OCTOBER_MONTH_NUMBER ;    /* 0->11 count */

    /*\
    |*| Adjust year if not equal to -1.
    \*/
    if ( iYear != -1 )  {
        LocalTime.tm_year = iYear ;
    }

    /*\
    |*| Convert to calendar time and back to localtime ;
    \*/
    CalendarTime = mktime( & LocalTime ) ;
    LocalTime = *localtime( & CalendarTime ) ;

    /*\
    |*| Compute the date of the LAST Sunday.
    \*/
    return (OCTOBER_MONTH_DAYS - LocalTime.tm_wday) ;

}

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  bCsItIsHomeDLST2 - Is it Home DLST Based On Home Time
***************************************************************************
*   Copyright (C) 1993, 1994 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*+
*       BOOLEAN
*       bCsItIsHomeDLST2(
*           struct tm *pHomeTime        /* I  -> to Home date/time struct */
*       )  ;
*
*-  Description:
*       This function takes the Home time and date and determines if it is
*       legally (U.S.) Daylight Savings Time or not. Currently by
*       U.S. law the changes take place the first Sunday of April and
*       the last Sunday of October. The UTC DLST change is at at 2 A.M. in  the morning.
*
*       The input data is expected to be HOME time.
*       Home time will be correct unless the current date is 
*       close to the Daylight Savings Change. If close to the change
*       Home time is unreliable due to the time regression in the
*       Fall change.
*
*-  Algorithm:
*       Determine the hour of DLST change.
*
*       Create a switch statement where each month is a case.
*
*       For Months where there is not DLST change return the
*           appropriate TRUE/FALSE.
*
*       IF the month is April THEN
*           CALL iDayFirstSundayAprilGivenYear to get the day of change.
*
*           IF before the day THEN
*               Return a FALSE.
*
*           ELSE IF after the day THEN
*               Return a TRUE.
*
*           ELSE the day of change THEN
*               IF before the hour of change THEN
*                   Return a FALSE.
*               ELSE
*                   Return a TRUE.
*               ENDIF.
*           ENDIF.
*
*       ENDIF.
*
*       IF the month is October THEN
*           CALL iDayLastSundayOctoberGivenYear to get the day of change.
*
*           IF before the day THEN
*               Return a TRUE.
*
*           ELSE IF after the day THEN
*               Return a FALSE.
*
*           ELSE the day of change THEN
*               IF before the hour of change THEN
*                   Return a TRUE.
*               ELSE
*                   Return a FALSE.
*               ENDIF.
*           ENDIF.
*
*       ENDIF.
*
*-  Implicit Inputs:
*       Date/time data: MMDDYY:HH
*
*-  Implicit Outputs:
*       None 
*
*-  Return Values:
*       TRUE if it is legally DLST
*       FALSE if it is not legally DLST
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       iDayFirstSundayAprilGivenYear
*       iDayLastSundayOctoberGivenYear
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
*+  Revision History:
*   07-OCT-1994         HawkinsJ        Rename from 
*                                       bDaylightSavingsTimeByLaw plus
*                                       change input arg. to Home Time
*                                       only.
***************************************************************************
#endif


BOOLEAN
bCsItIsHomeDLST2(
    struct tm *pHomeTime        /* I  -> to Home date/time struct */
)  {
    int iTheDay ;
    int iChangeHour ;
    BOOLEAN     bIsDLST ;

    /*\
    |*| Determine the hour of change.
    \*/
    iChangeHour = 2 ;

    /*\
    |*| Narrow down the moment of change.
    \*/
    switch( pHomeTime->tm_mon )  {

        case 0:                 /* Jan. */
        case 1:                 /* Feb. */
        case 2:                 /* Mar. */
        case 10:                /* Nov. */
        case 11:                /* Dec. */
            bIsDLST = FALSE ;
            break ;
        case 3:                 /* Apr. */
            /*\
            |*| Get the day of the first Sunday in April.
            \*/
            iTheDay = iDayFirstSundayAprilGivenYear( pHomeTime->tm_year )  ;

            /*\
            |*| Are we before, after, or at the day of change?
            \*/
            if ( pHomeTime->tm_mday < iTheDay )  {
                bIsDLST = FALSE ;               /* Before the change day */
            }
            else if ( pHomeTime->tm_mday > iTheDay )  {
                bIsDLST = TRUE ;                /* After the change day */
            }
            else  {                     /* The change day */
                /*\
                |*| Are we before the hour of change?
                \*/
                if ( pHomeTime->tm_hour < iChangeHour )  {
                    bIsDLST = FALSE ;   /* Before the change hour */
                }
                else  {
                    bIsDLST = TRUE ;    /* After or equal to the change hour */
                }
            }
            break ;
        case 4:                 /* May  */
        case 5:                 /* Jun. */
        case 6:                 /* Jul. */
        case 7:                 /* Aug. */
        case 8:                 /* Sep. */
            bIsDLST = TRUE ;
            break ;
        case 9:                 /* Oct. */
            iTheDay = iDayLastSundayOctoberGivenYear( pHomeTime->tm_year )  ;
            if ( pHomeTime->tm_mday < iTheDay )  {
                bIsDLST = TRUE ;
            }
            else if ( pHomeTime->tm_mday > iTheDay )  {
                bIsDLST = FALSE ;
            }
            else  {
                if ( pHomeTime->tm_hour < iChangeHour )  {
                    bIsDLST = TRUE ;
                }
                else  {
                    bIsDLST = FALSE ;
                }
            }
            break ;

    }  /* End switch */

    return bIsDLST ;

}
