#define WNT_HIGHRES_LOG

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: sCsDateGet
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*+
*       CHAR *
*       sCsDateGet(
*           CHAR *sDate                  /* O formatted date             */
*       ) ;
*
*-  Description:
*       This function builds a current date/time string in LOG format.
*
*-  Algorithm:
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       Date and time in LOG format.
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
*       None
*
*+  Revision History:
*   
**************************************************************************
#endif

#include <string.h>
#include <time.h>

#include "cs.h"
#include "csintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
 
CHAR *
sCsDateGet(
    CHAR *sDate                         /* O formatted date             */
){
    static char *sMonthAbbrev = "JanFebMarAprMayJunJulAugSepOctNovDec" ; 
    time_t tpCalendarTime;
    struct tm *tpLocalTime;
 
    /*********************************************************************
     * Check <time.h> documentation to see how this works 
     *********************************************************************
     */
    tpCalendarTime = CS_TIME(NULL);             /* Get calendar time     */
    tpLocalTime = localtime(&tpCalendarTime);/* Convert to local time */
 
    /*********************************************************************
     * Build a formatted date/time string into sDate 
     *********************************************************************
     */
    sprintf(sDate,"%02d %3.3s %4d %02d:%02d:%02d",
        tpLocalTime->tm_mday,&sMonthAbbrev[tpLocalTime->tm_mon*3],
        tpLocalTime->tm_year+1900,
        tpLocalTime->tm_hour,tpLocalTime->tm_min,tpLocalTime->tm_sec) ;
 
    return sDate ;
}

CHAR *
sCsGetFormattedHighresTime(
    char *sDate
){
    CS_HIGHRES_TIME_T Time ;
    CS_LOCAL_TIME_T LTime ;

    vCsGetHighResTime(&Time) ;
    vCsHighresTimeTToLocalTimeT(&LTime,&Time) ;

    return(sCsFormatLocalTimeT(sDate,&LTime)) ;
}
  
void
vCsTimeTToLocalTimeT(
    CS_LOCAL_TIME_T   *pTime,
    time_t  Time
){
    struct      tm tm ;

    tm = *localtime(&Time) ;

    pTime->ulYear = tm.tm_year+1900 ;
    pTime->ulMonth = tm.tm_mon+1 ;
    pTime->ulDay = tm.tm_mday ;
    pTime->ulHour = tm.tm_hour ;
    pTime->ulMinute = tm.tm_min ;
    pTime->ulSecond = tm.tm_sec ;
}

void
vCsHighresTimeTToLocalTimeT(
    CS_LOCAL_TIME_T *pTime,
    CS_HIGHRES_TIME_T *pHTime
){
    vCsTimeTToLocalTimeT(pTime,pHTime->Seconds) ;
    pTime->ulNanoSeconds = pHTime->NanoSeconds ;
}

char *
sCsFormatLocalTimeT(
    char *sTime,
    CS_LOCAL_TIME_T *pTime
){
    sprintf(sTime,
        "%04lu/%02lu/%02lu %02lu:%02lu:%02lu"
#if defined(__QNX4__) || defined(__linux__) || defined(WNT_HIGHRES_LOG)
        ".%03lu"
#endif
        ,
        pTime->ulYear,              /* the REAL year */
        pTime->ulMonth,             /* month - 1-12 */
        pTime->ulDay,               /* day - 1-31 */
        pTime->ulHour,              /* hour - 0-23 */
        pTime->ulMinute,            /* minute - 0-59 */
        pTime->ulSecond                 /* second - 0-59 */
#if defined(__QNX4__) || defined(__linux__) || defined(WNT_HIGHRES_LOG)
        ,pTime->ulNanoSeconds/1000000L /* milliseconds */
#endif
    ) ;
    return(sTime) ;
}
