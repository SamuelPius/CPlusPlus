#ifdef FILE_PROLOG
**************************************************************************
*- File:  csobdlst.c - Observe DLST
**************************************************************************
*  Copyright (c) 1992, 1993 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       CS DLST function(s)
*
*+  Contents:
*       EXTERNAL bCsObserveDLSTAtHome - Observe Daylight Savings Time ?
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
*-  Name:  bCsObserveDLSTAtHome - Observe Daylight Savings Time ?
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*+
*       BOOLEAN
*       bCsObserveDLSTAtHome(
*           void
*       )  ;
*-
*       Macro call:
*           CS_OBSERVE_DLST_AT_HOME ;
*
*-  Description:
*       This function delivers a Boolean value that declares whether
*       the Home location is to observe DLST or not.
*
*-  Algorithm:
*
* For NOn-NOS CPUs
*       CALL rCsEnqueLock to do a protected read from shared memory.
*
*       IF failed lock return invalid DLST.
* End Non-NOS CPUss
*
*       IF the pointer to Time Services data is null OR the Time Services
*           has not been initialized THEN
*           return TRUE 
*       ENDIF.
*
* For Non-NOS CPUs
*       CALL rCsDequeLock to dequeue the lock.
*
*       Return the Time Services Observe DLST At Home data.
*
*-  Implicit Inputs:
*       CS Time Services shared memory.
*
*-  Implicit Outputs:
*       None
*
*-  Return Values:
*       Observe DLST state
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       rCsEnqueLock
*       rCsDequeLock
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

BOOLEAN 
bCsObserveDLSTAtHome(
    void
)  {
    CS_DEF_FUNCNAME("bCsObserveDLSTAtHome") ;
    BOOLEAN     bTemp ;
#if defined(TS_SM_LOCK)
    RETCODE     rResult ;
#endif

    CS_ENTER( sFuncName ) ;

#if defined(TS_SM_LOCK)
    rResult = rCsLockTsSharedMemory(CS_LOCK_PROTECTED_READ) ;
    if ( ! CS_SUCCESS( rResult ) )  {

        CS_MSG_BEGIN
            CS_REASON_LOCK_FAIL, NULL, "read,bCsObserveDLSTAtHome", rResult
        CS_MSG_END

        return (TRUE) ;

    }
#endif

    if ( (GpTimeServices == NULL) || ( ! GpTimeServices->bInitDone ) )  {

#if defined(TS_SM_LOCK)
        rCsUnlockTsSharedMemory() ;
#endif
        CS_EXIT( sFuncName,CS_RETCODE_SUCCESS ) ;
        return (TRUE) ;

    }

    if ( GpTimeServices->bObserveDLSTAtHome )  {
        bTemp = TRUE ;
        CS_COMMENT("Observe DLST at Home.");
    }
    else  {
        bTemp = FALSE ;
        CS_COMMENT("Do not observe DLST at Home.");
    }
#if defined(TS_SM_LOCK)
    rCsUnlockTsSharedMemory() ;
#endif
    CS_EXIT( sFuncName,CS_RETCODE_SUCCESS ) ;
    return bTemp ;
}

