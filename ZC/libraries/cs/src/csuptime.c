#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  rCsUpdateTimeServices - Update Time Services Time 
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*       #include    "csintrnl.h"
*+
*       RETCODE
*       rCsUpdateTimeServices(
*           CS_TIME_T *pTimeData,        /* I  -> to time data */
*           BOOLEAN bUpdateTime,        /* I  True=update time */
*           BOOLEAN bObserveHomeDLST        /* I  True=observe */
*       ) ;
*
*-  Description:
*       This function sets the current Time Services time data 
*       in the shared memory data structure.
*
*       If the argument bUpdateTime is FALSE then only the shared
*       memory will be updated. The System Clock will not be changed.
*
*       Added: "ObserveHomeDLST" to arg list.
*
*-  Algorithm:
*       IF the pointer to the Time data is
*           NULL THEN
*
*           SET the return code to NULL POINTER error.
*
*       ELSE
*
*           CALL rCsEnqueLck to lock the TimeServices memory for
*               exclusive use while being updated.
*
*           SET the shared DLST/TimeZone variable to the 
*               to the value of the passed in by the caller.
*
*           SET the shared ObserveHomeDLST to the value passed by
*               by the caller.
*
*           SET the Init Done variable of Time Services to TRUE ;
*
*           CALL rCsDequeLck to unlock the TimeServices memory for
*               exclusive use while being updated.
*
*           IF the System Clock is to be updated THEN
*               CALL rCsSetSystemTimeClock to update the System Clock.
*           ENDIF.
*
*           Set the return code to success.
*
*       ENDIF.
*
*       Return the return code.
*
*-  Implicit Inputs:
*       GpTimeServices - Pointer to the Time Services shared memory.
*       pTimeData - Pointer to time update data
*
*-  Implicit Outputs:
*       The shared memory Time Services data updated.
*       The System Clock updated.
*
*-  Return Values:
*       CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR, CS_REASON_TIME_SERVICES_UNINI
*       CS_STATUS_ERROR, CS_REASON_NULL_POINTER
*       CS_STATUS_ERROR, CS_REASON_LOCK_ERROR
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       RETURN_CODE
*       rCsSetSystemTimeClock 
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
***************************************************************************
#endif

#include "cs.h"
#include "csintrnl.h"

extern CS_TIME_SERVICES *GpTimeServices ; 
extern CS_CVT *pCsCvt ;

static const COMP_ID CompId = CS ;

RETCODE
rCsUpdateTimeServices(
    CS_TIME_T *pTimeData,        /* I  -> to time data */
    BOOLEAN bUpdateTime,        /* I  True=update time */
    BOOLEAN bObserveHomeDLST        /* I  True=observe */
) {
    CS_DEF_FUNCNAME("rCsUpdateTimeServices") ;
    RETCODE                 rResult ;

    CS_ENTER( sFuncName ) ;

    if ( pTimeData == NULL )  {

        rResult = RETURN_CODE( CS_STATUS_ERROR, 
            CS_REASON_NULL_POINTER ) ;

    }
    else  {
        if ( GpTimeServices == NULL )  {

            rResult = RETURN_CODE( CS_STATUS_ERROR, 
                CS_REASON_TIME_SERVICES_UNINI) ;

        }
        else {
#if defined(TS_SM_LOCK)
            rResult = rCsLockTsSharedMemory(CS_LOCK_EXCLUSIVE) ;
            if ( ! CS_SUCCESS( rResult ) )  {

                CS_MSG_BEGIN
                    CS_REASON_LOCK_FAIL, NULL, 
                        "exclusive,rCsUpdateTimeServices", rResult
                CS_MSG_END

                rResult = RETURN_CODE( CS_STATUS_ERROR, CS_REASON_LOCK_ERROR) ;

                rCsMsgPut( REASON( rResult ), "%s %s", "Enqueue",
                    "TimeDataUpdate" ) ;

                return rResult ;

            }
#endif

            GpTimeServices->DLSTTz = pTimeData->DLSTTz ;
            GpTimeServices->bInitDone = TRUE ;
            GpTimeServices->bObserveDLSTAtHome = bObserveHomeDLST ;

#if defined(TS_SM_LOCK)
            rResult = rCsUnlockTsSharedMemory() ;

            if ( ! CS_SUCCESS( rResult ) )  {

                rResult = RETURN_CODE( CS_STATUS_ERROR, CS_REASON_LOCK_ERROR) ;

                rCsMsgPut( REASON( rResult ), "%s %s", "Dequeue",
                    "TimeDataUpdate" ) ;

            }
#endif
            if ( bUpdateTime )  {
                rResult = rCsSetSystemTimeClock( pTimeData ) ;
            }
            else  {

                rResult = RETURN_CODE( CS_STATUS_SUCCESS,
                        CS_REASON_UNSPECIFIED ) ;

            }
        }
    }

    CS_EXIT( sFuncName, rResult ) ;

    return rResult ;
}
