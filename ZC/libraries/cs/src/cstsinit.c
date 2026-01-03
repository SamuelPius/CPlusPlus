#ifdef FILE_PROLOG
**************************************************************************
*- File:  cstsinit.c - Time Services Init 
**************************************************************************
*  Copyright (c) 1992, 1993 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       This file include finctions used to initialize the Time Services
*       shared memory.
*
*+  Contents:
*       EXTERNAL rCsTimeServicesInit - CS Time Services Initialization
*       INTERNAL bCsSysClockTzSetCheck - Checks if environment TZ matches
*                shared memory set by arcs configuration file
*
*+  Revision History:
*   07-Oct-1994         HawkinsJ        Remove private functions and 
*                                       reference functions in CSDLST.C
*                                       Reference bCsItIsUSDLST for UTC time
*                                       based systems. Reference
*                                       bCsItIsUSDLST2 for systems (Non-UTC)
*                                       that carry Home time in the System
*                                       Clock.
**************************************************************************
#endif

#include <stdio.h>
#include <time.h>
#include "cs.h" 
#include "csintrnl.h"

#define WEEKDAY_COUNT_SUNDAY     0
#define WEEK_DAYS                7
#define OCTOBER_MONTH_DAYS       31

static const COMP_ID CompId = CS ;


#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  rCsTimeServicesInit - CS Time Services Initialization
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*+
*       RETCODE
*       rCsTimeServicesInit(
*           void
*       ) ;
*
*-  Description:
*       This function is used to do a minimal initialization of the
*       the CS Time Services. The configuration file will be read
*       to determine the  Time Zone Offset of the current location.
*       The shared memory that holds the Time Services data is initialized
*       with the Time Zone Offset and the Time Services is marked with
*       the Daylight Savings Time(DLST) status. 
*
*       The DLST status will be computed using the "by law" method.
*       (1st Sunday in April, Last Sunday in October)
*
*-  Algorithm:
*       Allocate memory for configuration file read.
*
*       IF the allocation failed return an error code.
*
*       CALL rCsConfigFindKey to get the initialization data.
*
*       IF the find failed return an error code.
*
*       IF the keyword is found with no tokens return an error code.
*
*       Get the Time Zone value from the tokens.
*
*       CALL CS_SET_TZ to setup the Time Zone data in the time data.
*
*       CALL bCsItIsHomeDLST2 to get the current DLST status.
*
*       CALL CS_SET_DLST to declare the DLST as unknown/invalid.
*
*       CALL rCsUpdateTimeServices to update the shared memory with
*           the Time Zone/DLST invalid data.
*
*       IF the CS Time Services update failed then return an error code.
*
*       CALL CS_FREE to free allocated memory.
*
*       Return a rResult code ;
*
*-  Implicit Inputs:
*       Time Zone Offset from the Config File.
*
*-  Implicit Outputs:
*       Shared memory initialized.
*
*-  Return Values:
*       CS_STATUS_ERROR, CS_FAILED_MEMORY_ALLOCATION 
*       CS_STATUS_ERROR, CS_M_TOKEN_KEYWORD_NOT_FOUND
*       CS_STATUS_ERROR, CS_M_TOKEN_REQ_VALUE_MISSING
*       CS_STATUS_ERROR, CS_REASON_FAILED_TIME_SERV_INIT 
*       CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       CS_MALLOC
*       CS_FREE
*       CS_ENTER
*       CS_EXIT
*       rCsMsgPut
*       rCSConfigFindKey
*       CS_SET_TZ
*       CS_SET_INVALID_DLST
*       rCsUpdateTimeServices
*       bCsItIsHomeDLST2 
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
*
*+  Revision History
*   28-May-1993  J. Hawkins     Add "by law" determination of DLST
*   07-Oct-1994  J. Hawkins     Add bCsItIsHomeDLST call for NOS based code.
*   17-Oct-1996  S. Freyder     Convert checks on NOS to checks for SYSCLOCK_UTC
*                               conditional.
*   13-SEP-1997  C. Kuo         Lee2 PTR 44, integrate with CS for CM.
***************************************************************************
#endif


