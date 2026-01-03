#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  rCsSetSystemTimeClock - Set System Clock to new time
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*+
*       RETCODE
*       rCsSetSystemTimeClock(
*           CS_TIME_T *pTimeData        /* I  Time to force on System Clock */
*       ) ;
*
*-  Description:
*       This function is used to force a supplied time on to the clock of
*       current computer.
*
*-  Algorithm:
*       For the NOS/DOS level computer:
*       
*           CALL stime with the CalendarTime component of the 
*               Time Services time data.
*       
*           IF Observing_Home_DLST THEN
*
*               CAll CS_SET_DLST to set the DLST state in shared memory.
*
*           ENDIF
*
*
*       For the VAX computer:
*           CALL localtime to get the local time equivalent of the
*               the clendar time supplied by the caller.
*
*           CALL sys$bintim to convert to VAX 100-nanosecond tick
*               time.
*
*           CALL sys$setime to set the system clock time.
*
*-  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*       System Clock set to new time
*
*-  Return Values:
*       For the NOS?DOS always return a success.
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       stime - DOS routine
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
*       24-Oct-1994             HawkinsJ        Add code for NOS to compute
*                                               and set DLST state each time
*                                               this function is called.
*
***************************************************************************
#endif

#include        <time.h>
#ifdef VMS
#include        <descrip.h>
#include        <ssdef.h>
#include        <string.h>
#endif
#include        "cs.h"
#include        "csintrnl.h"

#if defined(__linux__)
#include <sys/time.h>
#include <unistd.h>
#include <errno.h>
#endif


#define CompId CS

extern CS_TIME_SERVICES *GpTimeServices ; 

RETCODE
rCsSetSystemTimeClock(
    CS_TIME_T *pTimeData        /* I  Time to force on System Clock */
)  {
    RETCODE     rResult ;
#ifdef VMS
    char        sNewTime[30];
    struct tm   *pLocalTime ;
    struct dsc$descriptor TimeDescriptor ;
    ULONGWORD   ulNanoTime[2] ;
    SERVSTAT    Status ;
    int         iLocalYear ;
    CS_TIME_T   CsTimeT ;
    static char *sMonths[] =  {"JAN","FEB","MAR",
            "APR","MAY","JUN",
            "JUL","AUG","SEP",
            "OCT","NOV","DEC" } ;
#endif    

#ifndef VMS
    TIME_OFFSETS DLSTTz ;       /* DLST/TZ combination */
#endif
/*
 * initial check to make sure time services have been initialized.  if not
 * you can't set the clock.  rTimeServicesInit should have run long before
 * this code can ever be reached.
 */
    if (GpTimeServices == NULL)  {  /* if no time services */
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_TIME_SERVICES_UNINI)) ;
    }

    rResult = RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED ) ;

#ifndef VMS

    /*\
    |*| Set the system clock to the UTC time as delivered.
    \*/
#if defined(NOS)
    stime( &(pTimeData->CalendarTime) ) ;

#elif defined(__QNX4__)
    {
        struct timespec NewTime ;

        NewTime.tv_sec = pTimeData->CalendarTime ;
        NewTime.tv_nsec = 0 ;                       /* no nanoseconds part */
        if (clock_settime(CLOCK_REALTIME,&NewTime) == -1)  {    /* failed! */
            return(SERVSTAT_TO_RETCODE(errno)) ;
        }
    }

#elif defined(__linux__)
    {
        struct timeval NewTime ;

        NewTime.tv_sec = pTimeData->CalendarTime ;
        NewTime.tv_usec = 0 ;

        if (settimeofday(&NewTime,NULL) == -1)  {    /* failed! */
            return(SERVSTAT_TO_RETCODE(errno)) ;
        }

    }
