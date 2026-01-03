#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rCsEnqueLock - Queue lock request or conversion on a resource.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*-  Calling Convention:
*   #include    "cs_lock.h" /* CS Lock definitions */
*
*+  RETCODE
*   rCsEnqueLock(
*       char    *sName,     /* I  -> resource name */
*       LOCK_STATUS *pLockStatus,   /* O  -> lock status blk */
*       CS_LOCK_MODE LockMode,  /* I  lock mode */
*       LONGWORD    lFlags,     /* I  lock flags */
*       BOOLEAN bBlocking,  /* I  blocking flag */
*       UWORD   uwEventFlg  /* I  event flag */
*   ) ;
*
*-  Description:
*   Queues a lock request or conversion on a resource.  The event 
*   flag is set when the lock or conversion is granted.
*
*-  Algorithm:
*   Set function to call based upon the value of the blocking
*       argument (sys$enq/sys$enqw).
*   IF the convert flag is set in the flags argument THEN
*       Set the resource string descriptor to zero.
*   ELSE
*       Build a fixed string descriptor for the resource name.
*   ENDIF.
*   Assign fixed string descriptor to Enqueue string descriptor.
*   CALL function to queue lock request or conversion on the resource.
*   IF non-blocking call specified THEN
*       Return 'SERVSTAT_TO_RETCODE(status from function)'.
*   ELSE IF a CALL to the macro to check success of function call
*       is successful ($VMS_STATUS_SUCCESS) THEN
*       IF a CALL to the macro to check success of the blocking
*       lock request is success ($VMS_STATUS_SUCCESS) THEN
*       Return 'SERVSTAT_TO_RETCODE(lock status)'.
*       ELSE
*       Return RETURN_CODE(CS_STATUS_ERROR,CS_REASON_LOCKSTAT_BAD).
*       ENDIF.
*   ELSE
*       Return 'SERVSTAT_TO_RETCODE(status from function)'.
*   ENDIF.
*           
*-  Implicit Inputs:
*       pCsCvt->sLockPrefix     - Lock name prefix string.
*
*-  Implicit Outputs:
*       The queued lock request.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED       - The lock request was successfully
*                                         queued.
*       CS_STATUS_ERROR:
*           CS_REASON_UNSPECIFIED       - An unknown system error occurred,
*                                         the lock request was not successful.
*           CS_REASON_LOCKSTAT_BAD      - The lock status of the completed
*                                         lock request was bad.
*-  Messages Generated:
*   None
*+  External Calls Referenced:
*   None
*-  Screens Displayed:
*   None
*-  Database Tables Accessed:
*   None
*-  System Dependencies:
*   VMS - sys$enq/sys$enqw
*-  Notes:
*
*+  Revision History:
*       17-Nov-1996     S. Freyder      Add support for lock prefix string.
***************************************************************************
#endif

#include    <string.h>

#include    "cs.h"          /* CS definitions */
#include    "csintrnl.h"        /* CS internal definitions */

#if defined(WNT)
#include <windows.h>
#endif

#ifdef VMS
#include    <descrip.h>     /* descriptor definitions */
#include    <lckdef.h>      /* LCK$ definitions */
#include    <psldef.h>      /* PSL$ definitions */
#include    <stsdef.h>      /* STS$ definitions */
#endif

#if defined(ARCS_POSIX_1)
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#endif

extern CS_CVT *pCsCvt ;

