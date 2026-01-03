#ifdef FILE_PROLOG
**************************************************************************
*- File:  csgetime.c - Get Time
**************************************************************************
*  Copyright (c) 1992, 1993 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       Get time functions(s) 
*
*+  Contents:
*       EXTERNAL vCsGetTime - Get Time Services Time 
*
*+  Revision History:
**************************************************************************
#endif

#include <time.h>
#include "cs.h"
#include "csintrnl.h"

#if defined(__linux__)
#include <sys/time.h>
#include <unistd.h>
#endif

extern CS_TIME_SERVICES *GpTimeServices ; 
extern CS_CVT *pCsCvt ;

static const COMP_ID CompId = CS ;

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  vCsGetTime - Get Time Services Time 
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*       #include    "csintrnl.h"
*+
*       void 
*   vCsGetTime(
*       CS_TIME_T *pCsTimeData /* I  -> struct to receive time data. */
*       ) ;
*
*-  Description:
*   This function returns the current Time Services time data 
*   in the data structure provided by the caller.
*
*   If the CS Time Services shared memory has not been initialized
*   this function will mark the DLST/TZ status as invalid. It will
*   return the time from library call ''time'' regardless of whether
*   the CS Time Services has been initialized or NOT.
*
*-  Algorithm:
*   Set the calendar time variable to the value of the
*       current time from library call time.
*
*   CALL rCsEnqueLck to LOCK the TimeServices Shared memory for 
*       a protected read.
*
*   IF the shared memory Time Service data pointer is NULL OR
*       the Time Services data init has NOT been done THEN
*
*       SET the variable with the combined DLST and time zone data
*       to invalid DLST Time Zone data ;
*
*   ELSE the Time Services data init has been done THEN
*
*       SET the variable with the combined DLST and time zone data
*       to the current Time Services DLST and time zone data.
*
*   ENDIF.
*
*   CALL rCsDequeLck to UNLOCK the TimeServices memory for a 
*       protected read.
*
*   Return.
*
*-  Implicit Inputs:
*       GpTimeServices - Pointer to the Time Services shared memory.
*   pCsTimeData - Pointer to used supplied data structure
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
*   time
*   rCsEnqueLck
*   rCsDequeLck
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
*   15-Oct-1993         HawkinsJ    Remove embedded locks
***************************************************************************
#endif

void 
vCsGetTime(
    CS_TIME_T *pCsTimeData  /* I  -> struct to receive time data. */
) {
    CS_DEF_FUNCNAME("vCsGetTime") ;
#if defined(TS_SM_LOCK)
    RETCODE         rResult ;
#endif

    CS_ENTER( sFuncName ) ;

    pCsTimeData->CalendarTime = time( NULL ) ;
    pCsTimeData->DLSTTz = CS_INVALID_DLST_MASK ;

#if defined(TS_SM_LOCK)
    rResult = rCsLockTsSharedMemory(CS_LOCK_PROTECTED_READ) ;
    if ( ! CS_SUCCESS( rResult ) )  {

    CS_MSG_BEGIN
        CS_REASON_LOCK_FAIL, NULL, "read,vCsGetTime", rResult
    CS_MSG_END

    pCsTimeData->DLSTTz = CS_INVALID_DLST_MASK ;

    return ;

    }
#endif

    if ( (GpTimeServices == NULL) || ( ! GpTimeServices->bInitDone ) )  {

        pCsTimeData->CalendarTime = time( NULL ) ;
        pCsTimeData->DLSTTz = CS_INVALID_DLST_MASK ;

    }
    else  {                     /* Init has been done */

#if defined(SYSCLOCK_UTC)
        pCsTimeData->CalendarTime = time( NULL ) ;
#else
        pCsTimeData->CalendarTime = CS_LOCAL_TO_UTC( time(NULL), 
            GpTimeServices->DLSTTz ) ;    
#endif
        pCsTimeData->DLSTTz = GpTimeServices->DLSTTz ;

    }
#if defined(TS_SM_LOCK)
    rCsUnlockTsSharedMemory() ;
#endif
    CS_EXIT( sFuncName,CS_RETCODE_SUCCESS ) ;
    return ;

}

