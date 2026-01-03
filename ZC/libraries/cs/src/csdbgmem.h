/* CSDBGMEM.H - Debug memory definitions. */


typedef struct  {
    ULONGWORD   ulSize ;
    ULONGWORD   ulUsed ;
    UCHAR       pVars[1] ;
} DEBUGMEM_HEADER ;


DEBUGVAR_T *
pCsDebugAttachVar(
    DEBUGMEM_HEADER *pDebug,
    LOCK_STATUS     *pLockStatus,
    char            *sVarName
) ;