RETCODE
rCsEnqueLock(
    char    *sName,         /* I  -> resource name */
    LOCK_STATUS *pLockStatus,       /* IO -> lock status blk */
    CS_LOCK_MODE LockMode,      /* I  lock mode */
    LONGWORD    lFlags,         /* I  lock flags */
    BOOLEAN bBlocking,      /* I  blocking flag */
    UWORD   uwEventFlg      /* I  event flag */
) {
    char    sLockName[128] ;

    if ((lFlags & CS_LOCK_CONVERT) == 0)   {    /* if this is a new lock */
        strcpy(sLockName,pCsCvt->sLockPrefix) ; /* lock prefix string */
        strcat(sLockName,sName) ;       /* append callers resource name */
        sName = sLockName ;
    }

    {

#ifdef VMS
   SERVSTAT Status ;        /* service status */

    int (*lLockFunc)() ;    /* -> lock function */
    struct dsc$descriptor *pResDesc ;   /* -> resource name descriptor */
    struct dsc$descriptor NameDesc ;    /* resource name descriptor */

    lLockFunc = ( bBlocking ? sys$enqw : sys$enq ) ;    /* assign lock funct */

    if ( (lFlags&CS_LOCK_CONVERT) != 0 ) {  /* if convert */
    pResDesc = 0 ;          /* set resource name to zero */
    }
    else {
    NameDesc.dsc$a_pointer = sName ;    /* set pointer */
    NameDesc.dsc$b_dtype = DSC$K_DTYPE_T ;  /* text */
        NameDesc.dsc$b_class = DSC$K_CLASS_S ;  /* static */
    NameDesc.dsc$w_length = strlen(NameDesc.dsc$a_pointer) ; /* length */
    pResDesc = &NameDesc ;      /* assign resource name */
    }

    Status = (SERVSTAT) (*lLockFunc)(      /* queue lock request */
    uwEventFlg,         /* efn */
    LockMode,           /* lkmode */
    pLockStatus,            /* lksb */
    lFlags,             /* flags */
    pResDesc,           /* resnam */
    0,              /* parid */
    0,              /* astadr */
    0,              /* astprm */
    0,              /* blkast */
    PSL$C_USER,         /* acmode */
    0               /* nullarg */
    ) ;

    if ( !bBlocking ) {         /* if non-blocking */
        return( SERVSTAT_TO_RETCODE(Status) ) ; /* yield appropriate status */
    }
    else if ( $VMS_STATUS_SUCCESS(Status) ) {   /* else if blocking success */
        if ( $VMS_STATUS_SUCCESS(pLockStatus->uwStatus) ) { /* if good lock stat */
            return( SERVSTAT_TO_RETCODE(pLockStatus->uwStatus) ) ; /* yield stat */
        }
        else {              /* else bad lock status */
            return( RETURN_CODE( CS_STATUS_ERROR,   /* ret error status */
                CS_REASON_LOCKSTAT_BAD ) ) ;
        }
    }
    else {              /* else blocking failure */
        return( SERVSTAT_TO_RETCODE(Status) ) ; /* yield appropriate status */
    }
    
#else
    
    // unused paramters
    (void)bBlocking;
    (void)uwEventFlg;

#endif

#if defined(ARCS_POSIX_1)
    SERVSTAT Status ;
    int LockCmd ;
#if defined(ARCS_POSIX_1_LOCKRETRY)
    int iLockAttempts = ARCS_POSIX_1_LOCKRETRY ;
#endif

    if ((lFlags & CS_LOCK_CONVERT) == 0)   {    /* if this is a new lock */
        while ((pLockStatus->fd = open(sName,O_RDWR|O_CREAT,
            S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP)) == -1)  {
            if (errno == EINTR)  {      /* interrupted system call */
                continue ;
            }
            return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_LOCKSTAT_BAD)) ;
        }
        vCsSetFileInheritance(pLockStatus->fd,FALSE) ;
    }
    if ((lFlags & CS_LOCK_NOQUEUE) != 0)   {     /* if non-blocking request */
        LockCmd = F_SETLK ;             /* use non-blocking lock setting */
    }
    else   {
        LockCmd = F_SETLKW ;            /* otherwise blocking */
    }
lock_again: ;
    memset(&pLockStatus->LockInfo,0,sizeof pLockStatus->LockInfo) ;

    switch (LockMode)   {              /* dispatch based on lock mode */
     case CS_LOCK_EXCLUSIVE:
     case CS_LOCK_PROTECTED_WRITE:
     case CS_LOCK_CONCURRENT_WRITE:   {
        pLockStatus->LockInfo.l_type = F_WRLCK ;  /* write lock */
        break ;
     }
     case CS_LOCK_PROTECTED_READ:
     case CS_LOCK_CONCURRENT_READ: {
        pLockStatus->LockInfo.l_type = F_RDLCK ;  /* read lock */
        break ;
     }
     case CS_LOCK_NULL:   {
        pLockStatus->LockInfo.l_type = F_UNLCK ;  /* unlock */
        break ;
     }
     default:   {                       /* invalid function */
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_UNSPECIFIED)) ;
     }
    }
