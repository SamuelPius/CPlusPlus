#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsClearEvent - Clear an event.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rCsClearEvent(
*           UWORD       uwEvent             /* I  - event to clear */
*       ) ;
*
*-  Description:
*       Clears the flag corresponding to the specified event.
*
*-  Algorithm:
*       NOS/CS_UNIX_IO:
*           CALL ''wNOSClearFlag'' WITH the specified event.
*           RETURN ''SERVSTAT_TO_RETCODE(status from ''wNOSClearFlag'')''.
*       VMS:
*           CALL ''SYS$CLREF'' WITH the specified event.
*           RETURN ''SERVSTAT_TO_RETCODE(status from ''SYS$CLREF'')''.
*-  Implicit Inputs:
*-  Implicit Outputs:
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED       - the specified event was successfully
*                                         cleared, and was previously clear.
*           CS_REASON_WAS_SET           - the specified event was successfully
*                                         cleared, and was previously set.
*       CS_STATUS_ERROR:
*           CS_REASON_INVALID_EVENT     - the specified event number was 
*
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       NOS/CS_UNIX_IO - wNOSClearEvent
*       VMS - SYS$CLREF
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

#if defined(WNT)

void
vCsNTCreateSemaphore(
    int     iEfIndex                            /* event index */
){
    HANDLE  hSem ;

    if ((hSem=CreateSemaphore(NULL,0,1,NULL)) == NULL)  {
        fprintf(stderr,"CreateSemaphore error = %08lX\n",GetLastError());
        exit(10) ;
    }
    pCsCvt->hEfSemHandle[iEfIndex] = hSem ;     /* store new handle */
}

#endif  /* WNT */


RETCODE
rCsClearEvent(
    UWORD       uwEvent                         /* I  - event to clear */
){
#if defined(NOS)
    return(SERVSTAT_TO_RETCODE(wNOSClearFlag(uwEvent))) ;   /* clear the flag */
#endif

#ifdef VMS
    return(SERVSTAT_TO_RETCODE(sys$clref(uwEvent))) ;   /* clear the flag */
#endif

#if defined(CS_UNIX_IO) && !defined(WNT)
    UWORD uwReason ;
    
    uwReason = (__CS_EVENT_ISSET(pCsCvt->EventFlags,uwEvent) ?
        CS_REASON_EVENT_WAS_SET :
        CS_REASON_EVENT_WAS_CLEAR ) ;         /* get return state information */
    __CS_EVENT_CLR(pCsCvt->EventFlags,uwEvent) ;
    return(RETURN_CODE(CS_STATUS_SUCCESS,uwReason)) ;
#endif

#if defined(WNT)
    SERVSTAT Status ;
    int iEfIndex ;

    iEfIndex = uwEvent
#if CS_MIN_EVENT_NUMBER != 0
        -CS_MIN_EVENT_NUMBER
#endif
        ;
    if (pCsCvt->hEfSemHandle[iEfIndex] == 0)  {
        vCsNTCreateSemaphore(iEfIndex) ;    /* create it */
    }

    Status = WaitForSingleObject(
        pCsCvt->hEfSemHandle[iEfIndex],     /* handle */
        0                                   /* timeout (immediate) */
        ) ;
    if (Status == WAIT_OBJECT_0)  {         /* the semaphore was signalled */
        return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_EVENT_WAS_SET)) ;
    }
    else if (Status == WAIT_TIMEOUT)  {     /* semaphore not signalled */
        return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_EVENT_WAS_CLEAR)) ;
    }
    else  {                                 /* something unexpected */
        fprintf(stderr,"Unexpected error %08lX in rCsClearEvent\n",
            GetLastError()) ;
        exit(10) ;
    }
#endif
}
