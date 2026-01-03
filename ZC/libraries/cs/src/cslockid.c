#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  ulCsReturnLockId - Return Lock ID portion of a lock status blk.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*-  Calling Convention:
*   #include    "cs_lock.h" /* CS Lock definitions */
*
*+  ULONGWORD
*   ulCsReturnLockId(
*       LOCK_STATUS *pLockStatus    /* I  -> lock status blk */
*   ) ;
*
*   Macro Interface:
*   ULONGWORD CS_LOCKID( LOCK_STATUS *pLockStatus ) ;
*
*-  Description:
*   Returns the Lock ID portion of a lock status block passed to
*   this function.  The purpose of this function is to hide the
*   specifics about lock status blocks from users.
*
*-  Algorithm:
*   Return the Lock ID portion of the lock status block.
*
*-  Implicit Inputs:
*   None
*-  Implicit Outputs:
*   None
*-  Return Values:
*   ULONGWORD:
*       The Lock ID portion of the lock status block.
*-  Messages Generated:
*   None
*+  External Calls Referenced:
*   None
*-  Screens Displayed:
*   None
*-  Database Tables Accessed:
*   None
*-  System Dependencies:
*   VMS - lock status block structure definition.
*-  Notes:
*
*+  Revision History:
***************************************************************************
#endif

#include    "cs.h"          /* CS definitions */
#include    "csintrnl.h"        /* CS internal definitions */
#include    "cs_lock.h"     /* CS lock definitions */

ULONGWORD
ulCsReturnLockId(
    LOCK_STATUS *pLockStatus        /* I  -> lock status blk */
) {

#if defined(VMS)
    return( pLockStatus->ulLockId ) ;   /* return lock id of lock status blk */
#endif  /* defined(VMS) */

#if defined(ARCS_POSIX_1)
   return(pLockStatus->fd) ;            /* yield file descriptor */
#endif /* defined(ARCS_POSIX_1) */

#if defined(WNT)
    return((ULONGWORD)pLockStatus->Handle) ;
#endif  /* defined(WNT) */

}