RETCODE
rCsTimeServicesInit(
    void
) {
    CS_DEF_FUNCNAME("rCsTimeServicesInit") ;
    RETCODE             rResult ;
    PARSED_STRING       *pParString ;
    CHAR                cTimeZone ;
    CS_TIME_T           TimeData ;
    BOOLEAN             bItIsDLST ;
    BOOLEAN             bObserveDLST ;
#ifndef SYSCLOCK_UTC    
    struct tm           HomeTime ;
    struct tm           *pHomeTime ;
    time_t              HomeCalendarTime ;
#endif

    CS_ENTER( sFuncName ) ;

    rResult = RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED ) ;

    /*
     *  Allocate memory for polling token data
     */
    if ( ( pParString = ( PARSED_STRING * )
        CS_MALLOC( sizeof( PARSED_STRING ) ) ) == NULL ) {
        rResult = RETURN_CODE( CS_STATUS_ERROR, CS_FAILED_MEMORY_ALLOCATION ) ;
        rCsMsgPut( REASON( rResult ), "" ) ;
        CS_EXIT( sFuncName, rResult ) ;
        return rResult ;
    }

    if ( ! CS_SUCCESS( rResult = rCsConfigFindKey( CS_TIME_SERVICES_KEYWORD,
        pParString ) ) ) {
        rResult = RETURN_CODE(CS_STATUS_ERROR,CS_M_TOKEN_KEYWORD_NOT_FOUND) ;
        rCsMsgPut( REASON( rResult ), "" ) ;
        CS_FREE( (P_VOID) pParString ) ;
        CS_EXIT( sFuncName, rResult ) ;
        return rResult ;
    }

    if ( pParString->wNumTokens <= CS_CONFIG_KEYWORD_ONLY_COUNT ) {
        rResult = RETURN_CODE( 
            CS_STATUS_ERROR, CS_M_TOKEN_REQ_VALUE_MISSING ) ;
        rCsMsgPut( REASON( rResult ), "" ) ;
        CS_FREE( (P_VOID) pParString ) ;
        CS_EXIT( sFuncName, rResult ) ;
        return rResult ;
    }

    cTimeZone = (CHAR) atoi( pParString->sToken[CS_TOKEN_TIME_ZONE] ) ;

    if ( pParString->wNumTokens <= (CS_CONFIG_KEYWORD_ONLY_COUNT +1)) {
        rResult = RETURN_CODE( 
            CS_STATUS_ERROR, CS_M_TOKEN_REQ_VALUE_MISSING ) ;
        rCsMsgPut( REASON( rResult ), "" ) ;
        bObserveDLST = TRUE ;
        CS_COMMENT( "Observe DLST token missing.") ;
        CS_COMMENT( "Set Observe DLST to TRUE by default" ) ;
    }
    else  {
        bObserveDLST = 
            (BOOLEAN) atoi( pParString->sToken[CS_TOKEN_OBSERVE_DLST] ) ;
    }
    
    TimeData.DLSTTz = CS_SET_TZ( 0, cTimeZone ) ;

    if ( bObserveDLST )  {
#ifdef SYSCLOCK_UTC
        /*\
        |*| The time() CRTL function returns UTC time, assume we can get
        |*| daylight savings time based on U.S. DLST rules.
        \*/
        bItIsDLST = bCsItIsHomeDLST( time(NULL), (INT16) cTimeZone ) ;
#else
        /*\
        |*| We're on a system where the time from the system clock
        |*| is Home time. We will do our best to get the DLST state.
        |*| We will simply take the Home Time and add the Time Zone
        |*| offset to get the UTC time approximation.
        |*| If we are within a DLST change time, especially the FALL,
        |*| then the DLST determination maybe inaccurate.
        \*/
        pHomeTime = &HomeTime ;
        HomeCalendarTime = CS_TIME(NULL) ;
        HomeTime = *localtime(&(HomeCalendarTime ) ) ;
        bItIsDLST = bCsItIsHomeDLST2( pHomeTime ) ;
#endif
        CS_COMMENT( "Observe DLST." ) ;
    }
    else  {
        CS_COMMENT( "Do NOT Observe DLST." ) ;
        bItIsDLST = FALSE ;
    }

    TimeData.DLSTTz = CS_SET_DLST( TimeData.DLSTTz, bItIsDLST ) ;

    rResult = rCsUpdateTimeServices( &TimeData, FALSE, bObserveDLST ) ;

    if ( ! CS_SUCCESS( rResult ) )  {
        rResult = RETURN_CODE( 
            CS_STATUS_ERROR, CS_REASON_FAILED_TIME_SERV_INIT ) ;
        rCsMsgPut( REASON( rResult ), "" ) ;
    }
    else  {
        rResult = RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED ) ;
    }

