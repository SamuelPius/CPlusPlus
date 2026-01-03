#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsCancelTimer - Cancel a pending timer, or all timers.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       RETCODE
*       rCsCancelTimer(
*           ULONGWORD   ulTimerId               /* I  - timer id to cancel */
*       ) ;
*
*-  Description:
*       Cancels the specified timer, or if the timer id is zero, all timers
*       for the issuing task.
*
*-  Algorithm:
*       NOS:
*           CALL ''wNOSCancelTimer'' WITH the specified timer ID.
*           RETURN ''RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)''.
*       VMS:
*           CALL ''SYS$CANTIM'' WITH the specified timer ID and an access
*               mode of zero.
*           RETURN ''RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)''.
*
*-  Implicit Inputs:
*-  Implicit Outputs:
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED       - the timer(s) were cancelled.
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*       NOS - wNOSCancelTimer
*       VMS - SYS$CANTIM
*-  Notes:
*+  Revision History:
***************************************************************************
#endif

#include    "cs.h"                          /* CS definitions */
#include    "csintrnl.h"                    /* CS internal definitions */
#ifdef VMS
#include    <psldef.h>
#endif

RETCODE
rCsCancelTimer(
    ULONGWORD   ulTimerId                       /* I  - timer id to cancel */
){

#ifdef NOS
    wNOSCancelTimer(ulTimerId) ;                /* NOS cancel timer */
#endif

#ifdef VMS
    sys$cantim(ulTimerId,PSL$C_USER) ;          /* VMS cancel timer */
#endif

#if defined(CS_UNIX_IO)
    return(rCsUnixCancelTimer(ulTimerId)) ;
#else
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)) ;
#endif
}
