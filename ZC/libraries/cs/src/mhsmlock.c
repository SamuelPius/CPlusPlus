/* MHSMLOCK.C - MH shared memory locking primitives. */

#include "cs.h"
#include "csintrnl.h"

#if defined(ARCS_POSIX_1)
#include <errno.h>
#endif

/*
 * these primitives are used to synchronize access to the message handler
 * shared memory area.  they can NOT be used in signal handler context.
 */
extern CS_CVT *pCsCvt ;
extern FILE *GpfArcsLog ;

RETCODE
rMhLockMhSharedMemory(
    void
) {
    RETCODE rc ;

    rc = rCsEnqueLock(NULL,&pCsCvt->MhSharedMemoryLock,
        CS_LOCK_EXCLUSIVE,CS_LOCK_CONVERT,TRUE,0) ;
    if (!CS_SUCCESS(rc))  {
        fprintf(GpfArcsLog,
        "***Task %s MH lock failure status %u reason %u errno %d - EXITING!\n",
        pCsCvt->sTaskId,STATUS(rc),REASON(rc),errno) ;
        exit(18) ;
    }
    return(rc) ;
}

RETCODE
rMhUnlockMhSharedMemory(
    void
) {
/*
 * this routine releases the currently held MH shared memory lock.  it is
 * imperative that the memory lock is held by the caller when this routine
 * is entered.
 */
    RETCODE rc ;

    rc = rCsEnqueLock(NULL,&pCsCvt->MhSharedMemoryLock,
        CS_LOCK_NULL,CS_LOCK_CONVERT,TRUE,0) ;
    if (!CS_SUCCESS(rc))  {
        fprintf(GpfArcsLog,
        "*** Task %s MH unlock failure status %u reason %u errno %d - EXITING!\n",
        pCsCvt->sTaskId,STATUS(rc),REASON(rc),errno) ;
        exit(18) ;
    }
    return(rc) ;
}

RETCODE
rMhSharedMemoryLockOpen(
    void
) {
/*
 * this function is called during CSINIT processing to establish the locking
 * mechanism for the message handler shared memory.  this function is defined
 * only for those environments where locking is necessary.
 */
    return(rCsEnqueLock(pCsCvt->sMhSharedMemoryName,
        &pCsCvt->MhSharedMemoryLock,CS_LOCK_NULL,0,TRUE,0)) ;
}