#if defined(SYSCLOCK_TZSET)
    /*\
    |*| confirm CS shared memory and the TZ system environment variables
    |*| coorelate using the tzset() function, therefore, we can simply
    |*| use localtime() for DLST calculation, see bCsItIsHomeDLST.
    |*| note: it is not the purpose of CS to verify the configuration file!
    \*/
    if ( !bCsSysClockTzSetCheck() )  {  /* Lee2 PTR 44 */
        rResult = RETURN_CODE( 
            CS_STATUS_ERROR, CS_REASON_FAILED_TIME_SERV_INIT ) ;
        rCsMsgPut( REASON( rResult ), "" ) ;
    }
#endif

    CS_FREE( (P_VOID) pParString ) ; /* Free allocated memory */
    CS_EXIT( sFuncName, rResult ) ;
    return rResult ;

}

#if defined(SYSCLOCK_TZSET)

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name:  bCsSysClockTzSetCheck - Checks if TZ environment var matches arcs CFG
***************************************************************************
*   Copyright (C) 1997 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*+
*       BOOLEAN
*       bCsSysClockTzSetCheck( void ) 
*
*-  Description:
*       This function is used to check if the time zone in the TZ environment
*       concurs with the time zone in the arcs CFG file.  If a mismatch is allowed,
*       the localtime() function will not calculate time in accordance to the
*       time zone indicated in the arcs CFG file.
*
*-  Return:
*       TRUE if system matches with arcs CFG, else FALSE.
*
*+  Revision History
*       20-Aug-1997 S.Phan - LeeDOT PTR 214, initial code.
*       13-SEP-1997 C.Kuo - Lee2 PTR 44, integrate with CS for CM.
***************************************************************************
#endif

BOOLEAN
bCsSysClockTzSetCheck(
    void
){
    CS_DEF_FUNCNAME( "bCsSysClockTzSetCheck" ) ;
    BOOLEAN bMatch = FALSE ;
    TIME_OFFSETS DLSTTz ;       /* DLST/TZ combination */

    CS_ENTER( sFuncName ) ; 

    /*\
    |*| Get the current DLST/TZ state set by the CFG file
    \*/
    DLSTTz = CS_DLST_TZ ;

    /*\
    |*| Get the global environment variables: daylight, timezone, tzname
    |*| These values are set by TZ in the system file
    \*/
    tzset() ;

    /*\
    |*| Check if timezone/DLST in shared memory and system environment
    |*| variables match
    \*/
    if ( ( ( CS_TIME_ZONE_C( DLSTTz ) * CS_SECONDS_IN_AN_HOUR ) == timezone ) &&
         ( CS_OBSERVE_DLST_AT_HOME && ( daylight > 0 ) )
       )  {
        bMatch = TRUE ;
    }
    CS_COMMENT_BEGIN
        "%s: return: %d, shmem tz,obsv: %d,%d, env tz,obsv: %d,%d" ,
        sFuncName ,
        bMatch ,
        CS_TIME_ZONE_C( DLSTTz ) ,
        CS_OBSERVE_DLST_AT_HOME ,
        ( timezone / CS_SECONDS_IN_AN_HOUR ) ,
        ( daylight > 0 )
    CS_COMMENT_END

    CS_EXIT( sFuncName , CS_RETCODE_SUCCESS ) ;
    return( bMatch ) ;
}  /* end bCsSysClockTzSetCheck */

#endif