void
vCsGetHighResTime(
    CS_HIGHRES_TIME_T *pTime
){
#if defined(__QNX4__)

    clock_gettime(CLOCK_REALTIME,(void*)pTime) ;

#elif defined(WIN32) || defined(WNT)

    SYSTEMTIME UtcTime ;
    SYSTEMTIME LocalTime ;
    static struct tm tm ;
    static WORD wLastHour = 0xffff ;
    static WORD wLastDay ;
    static WORD wLastMonth ;
    static WORD wLastYear ;
    static time_t  LastHourTime ;
    static WORD wSecondsIntoLastHour ;
    static BOOLEAN bSpecLocalFailed = FALSE ;
/*
 * this is kind of funky.  basically, we need a time_t value and a
 * nanoseconds value.  NT does not provide an API for this, so we
 * synthesize it as follows.  first, get the local time from NT.  this
 * gives us all of the values contained in a "struct tm" - plus a
 * milliseconds value.
 *
 * plug these into a struct tm, and hand it to mktime.  this gives us
 * a time_t which corresponds to the acqired local time we got from NT.
 * now subtract from that the number of seconds elapsed in the current
 * hour.  this becomes our new "time base".
 *
 * now, all of that stuff is done (at most) once per hour.  so at any given
 * time within that hour, we need only add the seconds to the previously
 * saved time_t in order to get the correct time_t for the current second.
 *
 * once all of that is done, the milliseconds field is simply converted
 * to nanoseconds, and we are done.
 */ 
again: ;
    GetSystemTime(&UtcTime) ;
    if (UtcTime.wHour != wLastHour ||
        UtcTime.wDay != wLastDay ||
        UtcTime.wMonth != wLastMonth ||
        UtcTime.wYear != wLastYear
        )  {
        wLastHour = UtcTime.wHour ;
        wLastDay = UtcTime.wDay ;
        wLastMonth = UtcTime.wMonth ;
        wLastYear = UtcTime.wYear ;
        /*
         * check if we have previously failed a call to convert system time
         * to local time - which the docs say happens on 95 (not supported).
         * best we can do there is ask for local time, compare the seconds,
         * and repeat the process over if they do not match.  this is all
         * about doing the local time conversion, and the assumption that
         * only the system knows about the timezone, and we do not.
         */
        if (!bSpecLocalFailed)  {
            if (!SystemTimeToTzSpecificLocalTime(NULL,&UtcTime,&LocalTime))  {
                bSpecLocalFailed = TRUE ;   /* win 95 */
                goto dogetlocal ;
            }
        }
        else  {
dogetlocal: ;
            GetLocalTime(&LocalTime) ;
            if (LocalTime.wSecond != UtcTime.wSecond)  {
                wLastHour = 0xffff ;        /* force another trip back */
                goto again ;
            }
        }
        tm.tm_year = LocalTime.wYear-1900 ;
        tm.tm_mon = LocalTime.wMonth-1 ;
        tm.tm_mday = LocalTime.wDay ;
        tm.tm_hour = LocalTime.wHour ;
        tm.tm_min = LocalTime.wMinute ;
        tm.tm_sec = LocalTime.wSecond ;
        tm.tm_isdst = -1 ;  /* RTL calculates daylight savings */
        LastHourTime = mktime(&tm)-
            ((LocalTime.wMinute*60L)+LocalTime.wSecond) ;
    }
    pTime->Seconds = LastHourTime+(UtcTime.wMinute*60L)+UtcTime.wSecond ;
    pTime->NanoSeconds = UtcTime.wMilliseconds*1000000L ;

#elif defined(__linux__)

    struct timeval TimeNow ;

    gettimeofday(&TimeNow,NULL) ;
    pTime->Seconds = TimeNow.tv_sec ;
    pTime->NanoSeconds = TimeNow.tv_usec*1000L ;

#else

    time((void *)(&pTime->Seconds)) ;
    pTime->NanoSeconds = 0 ;

#endif

}
