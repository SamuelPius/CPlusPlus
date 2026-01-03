#ifdef FILE_PROLOG
**************************************************************************
*- File:  csgutctm.c - Get UTC Time 
**************************************************************************
*  Copyright (c) 1992, 1993 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       Get time function(s)
*
*+  Contents:
*       EXTERNAL CsGetUTCTime - Get UTC Time
*
*+  Revision History:
**************************************************************************
#endif
#include <time.h>
#include "cs.h"

static const COMP_ID CompId = CS ;

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  CsGetUTCTime - Get UTC Time
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*+
*       time_t
*       CsGetUTCTime(
*           void
*       )  ;
*-
*       Macro call:
*           CS_GET_UTC_TIME ;
*
*-  Description:
*       This function delivers the current UTC time.
*
*-  Algorithm:
*       CALL vCsGetTime
*
*       Return the time.
*
*-  Implicit Inputs:
*       UTC time
*
*-  Implicit Outputs:
*       None
*
*-  Return Values:
*       time_t UTC time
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


time_t
CsGetUTCTime(
    void
)  {
    CS_DEF_FUNCNAME("CsGetUTCTime") ;
    RETCODE     rResult ;
    CS_TIME_T   TimeData ;

    CS_ENTER( sFuncName ) ;

    rResult = RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED ) ;

    vCsGetTime(&TimeData);

    CS_EXIT( sFuncName, rResult ) ;

    return CS_UTC_TIME(TimeData);
}

