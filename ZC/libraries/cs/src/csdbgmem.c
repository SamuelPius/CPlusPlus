#include "cs.h"
#include "csintrnl.h"
#include "csdbgmem.h"

#include <string.h>

extern CS_CVT *pCsCvt ;

#define DEBUGMEM_BYTES_AVAIL(_hp) (_hp->ulSize-_hp->ulUsed-sizeof (*_hp))
#define DEBUGVAR_OVERHEAD (1+sizeof (DEBUGVAR_T))

static DEBUGVAR_T CsDebugDummyVar = 0 ;

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rCsDebugMemLockOpen - Open debug shared memory lock.
**************************************************************************
*
*-  Description:
*       Given a task name, open the associated debug shared memory lock
*       and return a lock status structure.
*
*-  Return Values:
**************************************************************************
#endif

RETCODE
rCsDebugMemLockOpen(
    char        *sTaskName,
    LOCK_STATUS *pLockStatus
){
    char        sLockName[256] ;

    strcpy(sLockName,CS_DEBUG_MEM_PREFIX) ;
    strcat(sLockName,sTaskName) ;
    return(rCsEnqueLock(sLockName,pLockStatus,CS_LOCK_NULL,0,TRUE,0)) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rCsDebugMemLockUnlock - Lock or unlock debug shared memory.
**************************************************************************
*
*-  Description:
*       Given a lock status structure and a lock/unlock flag, perform a
*       blocking lock conversion.
*
*-  Return Values:
**************************************************************************
#endif

RETCODE
rCsDebugMemLockUnlock(
    LOCK_STATUS *pLockStatus,
    BOOLEAN     bLock
){
    return(rCsEnqueLock(NULL,pLockStatus,
        (bLock ? CS_LOCK_EXCLUSIVE : CS_LOCK_NULL),CS_LOCK_CONVERT,TRUE,0)) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rCsDebugAttachMem - Create or attach to debug shared memory.
**************************************************************************
*
*-  Description:
*       Given a task name, size, and return address pointer, create and/or
*       attach to the appropriate shared memory.  This includes creation
*       of an associated lock.
*
*-  Return Values:
**************************************************************************
#endif

RETCODE
rCsDebugAttachMem(
    char        *sTaskName,
    ULONGWORD   ulSize,
    LOCK_STATUS *pLockStatus,
    void        **ppvDebugMemory
){
    char        sMemName[256] ;
    RETCODE     rc ;
    DEBUGMEM_HEADER *pDebug ;
    ULONGWORD   ulMemSize ;

    rc = rCsDebugMemLockOpen(sTaskName,pLockStatus) ;
    if (CS_SUCCESS(rc))  {
        strcpy(sMemName,pCsCvt->sMhSharedMemoryName) ;
        strcat(sMemName,CS_DEBUG_MEM_PREFIX) ;
        strcat(sMemName,sTaskName) ;    /* add task id */
        rc = rCsMapMem(sMemName,&ulMemSize,ppvDebugMemory,0) ;
        if (!CS_SUCCESS(rc))  {
            rCsCreateMapMem(sMemName,ulSize,ppvDebugMemory,0,0) ;
        }
        if (*ppvDebugMemory == NULL)  {
            rCsDequeLock(pLockStatus) ;
            rc = RETURN_CODE(CS_STATUS_ERROR,CS_REASON_UNKNOWN_SHMEM) ;
        }
        else  {
            if (!CS_SUCCESS(rc))  {     /* map failed, musta created it */
                pDebug = *ppvDebugMemory ;  /* get header pointer */
                pDebug->ulSize = ulSize ;   /* set size in header */
                rc = RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_CREATED) ;
            }
        }
    }
    return(rc) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: pucCsDebugCreateVar - Create a debug variable.
**************************************************************************
*
*-  Description:
*       Given a shared memory pointer and a name, create the named
*       debug variable in the shared memory and return a pointer to the
*       associated value.  if such a variable already exists, return the
*       pointer but do not create.
*
*-  Return Values:
**************************************************************************
#endif

DEBUGVAR_T *
pCsDebugCreateVar(
    DEBUGMEM_HEADER *pDebug,
    char            *sName
){
    size_t  stLen ;
    DEBUGVAR_T  *pVar ;

    stLen = strlen(sName)+1+sizeof (DEBUGVAR_T) ;
    if (stLen < DEBUGMEM_BYTES_AVAIL(pDebug))  {    /* if there is room */
        strcpy((char *)&pDebug->pVars[pDebug->ulUsed],sName) ; /* copy name */
        pDebug->ulUsed += stLen ;           /* count bytes used */
        pVar = &pDebug->pVars[pDebug->ulUsed-1] ;
        *pVar = 0 ;                         /* set initial value */
        return(pVar) ;
    }
    return(NULL) ;                          /* no room for new variable */
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: pCsDebugFindVar - Find a debug variable.
**************************************************************************
*
*-  Description:
*       Given a shared memory pointer and a name, search the shared memory
*       for a variable with matching name, and if found, return a pointer
*       to the associated variable storage.
*
*-  Return Values:
**************************************************************************
#endif

DEBUGVAR_T *
pCsDebugFindVar(
    DEBUGMEM_HEADER *pDebug,
    char    *sName
){
    size_t      i ;
    size_t      stLen ;
    BOOLEAN     bMatch ;

    for (i=0 ; i<pDebug->ulUsed ; )  {
        stLen = strlen((char *)&pDebug->pVars[i])+1+sizeof (DEBUGVAR_T) ;
        bMatch = (strcmp((char *)&pDebug->pVars[i],sName) == 0) ;
        i += stLen ;
        if (bMatch)  {
            return(&pDebug->pVars[i-1]) ;
        }
    }
    return(NULL) ;                      /* not found */
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: pCsDebugAttachVar - Attach to a variable.
**************************************************************************
*
*-  Description:
*       Given a shared memory pointer, lock status pointer, and variable
*       name, locate an existing, or create a new variable and return
*       a pointer to associated storage.
*
*-  Return Values:
**************************************************************************
#endif

DEBUGVAR_T *
pCsDebugAttachVar(
    DEBUGMEM_HEADER *pDebug,
    LOCK_STATUS     *pLockStatus,
    char            *sVarName
){
    DEBUGVAR_T *pDebugVar ;

    pDebugVar = NULL ;
    if (CS_SUCCESS(rCsDebugMemLockUnlock(pLockStatus,TRUE)))  {
        pDebugVar = pCsDebugFindVar(pDebug,sVarName) ;
        if (pDebugVar == NULL)  {           /* can't find it */
            pDebugVar = pCsDebugCreateVar(pDebug,sVarName) ;    /* create */
        }
        rCsDebugMemLockUnlock(pLockStatus,FALSE) ;
    }
    return(pDebugVar) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vCsDebugRegister - Register a debug variable.
**************************************************************************
*
*-  Description:
*       Given a debug variable name (string), search the debug shared
*       memory for a match, and return a pointer to the associated
*       variable.  if no such variable exists, create one, and set its
*       initial value to zero.
*
*-  Return Values:
**************************************************************************
#endif

void
vCsDebugRegister(
    char    *sDebugVarName,
    DEBUGVAR_T  **ppDebugVar
){
    DEBUGVAR_T  *pDebugVar ;

    *ppDebugVar = &CsDebugDummyVar ;        /* assume we'll fail */
    if (pCsCvt->pvDebugMemory != NULL)  {   /* if attached to debug memory */
        pDebugVar = pCsDebugAttachVar(pCsCvt->pvDebugMemory,
            &pCsCvt->DebugSharedMemoryLock,sDebugVarName) ;
        if (pDebugVar != NULL)  {           /* got the variable */
            *ppDebugVar = pDebugVar ;       /* set pointer */
        }
    }
}
