#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsSetEvent - Set an event.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rCsSetEvent(
*           UWORD       uwEvent                 /* I  - event to set */
*       ) ;
*
*-  Description:
*       Sets the specified event, and returns its previous state.
*
*-  Algorithm:
*       NOS:
*           CALL ''wNOSSetFlag'' WITH the specified event number.
*           RETURN ''SERVSTAT_TO_RETCODE(status from ''wNOSSetFlag'')''.
*       VMS:
*           CALL ''SYS$SETEF'' WITH the specified event number.
*           RETURN ''SERVSTAT_TO_RETCODE(status from ''SYS$SETEF'')''.
*-  Implicit Inputs:
*-  Implicit Outputs:
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED       - the specified event was successfully
*                                         set, and was previously clear.
*           CS_REASON_WAS_SET           - the specified event was successfully
*                                         set, and was previously set.
*       CS_STATUS_ERROR:
*           CS_REASON_INVALID_EVENT     - the specified event number was 
*                                         invalid.
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       NOS - wNOSSetFlag
*       VMS - SYS$SETEF
*-  Notes:
*+  Revision History:
***************************************************************************
#endif

#include    "cs.h"                              /* CS definitions */
#include    "csintrnl.h"                        /* CS internal definitions */
#ifdef VMS
#include    <ssdef.h>                           /* system service errors */
#endif

#if defined(WNT)
#include    <windows.h>
#endif

#if defined(CS_UNIX_IO)
extern CS_CVT *pCsCvt ;
#endif

RETCODE
rCsSetEvent(
    UWORD       uwEvent                         /* I  - event to set */
){

#if defined(NOS)
    return(SERVSTAT_TO_RETCODE(
        wNOSSetFlag(uwEvent))) ;                /* set the flag */
#endif

#ifdef VMS
    return(SERVSTAT_TO_RETCODE(
        sys$setef(uwEvent))) ;                  /* set the flag */
#endif
   
#if defined(CS_UNIX_IO) && !defined(WNT)
    UWORD uwReason ;
    
    uwReason = (__CS_EVENT_ISSET(pCsCvt->EventFlags,uwEvent) ?
        CS_REASON_EVENT_WAS_SET :
        CS_REASON_EVENT_WAS_CLEAR ) ;         /* get return state information */
    __CS_EVENT_SET(pCsCvt->EventFlags,uwEvent) ;
    return(RETURN_CODE(CS_STATUS_SUCCESS,uwReason)) ;
#endif

#if defined(WNT)
    extern void vCsNTCreateSemaphore(int) ; /* in CSCLREVT.C */
    int iEfIndex ;

    iEfIndex = uwEvent
#if CS_MIN_EVENT_NUMBER != 0
        -CS_MIN_EVENT_NUMBER
#endif
        ;
    if (pCsCvt->hEfSemHandle[iEfIndex] == 0)  {
        vCsNTCreateSemaphore(iEfIndex) ;    /* create it */
    }
    if (ReleaseSemaphore(
        pCsCvt->hEfSemHandle[iEfIndex],     /* semaphore handle */
        1,                                  /* count to add */
        NULL                                /* -> previous count */
        ))  {
        return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_EVENT_WAS_CLEAR)) ;
    }
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_EVENT_WAS_SET)) ;

#endif
    
}
