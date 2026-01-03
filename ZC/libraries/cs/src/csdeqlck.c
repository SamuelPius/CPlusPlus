#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsDequeLock - Dequeue (release) lock granted on a resource.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*-  Calling Convention:
*   #include    "cs_lock.h" /* CS Lock definitions */
*
*+  RETCODE
*   rCsDequeLock(
*       LOCK_STATUS *pLockStatus    /* I  -> lock status block */
*   ) ;
*
*-  Description:
*   Dequeues a previously granted lock on a resource.
*
*-  Algorithm:
*   CALL function to dequeue the lock specified by the lock ID member
*       of the user arg (sys$deq).
*   Return ''SERVSTAT_TO_RETCODE(status from ''sys$deq'')''.
*           
*-  Implicit Inputs:
*   None
*
*-  Implicit Outputs:
*       Released lock.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED       - The lock release was successful.
*       CS_STATUS_ERROR:
*           CS_REASON_UNSPECIFIED       - An unknown system error occurred,
*                                         the lock release was not successful.
*-  Messages Generated:
*   None
*+  External Calls Referenced:
*   None
*-  Screens Displayed:
*   None
*-  Database Tables Accessed:
*   None
*-  System Dependencies:
*   VMS - sys$deq
*-  Notes:
*
*+  Revision History:
***************************************************************************
#endif

#include    "cs.h"          /* CS definitions */
#include    "csintrnl.h"    /* CS internal definitions */
#include    "cs_lock.h"     /* CS lock definitions */

#ifdef VMS
#include    <descrip.h>     /* descriptor definitions */
#include    <psldef.h>      /* PSL$ definitions */
#include    <stsdef.h>      /* STS$ definitions */
#endif

#if defined(CS_UNIX_IO) && !defined(WNT)
#include <unistd.h>
#include <errno.h>
#endif

#if defined(WNT)
#include    <windows.h>
#endif

RETCODE
rCsDequeLock(
    LOCK_STATUS *pLockStatus        /* I  -> lock status block */
) {
#if defined(VMS)
    SERVSTAT    Status ;        /* service status */

    Status = sys$deq(           /* dequeue lock request */
        pLockStatus->ulLockId,  /* lkid */
        0,                      /* valblk */
        PSL$C_USER,             /* acmode */
        0                       /* flags */
    ) ;
    return( SERVSTAT_TO_RETCODE(Status) ) ; /* yield appropriate retcode */
#endif  /* VMS */

#if defined(ARCS_POSIX_1)
   
    while (close(pLockStatus->fd) == -1)   {
        if (errno == EINTR)  {          /* if we took a signal */
            continue ;                  /* do the close again */
        }
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    pLockStatus->fd = -1 ;          /* invalidate file descriptor */
    return(CS_RETCODE_SUCCESS) ;    /* success */
    
#endif  /* defined(ARCS_POSIX_1) */

#if defined(WNT)
    SERVSTAT    Status ;

    Status = CloseHandle(pLockStatus->Handle) ;
    pLockStatus->Handle = INVALID_HANDLE_VALUE ;    /* invalidate handle */
    if (!Status)  {
        return(SERVSTAT_TO_RETCODE(GetLastError())) ;
    }
    else  {
        return(CS_RETCODE_SUCCESS) ;
    }

#endif  /* defined(WNT) */
   
}
