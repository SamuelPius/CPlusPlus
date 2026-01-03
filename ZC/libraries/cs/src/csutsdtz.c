#ifdef FILE_PROLOG
**************************************************************************
*- File:  csutsdtz.c - Update Time Services DLST Time Zone
**************************************************************************
*  Copyright (c) 1992, 1993 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       Functions to update the Time Services Daylight Savings Time and
*       Time Zone Offset data.
*
*+  Contents:
*       EXTERNAL rCsUpdateTimeServDLSTTz - Update Time Services Time 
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
*-  Name:  rCsUpdateTimeServDLSTTz - Update Time Services Time 
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*       #include    "csintrnl.h"
*+
*       RETCODE
*       rCsUpdateTimeServDLSTTz(
*           TIME_OFFSETS DLSTTz         /* I  Time Zone/DLST data */
*       ) ;
*
*-  Description:
*       This function sets the current Time Services data 
*       in the shared memory data structure.
*
*-  Algorithm:
*       IF Time Services pointer NULL THEN
*
*       SET RETURN_CODE to CS_STATUS_ERROR, CS_REASON_TIME_SERVICES_UNINI).
*
*       ELSE 
*
*           IF Time Services Init NOT Done THEN
*
*               SET RETURN_CODE to (CS_STATUS_ERROR, 
*                   CS_REASON_TIME_SERVICES_UNINI).
*
*
*           ELSE
*
*               CALL rCsEnqueLock.
*
*               SET Time Services DLSTTz to new input value.
*
*               CALL rCsDequeLock.
*
*           ENDIF.
*
*       ENDIF.
*
*-  Implicit Inputs:
*       GpTimeServices - Pointer to the Time Services shared memory.
*
*-  Implicit Outputs:
*       The shared memory Time Services data updated.
*
*-  Return Values:
*       CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR, CS_REASON_NULL_POINTER
*       CS_STATUS_ERROR, CS_REASON_LOCK_ERROR
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       RETURN_CODE
*       rCsEnqueLck
*       rCsDequeLck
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
*   25-Aug-1993         HawkinsJ        Initial creation.
***************************************************************************
#endif

RETCODE
rCsUpdateTimeServDLSTTz(
    TIME_OFFSETS DLSTTz         /* I  Time Zone/DLST data */
) {
    CS_DEF_FUNCNAME("rCsUpdateTimeServDLSTTz") ;
    RETCODE             rResult ;

    CS_ENTER( sFuncName ) ;

    rResult = RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED ) ;

    if ( GpTimeServices == NULL )  {

        rResult = RETURN_CODE( CS_STATUS_ERROR, 
            CS_REASON_TIME_SERVICES_UNINI) ;

    }
    else {

        if ( ! GpTimeServices->bInitDone ) {

            rResult = RETURN_CODE( CS_STATUS_ERROR, 
                CS_REASON_TIME_SERVICES_UNINI) ;

        }
        else  {
#if defined(TS_SM_LOCK)
            rResult = rCsLockTsSharedMemory(CS_LOCK_EXCLUSIVE) ;
            if ( ! CS_SUCCESS( rResult ) )  {

                CS_MSG_BEGIN
                    CS_REASON_LOCK_FAIL, NULL, 
                        "exclusive,rCsUpdateTimeServDLSTTz", rResult
                CS_MSG_END
                rResult = RETURN_CODE( CS_STATUS_ERROR, CS_REASON_LOCK_ERROR) ;

                rCsMsgPut( REASON( rResult ), "%s %s", "Enqueue",
                    "DLSTTzDataUpdate" ) ;

                return rResult ;

            }
#endif

            GpTimeServices->DLSTTz = DLSTTz ;

#if defined(TS_SM_LOCK)
            rResult = rCsUnlockTsSharedMemory() ;
            if ( ! CS_SUCCESS( rResult ) )  {

                rResult = RETURN_CODE( CS_STATUS_ERROR, CS_REASON_LOCK_ERROR) ;

                rCsMsgPut( REASON( rResult ), "%s %s", "Dequeue",
                    "DLSTTzDataUpdate" ) ;

            }
#endif
        }
    }

    CS_EXIT( sFuncName, rResult ) ;

    return rResult ;
}
