/* CSNTIO.H - CS NT-specific I/O definitions. */

void vCsNtHandleAction(HANDLE,void (*Routine)(void *),void *Param) ;
HANDLE hCsNtDuplicateHandle(HANDLE hSource,BOOLEAN bInherit,DWORD dwOptions,
    DWORD dwAccess) ;