#elif defined(WNT)
    {
        SYSTEMTIME  NewTime ;
        struct tm tm ;

        tm = *gmtime(&pTimeData->CalendarTime) ;    /* get expanded info */
        NewTime.wYear = tm.tm_year+1900 ;
        NewTime.wMonth = tm.tm_mon+1 ;
        NewTime.wDay = tm.tm_mday ;
        NewTime.wHour = tm.tm_hour ;
        NewTime.wMinute = tm.tm_min ;
        NewTime.wSecond = tm.tm_sec ;
        NewTime.wMilliseconds = 0 ;
        if (!SetSystemTime(&NewTime))  {
            return(SERVSTAT_TO_RETCODE(GetLastError())) ;
        }
    }
#endif

    /*\
    |*| If we are observing DLST then compute the current DLST state and
    |*| update shared memory with the result.
    \*/
    if ( CS_OBSERVE_DLST_AT_HOME )  {
        CS_COMMENT("csssytim:Observe DLST...") ;
        /*\
        |*| Get the current DLST/TZ state.
        \*/
        DLSTTz = CS_DLST_TZ ;
        CS_COMMENT_BEGIN
            "csssytim: Old DLSTTz = %01x", DLSTTz
        CS_COMMENT_END

        /*\
        |*| Compute the DLST/TZ combination.
        \*/
        DLSTTz = CS_SET_DLST( DLSTTz,
            bCsItIsHomeDLST( 
            CS_GET_UTC_TIME, 
            (INT16) (CS_TIME_ZONE_C( DLSTTz )))) ;
        CS_COMMENT_BEGIN
            "csssytim: Computed DLSTTz = %01x", DLSTTz
        CS_COMMENT_END

        /*\
        |*| Set shared memory with the result.
        \*/
        rResult = rCsUpdateTimeServDLSTTz( DLSTTz ) ;

        if ( CS_SUCCESS( rResult ) )  {
            CS_COMMENT_BEGIN
                "csssytim: New Mem DLSTTz = %01x", CS_DLST_TZ
            CS_COMMENT_END
        }
    }
#if defined(__QNX4__) || defined(__linux__)
/*
 * issue a /arcs/bin/timeset command.  this is expected to be an
 * executable module which will synchronize the hardware (CMOS) clock with
 * the current system clock.
 */
    system("/arcs/bin/timeset") ;
#endif

#else
/*
 * VMS wants to set the clock using local time, so first convert the supplied
 * time to local time using CS time functions.  localtime() would normally take
 * care of this, but currently VMS doesn't know the unix concept of timezone
 * conversion to and from UTC.  the code below looks very strange, mostly due
 * to the design of the CS.*TIME macros - which operate almost exclusively on
 * CS_TIME_T values.  note that we need to play around with the DLSTTz value
 * which controls the conversion.  we want to use our local DLSTTz values, and
 * not the values passed in pTimeData (at best they are for another system,
 * and at worst, they are undefined).
 */
    CsTimeT.CalendarTime = pTimeData->CalendarTime ;
    CsTimeT.DLSTTz = GpTimeServices->DLSTTz ;
    CS_SET_UTC_TIME(CsTimeT,CS_LOCAL_TIME(CsTimeT));
    pLocalTime = localtime( &(CsTimeT.CalendarTime) ) ;
    iLocalYear = pLocalTime->tm_year + 1900 ;   /* tm_year is year-1900 */

    sprintf( sNewTime, "%02d-%s-%04d %02d:%02d:%02d",
        pLocalTime->tm_mday,
        sMonths[pLocalTime->tm_mon],
        iLocalYear ,
        pLocalTime->tm_hour,
        pLocalTime->tm_min,
        pLocalTime->tm_sec ) ;

    TimeDescriptor.dsc$w_length =  strlen(sNewTime);
    TimeDescriptor.dsc$b_dtype = DSC$K_DTYPE_T ;
    TimeDescriptor.dsc$b_class = DSC$K_CLASS_S ;
    TimeDescriptor.dsc$a_pointer =  sNewTime;
    Status = sys$bintim( &TimeDescriptor, ulNanoTime ) ;
    if (Status&1)  {            /* if binary time was converted */
        Status = sys$setime( ulNanoTime ) ; /* set the clock */
    }
    rResult = SERVSTAT_TO_RETCODE(Status) ;
#endif

    return rResult ;
}
