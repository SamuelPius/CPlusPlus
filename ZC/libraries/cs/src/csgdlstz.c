#ifdef FILE_PROLOG
**************************************************************************
*- File:  csgdlstz.c - Get Dayligt Savings, Time Zone
**************************************************************************
*  Copyright (c) 1992, 1993 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       CS Time Status function(s).
*
*+  Contents:
*       EXTERNAL CsGetDLSTTz - Get Daylight Savings/Time Zone embedded data
*
*+  Revision History:
**************************************************************************
#endif
#include "cs.h"
#include "csintrnl.h"

extern CS_TIME_SERVICES *GpTimeServices ; 
extern CS_CVT *pCsCvt ;

static const COMP_ID CompId = CS ;

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  CsGetDLSTTz - Get Daylight Savings/Time Zone embedded data
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*+
*       TIME_OFFSETS
*       CsGetDLSTTz(
*           void
*       )  ;
*-
*       Macro call:
*           CS_DLST_TZ ;
*
*-  Description:
*       This function delivers the current DLST/Time Zone status in
*       CS Time Services shared memory.
*
*-  Algorithm:
*
*     TS_SM_LOCK:
*       CALL rCsLockTsSharedMemory to take out a protected read lock on the
*           TS shared memory area.
*
*       IF failed lock return invalid DLST.
*     end TS_SM_LOCK
*
*       IF the pointer to Time Services data is null OR the Time Services
*           has not been initialized THEN
*           return invalid DLST.
*       ENDIF.
*
*     TS_SM_LOCK:
*       CALL rCsUnlockTsSharedMemory to unlock the TS shared memory area.
*
*       Return the Time Services DLST/Time Zone data.
*
*-  Implicit Inputs:
*       CS Time Services shared memory.
*
*-  Implicit Outputs:
*       The DLST/Time Zone data.
*
*-  Return Values:
*       The DLST/Time Zone data.
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       rCsLockTsSharedMemory
*       rCsUnlockTsSharedMemory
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


TIME_OFFSETS
CsGetDLSTTz(
    void
)  {
    CS_DEF_FUNCNAME("CsGetDLSTTz") ;
    TIME_OFFSETS Temp ;
#if defined(TS_SM_LOCK)
    RETCODE      rResult ;
#endif

    CS_ENTER( sFuncName ) ;

#if defined(TS_SM_LOCK)
    rResult = rCsLockTsSharedMemory(CS_LOCK_PROTECTED_READ) ;
    if ( ! CS_SUCCESS( rResult ) )  {

        CS_MSG_BEGIN
            CS_REASON_LOCK_FAIL, NULL, "read,CsGetDLSTTz", rResult
        CS_MSG_END

        return ((TIME_OFFSETS) CS_INVALID_DLST_MASK ) ;

    }
#endif

    if ( (GpTimeServices == NULL) || ( ! GpTimeServices->bInitDone ) )  {

#if defined(TS_SM_LOCK)
        rCsUnlockTsSharedMemory() ;
        CS_EXIT( sFuncName, rResult ) ;
#else
        CS_EXIT( sFuncName,CS_RETCODE_SUCCESS ) ;
#endif
        return ((TIME_OFFSETS) CS_INVALID_DLST_MASK ) ;

    }
    Temp = GpTimeServices->DLSTTz ;
#if defined(TS_SM_LOCK)
    rCsUnlockTsSharedMemory() ;
    CS_EXIT( sFuncName, rResult ) ;
#else
    CS_EXIT( sFuncName,CS_RETCODE_SUCCESS ) ;
#endif

    return Temp ;
}

