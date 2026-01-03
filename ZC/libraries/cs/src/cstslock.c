/* CSTSLOCK.C - CS Time Services shared memory locking primitives. */

#include "cs.h"
#include "csintrnl.h"
/*
 * these primitives are used to synchronize access to the time services
 * shared memory area.
 */
extern CS_CVT *pCsCvt ;

RETCODE
rCsLockTsSharedMemory(
    int iLockMode
){
/*
 * this routine is called to place a lock on the time services shared
 * memory.  the lock mode is either CS_LOCK_EXCLUSIVE, or
 * CS_LOCK_PROTECTED_READ.
 */
    return(rCsEnqueLock(NULL,&pCsCvt->TsSharedMemoryLock,
        iLockMode,CS_LOCK_CONVERT,TRUE,0)) ;
}

RETCODE
rCsUnlockTsSharedMemory(
    void
) {
/*
 * this routine releases the currently held MH shared memory lock.  it is
 * imperative that the memory lock is held by the caller when this routine
 * is entered.
 */
    return(rCsEnqueLock(NULL,&pCsCvt->TsSharedMemoryLock,
        CS_LOCK_NULL,CS_LOCK_CONVERT,TRUE,0)) ;
}

RETCODE
rCsTsSharedMemoryLockOpen(
    void
) {
/*
 * this function is called during CSINIT processing to establish the locking
 * mechanism for the time services shared memory.  this function is required
 * only for those environments where locking is necessary.  the time services
 * shared memory resource name is a function of the MH shared memory name.
 */
    char    sTsShmemLockName[256] ;

    sprintf(sTsShmemLockName,"%s_TSSM",pCsCvt->sMhSharedMemoryName) ;
    return(rCsEnqueLock(sTsShmemLockName,
        &pCsCvt->TsSharedMemoryLock,CS_LOCK_NULL,0,TRUE,0)) ;
}