/*
 * make the lock apply to the first byte of the file.  in the current
 * implementation it makes no difference what byte we lock - and we should
 * worry about whether the file has at least one byte because some systems
 * may not allow locking a byte range that does not yet exist in the file.
 */
    pLockStatus->LockInfo.l_whence = SEEK_SET ;  /* from start of file */
    pLockStatus->LockInfo.l_start = 0L ;         /* offset 0 */
    pLockStatus->LockInfo.l_len = 1L ;           /* length 1 */
    while (fcntl(pLockStatus->fd,LockCmd,&pLockStatus->LockInfo) == -1)   {
        if (errno == EINTR)  {                  /* if we got a signal */
            goto lock_again ;
        }
        Status = errno ;
        if ((lFlags & CS_LOCK_CONVERT) == 0)  { /* if not converting */
            while (close(pLockStatus->fd) == -1)  { /* if close failed */
                if (errno == EINTR)  {      /* if we took a signal */
                    continue ;              /* try again */
                }
            }
            pLockStatus->fd = -1 ;          /* invalidate the lock status */
        }
        switch (Status)  {
            case EAGAIN:  {
                return(RETURN_CODE(CS_STATUS_WARNING,CS_REASON_NOT_QUEUED)) ;
            }
#if defined(ARCS_POSIX_1_LOCKRETRY)
case EINVAL:  {
            if (iLockAttempts-- > 0)  {
                delay(10) ;
                goto lock_again ;
            }
CS_LPRINTF("Lock failure LKSB @ %p, fd = %d\n",pLockStatus,pLockStatus->fd) ;
/* fall through. */
#if defined __has_attribute
#  if __has_attribute(fallthrough)
__attribute__ ((fallthrough));
#  endif
#endif
}
#endif
            default:  {
                return(SERVSTAT_TO_RETCODE(Status)) ;
            }
        }
    }
    return(CS_RETCODE_SUCCESS) ;
    
#endif  /* defined(ARCS_POSIX_1) */

#if defined(WNT)
    DWORD       LockFlags ;
    OVERLAPPED  LockParms ;

    if ((lFlags & CS_LOCK_CONVERT) == 0)   {     /* if this is a new lock */
        if ((pLockStatus->Handle = CreateFile(
            sName,                  // address of name of the file 
            GENERIC_READ,           // access mode 
            FILE_SHARE_READ,        // share mode 
            NULL,                   // address of security descriptor 
            OPEN_ALWAYS,            // how to create 
            0,                      // file attributes 
            (HANDLE)0               // handle of file to copy attributes from
            )) == INVALID_HANDLE_VALUE)  {
            fprintf(stderr,"ENQLCK: CreateFile error %lu\n",GetLastError()) ;
            return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_LOCKSTAT_BAD)) ;
        }
    }
    LockFlags = 0 ;                         /* assume no flags */
    memset(&LockParms,0,sizeof LockParms) ; /* zero out lock params */
    if ((lFlags & CS_LOCK_NOQUEUE) != 0)   {    /* if non-blocking request */
        LockFlags |= LOCKFILE_FAIL_IMMEDIATELY  ;  /* set appropriate flag */
    }
    switch (LockMode)   {                   /* dispatch based on lock mode */
     case CS_LOCK_EXCLUSIVE:
     case CS_LOCK_PROTECTED_WRITE:
     case CS_LOCK_CONCURRENT_WRITE:   {
        LockFlags |= LOCKFILE_EXCLUSIVE_LOCK ;
        break ;
     }
     case CS_LOCK_PROTECTED_READ:
     case CS_LOCK_CONCURRENT_READ: {
        break ;
     }
     case CS_LOCK_NULL:   {
        if ((lFlags & CS_LOCK_CONVERT) != 0)  {     /* if converting */
            if (!UnlockFile(pLockStatus->Handle,0,0,1,0))  {
                return(SERVSTAT_TO_RETCODE(GetLastError())) ;
            }
        }
     }
     /* fall through */
#if defined __has_attribute
#  if __has_attribute(fallthrough)
     __attribute__ ((fallthrough));
#  endif
#endif
     case _CS_LOCK_NONE:  {
        return(CS_RETCODE_SUCCESS) ;
     }
     default:   {                       /* invalid function */
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_UNSPECIFIED)) ;
     }
    }
    if (!LockFileEx(
        pLockStatus->Handle,
        LockFlags,
        0,
        1,0,                        // low, high count of bytes to lock
        &LockParms))  {
        CloseHandle(pLockStatus->Handle) ;  /* close it */
        if (GetLastError() == ERROR_LOCK_VIOLATION)  {
            return(RETURN_CODE(CS_STATUS_WARNING,CS_REASON_NOT_QUEUED)) ;
        }
        return(SERVSTAT_TO_RETCODE(GetLastError())) ;
    }
    return(CS_RETCODE_SUCCESS) ;
    
#endif  /* defined(WNT) */
    }   /* end of local block */
}
