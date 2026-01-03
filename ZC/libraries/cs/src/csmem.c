#ifdef FILE_PROLOG
**************************************************************************
*-  File: csmem.c - memory management
**************************************************************************
*
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved
*
*-  Description:
*       This file contains all ARCS memory management functions.
*       
*+  Contents:
*       EXTFUNC pvCsMemAlloc - allocate main storage.
*       EXTFUNC pvCsClrAlloc - allocate and clear main storage.
*       EXTFUNC pvCsMemRealloc - reallocate main storage
*       EXTFUNC vCsMemFree - free main storage.
*       EXTFUNC vCsMemStatReport - create memory management report
*       STATFUNC vAddMemBlkToChain - add memory block to chain
*       STATFUNC vDeChainMemBlk - remove memory block from chain
*
*
***********************************************************************
#endif

#include <string.h>

#include "cs.h"                           /* common services header       */
#include "csintrnl.h"                     /* common services internal hdr */

#define INSUF_MEM_MSG "CS_%cALLOC(%zu) failed, task %s file %s line %d\n"

/***********************************************************************
 *  SOURCE FILE NAME, COMPILE DATE AND TIME STAMP
 ***********************************************************************
 */
MODULE_ID ;

extern CS_CVT *pCsCvt ;
extern FILE *GpfArcsLog ;               /* -> ARCS log file */
static const COMP_ID CompId = CS ;
static void vAddMemBlkToChain(CS_MEMBLK *, P_VOID, size_t, char *, int) ;
static void vDeChainMemBlk(CS_MEMBLK *) ;

/*
 * memory heap corruption checking stuff.
 */
#if defined(__BORLANDC__)
#include <alloc.h>
#include <conio.h>
extern BOOLEAN GbHeapCheck ;            /* true if should do heapcheck */
#define HEAPCHECK(w,m)  vCsHeapCheck(w,m,cCallerFileName,iLineNum)

void
vCsHeapCheck(
    char    *sWhat,
    void    *pvMem,
    char    *sFileName,
    int     iLineNum
){
    if (heapcheck() != _HEAPOK)  {
        do  {
            fprintf(GpfArcsLog,"\n\7\7\7 ** Heap corruption %s **\n",sWhat) ;
            fprintf(GpfArcsLog," in task (%s), file %s, source line %d, block @ %p\n",
                pCsCvt->sTaskId,sFileName,iLineNum,pvMem) ;
        }  while (getch() != ' ') ;
    }
}

#endif

#if defined(__QNX4__)
#include <malloc.h>
#include <conio.h>
int _heapchk ( void ) ;
extern BOOLEAN GbHeapCheck ;            /* true if should do heapcheck */
#define HEAPCHECK(w,m)  vCsHeapCheck(w,m,cCallerFileName,iLineNum) 

void
vCsHeapCheck(
    char    *sWhat,
    void    *pvMem,
    char    *sFileName,
    int     iLineNum
){
    if (_heapchk() != _HEAPOK)  {
        do  {
            fprintf(GpfArcsLog,"\n\7\7\7 ** Heap corruption %s **\n",sWhat) ;
            fprintf(GpfArcsLog," in task (%s), file %s, source line %d, block @ %p\n",
                pCsCvt->sTaskId,sFileName,iLineNum,pvMem) ;
        }  while (getch() != ' ') ;
    }
}

#else
#define HEAPCHECK(w,m)  /* does nothing on non-NOS system for now -- SDF */
#endif

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  NAME: pvCsMemAlloc - allocate main storage
***********************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*
*       #include "cs.h"
*
*       Macro interface:
*       void *CS_MALLOC(size_t stNumBytes);
*
*
*       Direct call:
*       void *pvCsMemAlloc(
*           size_t stNumBytes,          /* I  size of block to allocate   */
*           CHAR *cFileName,            /* I  file name of caller         */
*           int iLineNum                /* I  line number of calling file */
*       );
*
*-  Description:
*       This function allocates stNumBytes bytes of main storage,
*       returning a pointer to this storage as its return value.
*       A return value of NULL indicates that the memory allocation
*       failed.
*
*-  Algorithm:
*       CALL malloc to allocate memory management control block.
*       if allocation failed
*           return null
*
*       CALL malloc to allocate callers requested memory.
*
*       If allocation successful
*           add memory management control block to chain
*           link callers allocated memory to control block
*           update memory management statistics
*           return pointer to allocated memory to caller
*
*       else
*           free memory management control block.
*           return null to caller.
*
*+  Implicit Inputs:
*       Common services CVT
*
*-  Implicit Outputs:
*       None
*
*-  Return Values:
*
*       Pointer to acquired main storage, or NULL if the allocation failed.
*
*-  Messages Generated:
*       None
*
*-  External Calls Referenced:
*       None
*
*-  Screens Displayed:
*       None
*
*-  Database Tables Accessed:
*       None
*
*-  System Dependencies:
*      None
*
*-  Notes:
*       None
*
*+  Revision History
*---------------------------------------------------------------------
#endif

P_VOID
pvCsMemAlloc(
      size_t stNumBytes,               /* I  size of block to allocate   */
      CHAR *cCallerFileName,           /* I  file name of caller         */
      int iLineNum                     /* I  line number of calling file */
){
    P_VOID pvAlloc;
    CS_MEMBLK *pCsMemBlk;
    char sDebugBuff[SIZE_DEBUG_BUFF];
    RETCODE rRetCode = CS_RETCODE_SUCCESS ;

    if(pCsCvt->csflags1.uCsInit == TRUE) {
        CS_ENTER("pvCsMemAlloc");

        if(CompIdTable[CompId].uDbugComment) {
            sprintf(sDebugBuff, "File: %s, Line: %d, Size: %zd",
                        cCallerFileName,
                        iLineNum,
                        stNumBytes) ;

            CS_COMMENT(sDebugBuff) ;
        }
    }

    /*********************************************************************
     * Allocate the memory management control block
     *********************************************************************
     */

    pCsMemBlk = NULL ;

    if ( (pCsMemBlk =
                (CS_MEMBLK *) malloc(sizeof(CS_MEMBLK))) == NULL) {
        if (GpfArcsLog != NULL)  {
            fprintf(GpfArcsLog,INSUF_MEM_MSG,'M',
                sizeof (CS_MEMBLK),
                pCsCvt->sTaskId,
                cCallerFileName,
                iLineNum) ;
        }
        if (pCsCvt->csflags1.uCsInit == TRUE) {
            CS_EXIT("pvCsMemAlloc", rRetCode) ;
        }
        return NULL ;
    }

    /********************************************************************
     * allocate the requestors memory
     ********************************************************************
     */
    if ( (pvAlloc = (P_VOID) malloc(stNumBytes) ) == NULL ) {
        if (GpfArcsLog != NULL)  {
            fprintf(GpfArcsLog,INSUF_MEM_MSG,'M',
                stNumBytes,
                pCsCvt->sTaskId,
                cCallerFileName,
                iLineNum) ;
        }
        if (pCsMemBlk != NULL) {
            free(pCsMemBlk) ;
            HEAPCHECK("free(pCsMemBlk) after malloc fail",pCsMemBlk) ;
        }

        if(pCsCvt->csflags1.uCsInit == TRUE) {
            CS_EXIT("pvCsMemAlloc", rRetCode) ;
        }

        return NULL;
    }
        
    /********************************************************************
     * Add memory management block to linked list
     ********************************************************************
     */

    if (pCsMemBlk != NULL) {
        vAddMemBlkToChain(pCsMemBlk,
                        pvAlloc,
                        stNumBytes,
                        cCallerFileName,
                        iLineNum) ;
    }

    /********************************************************************
     * Return pointer to allocated memory to our requestor
     ********************************************************************
     */
    if(pCsCvt->csflags1.uCsInit == TRUE) {
        CS_EXIT("pvCsMemAlloc", rRetCode);
    }

    return pvAlloc;

}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  NAME: pvCsClrAlloc - allocate and clear main storage
***********************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*
*       #include "cs.h"
*       Macro interface:
*
*       void *CS_CALLOC(size_t stNumBytes)
*
*       Direct call:
*       void *pvCsClrAlloc(
*           size_t stNumBytes,          /* I  size of block to allocate   */
*           CHAR *cFileName,            /* I  file name of caller         */
*           int iLineNum                /* I  line number of calling file */
*       );
*
*
*-  Description:
*       This function allocates stNumBytes bytes of main storage,
*       returning a pointer to this storage as its return value.
*       A return value of NULL indicates that the memory allocation
*       failed.                                                    `
*
*-  Algorithm:
*       CALL calloc to allocate memory management control block.
*       if allocation failed
*           return null
*
*       CALL calloc to allocate callers requested memory.
*
*       If allocation successful
*           add memory management control block to chain
*           link callers allocated memory to control block
*           update memory management statistics
*           return pointer to allocated memory to caller
*
*       else
*           free memory management control block.
*           return null to caller.
*
*+  Inputs:
*       Common Services CVT
*
*-  Outputs:
*       None
*
*-  Return Values:
*       Pointer to acquired main storage, or NULL if the allocation failed.
*
*-  Messages Generated:
*       None
*
*-  External Calls Referenced:
*       None
*
*-  Screens Displayed:
*       None
*
*-  Database Tables Accessed:
*       None
*
*-  System Dependencies:
*       None
*
*-  Notes:
*       None
*
*+  Revision History
***********************************************************************
#endif

P_VOID 
pvCsClrAlloc(
         size_t stNumBytes,            /* I  size of block to allocate   */
         CHAR *cCallerFileName,        /* I  file name of caller         */
         int iLineNum                  /* I  line number of calling file */
){

    P_VOID pvAlloc;
    CS_MEMBLK *pCsMemBlk;
    char sDebugBuff[SIZE_DEBUG_BUFF];
    RETCODE rRetCode = CS_RETCODE_SUCCESS ;

    if(pCsCvt->csflags1.uCsInit == TRUE) {
        CS_ENTER("pvCsClrAlloc");

        if(CompIdTable[CompId].uDbugComment) {
            sprintf(sDebugBuff, "File: %s, Line: %d, Size: %zd",
                        cCallerFileName,
                        iLineNum,
                        stNumBytes);

            CS_COMMENT(sDebugBuff);
        }
    }

   /********************************************************************
    * Allocate the memory management control block
    ********************************************************************
    */

    pCsMemBlk = NULL ;

    if( (pCsMemBlk =
                (CS_MEMBLK *) calloc(1, sizeof(CS_MEMBLK))) == NULL) {
        if (GpfArcsLog != NULL)  {
            fprintf(GpfArcsLog,INSUF_MEM_MSG,'C',
                sizeof (CS_MEMBLK),
                pCsCvt->sTaskId,
                cCallerFileName,
                iLineNum) ;
        }
        if(pCsCvt->csflags1.uCsInit == TRUE) {
            CS_EXIT("pvCsClrAlloc", rRetCode);
        }

        return NULL;
    }

    /********************************************************************
     * allocate the requestors memory
     ********************************************************************
     */
    if ( (pvAlloc = (P_VOID) calloc(1, stNumBytes) ) == NULL ) {
        if (GpfArcsLog != NULL)  {
            fprintf(GpfArcsLog,INSUF_MEM_MSG,'C',
                stNumBytes,
                pCsCvt->sTaskId,
                cCallerFileName,
                iLineNum) ;
        }
        if (pCsMemBlk != NULL) {
            free(pCsMemBlk);
            HEAPCHECK("free(pCsMemBlk) after calloc fail",pCsMemBlk) ;
        }

        if(pCsCvt->csflags1.uCsInit == TRUE) {
            CS_EXIT("pvCsClrAlloc", rRetCode);
        }

        return NULL;
    }

    /********************************************************************
     * Add memory management block to linked list
     ********************************************************************
     */
    if (pCsMemBlk != NULL) {
        vAddMemBlkToChain(pCsMemBlk,
                        pvAlloc,
                        stNumBytes,
                        cCallerFileName,
                        iLineNum);
    }

    /********************************************************************
     * Return pointer to allocated memory to our requestor
     ********************************************************************
     */
    if(pCsCvt->csflags1.uCsInit == TRUE) {
        CS_EXIT("pvCsClrAlloc", rRetCode);
    }

    return pvAlloc;

}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: pvCsMemRealloc - reallocate main storage
***********************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*      #include "cs.h"
*
*       Macro interface:
*
*       void *CS_REALLOC(void *pvOldAlloc, size_t iNewLength);
*
*       Direct call:
*
*       void *pvCsMemRealloc(
*           void *pvOldAlloc,           /* I  pointer to mem to realloc   */
*           size_t iNewLength,          /* I  size of block to allocate   */
*           CHAR *cFileName,            /* I  file name of caller         */
*           int *iLineNum               /* I  line number of calling file */
*       );
*
*
*-  Description:
*           This function allocates a block of memory of stNumBytes. If
*           pvOldAlloc is not null, the contents will be copied up to
*           stNumbytes.
*
*
*-  Algorithm:
*       If old allocation not in Mem. Mgt. table
*           call malloc to allocate Mem. Mgt table entry
*           If malloc failed
*               free old allocation
*               return null to caller
*       else
*           adjust memory management statistics
*
*       CALL malloc to allocate callers requested memory.
*
*       If allocation successful
*           add memory management control block to chain
*           link callers allocated memory to control block
*           update memory management statistics
*           return pointer to allocated memory to caller
*
*       else
*           free memory management control block.
*           return null to caller.
*
*+  Inputs:
*       Common Services CVT
*
*-  Implicit Outputs:
*       None
*
*-  Return values:
*       Pointer to reallocated memory, or NULL if allocation failed.
*
*-  Messages generated:
*       None
*
*-  External Calls Referenced:
*       None
*
*-  Screens Displayed:
*       None
*
*-  Database Tables Accessed:
*       None
*
*-  System Dependencies:
*       None
*
*-  Notes:
*       This function is normally called from the CS_REALLOC
*       macro. stNumBytes may be larger or smaller than the length
*       of the original allocation. In either case, the contents
*       of the original allocation are preserved, up to the new
*       allocation length.
*
*+  Revision History:
***********************************************************************
#endif

P_VOID 
pvCsMemRealloc(
         P_VOID pvOldAlloc,            /* I  pointer to mem to realloc   */
         size_t stNumBytes,            /* I  size of block to allocate   */
         CHAR *cCallerFileName,        /* I  file name of caller         */
         int iLineNum                  /* I  line number of calling file */
){

    CS_MEMBLK *pCsMemBlk;
    P_VOID pvAlloc;

    char sDebugBuff[SIZE_DEBUG_BUFF];
    RETCODE rRetCode = CS_RETCODE_SUCCESS ;

    if(pCsCvt->csflags1.uCsInit == TRUE) {
        CS_ENTER("pvCsMemReAlloc");

        if(CompIdTable[CompId].uDbugComment) {
            sprintf(sDebugBuff, "File: %s, Line: %d, Size: %zd",
                        cCallerFileName,
                        iLineNum,
                        stNumBytes);

            CS_COMMENT(sDebugBuff);
        }
    }

    /********************************************************************
     * if not previously allocated then do initial allocation
     ********************************************************************
     */
    if( !pvOldAlloc ) {
        if(pCsCvt->csflags1.uCsInit == TRUE) {
            CS_EXIT("pvCsMemReAlloc", rRetCode);
        }

        return (pvCsMemAlloc(stNumBytes,
                             cCallerFileName,
                             iLineNum));
    }

    /********************************************************************
     * look for previous memory block
     ********************************************************************
     */
    pCsMemBlk = pCsCvt->CsMemBlkHead;

    while(pCsMemBlk && pCsMemBlk->pvMemBlk != pvOldAlloc) {
        pCsMemBlk = pCsMemBlk->next;
    }
    
    /********************************************************************
     * reallocate requestors memory
     ********************************************************************
     */
    if((pvAlloc = (P_VOID) realloc(pvOldAlloc, stNumBytes)) == NULL) { 
        if(pCsMemBlk) {
            vDeChainMemBlk(pCsMemBlk);    
        }

        if(pCsCvt->csflags1.uCsInit == TRUE) {
            CS_EXIT("pvCsMemReAlloc", rRetCode);
        }

        return NULL;
    }

    if(!pCsMemBlk) {
        if( (pCsMemBlk = (CS_MEMBLK *) malloc(sizeof(CS_MEMBLK))) == NULL) {
            free(pvAlloc);
            if(pCsCvt->csflags1.uCsInit == TRUE) {
                CS_EXIT("pvCsMemReAlloc", rRetCode);
            }

            return NULL;
        }

        vAddMemBlkToChain(pCsMemBlk,
                          pvAlloc,
                          stNumBytes,
                          cCallerFileName,
                          iLineNum);
    }
    else {
        pCsMemBlk->pvMemBlk = pvAlloc;

        pCsMemBlk->cFileName = cCallerFileName;

        pCsMemBlk->size     = stNumBytes; 
        pCsMemBlk->iLineNum = iLineNum;
        pCsMemBlk->pvMemBlk = pvAlloc;
    }

    if(pCsCvt->csflags1.uCsInit == TRUE) {
        CS_EXIT("pvCsMemReAlloc", rRetCode);
    }

    return pvAlloc;
}

#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  NAME: vCsMemFree - free main storage
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*
*       Macro Interface:
*       void *CS_FREE(void *pBlock);
*
*       Direct Interface:
*       void *vCsMemFree(
*           void *pvAlloc,              /* I  address of memory to free  */
*           CHAR *cFileName,            /* I  callers file name          */
*           int iLineNum                /* I  line num in callers file   */ 
*       );
*
*
*-  Description:
*       This function frees a block of storage that was allocated
*       previously by a CS_MALLOC invocation.
*
*-  Algorithm:
*
*       Dechain memory from memory management queue
*       CALL free() to free the allocation.
*       update memory management statistics
*
*+  Implicit Inputs:
*
*-  Implicit Outputs:
*       None
*
*-  Return Values:
*       None
*
*-  Messages Generated:
*       None
*
*-  External Calls Referenced:
*       None
*
*-  Screens Displayed:
*       None
*
*-  Database Tables Accessed:
*       None
*
*-  System Dependencies:
*       None
*
*-  Notes:
*       The CS_FREE macro generates the call to vCsMemFree:
*
*+  Revision History:
***********************************************************************
#endif

void 
vCsMemFree(
      P_VOID pvAlloc,                   /* I  address of memory to free  */
      CHAR *cCallerFileName,            /* I  callers file name          */
      int iLineNum                      /* I  line num in callers file   */ 
){

    CS_MEMBLK *pCsMemBlk;
    RETCODE rRetCode = CS_RETCODE_SUCCESS ;
    char sDebugBuff[SIZE_DEBUG_BUFF];

    if(pCsCvt->csflags1.uCsInit == TRUE) {
        CS_ENTER("vCsMemFree");

        if(CompIdTable[CompId].uDbugComment) {
            sprintf(sDebugBuff, "File: %s, Line: %d",
                        cCallerFileName,
                        iLineNum) ;
            CS_COMMENT(sDebugBuff) ;
        }

    }
                           
    /********************************************************************
     * find memory management block for this memory
     ********************************************************************
     */

    for (pCsMemBlk = pCsCvt->CsMemBlkHead ;
        (pCsMemBlk != NULL) && (pCsMemBlk->pvMemBlk != pvAlloc) ;
        pCsMemBlk = pCsMemBlk->next) ;

    /********************************************************************
     * free requestors memory
     ********************************************************************
     */

    if(pCsMemBlk != NULL) {
        vDeChainMemBlk(pCsMemBlk);      /* dechain memory mgt. block    */
    }
#if defined(NOS)
    else  {
        fprintf(GpfArcsLog,"** Freeing mem. @ %p with no CS memblk.\n",
            pvAlloc) ;
        fprintf(GpfArcsLog," in task (%s), file %s, source line %d, block @ %p\n",
            pCsCvt->sTaskId,cCallerFileName,iLineNum,pvAlloc) ;
    }
#endif

    HEAPCHECK("Before free() in CS_FREE",pvAlloc) ;
    free(pvAlloc);
    HEAPCHECK("After free() in CS_FREE",pvAlloc) ;

    if(pCsCvt->csflags1.uCsInit == TRUE) {
        CS_EXIT("vCsMemFree", rRetCode);
    }

}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  NAME: vCsMemStatReport - create a memory management report
***********************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*-  Calling Convention:
*
*       #include "cs.h"
*
*       vCsMemStatReport();
*
*-  Description:
*       This function writes a memory management report to the
*       serviceability file.
*       It is intended to be called just before
*       program termination to generate a memory usage report and
*       a list of blocks that were allocated, but not freed.
*
*-  ALGORITHM:
*       Write current, largest, and peak allocation values to the
*           serviceablilty log.
*       IF current-allocation list is not empty THEN
*           Put "Blocks allocated, but not freed" to serviceability log.
*           FOR each node in the current-allocation list, send the
*               following information to pDest:
*
*               Block pointer.
*               Block length.
*               Block name (if any).
*               Caller file name.
*               Caller source line number.
*               CALL vCsDump(pDest) to dump the first 64 bytes of
*                   the allocated block.
*           END.
*       ENDIF.
*
*-  Implict Inputs:
*       None
*
*-  Implicit Outputs:
*       Memory management written to ARCS log.
*
*-  Return Values:
*       None
*
*-  Messages Generated:
*       None
*
*-  External Calls Referenced:
*       None
*
*-  Screens Displayed:
*       None
*
*-  Database Tables Accessed:
*       None
*   
*-  System Dependencies:
*       None
*
*-  Notes:
*       None
*
*+  Revision History:
***********************************************************************
#endif

void vCsMemStatReport(
         void 
){

    CS_MEMBLK *pCsMemBlk;
    RETCODE rRetCode = CS_RETCODE_SUCCESS ;

    if(pCsCvt->csflags1.uCsInit == TRUE) {
        CS_ENTER("vCsMemStatReport");
    }

    pCsMemBlk = pCsCvt->CsMemBlkHead;

    while(pCsMemBlk) {
        rCsMsgPut(CS_MEMORY_STAT, "%u %s %d",
            pCsMemBlk->size,
            pCsMemBlk->cFileName,
            pCsMemBlk->iLineNum) ;

        pCsMemBlk = pCsMemBlk->next ;
    }

    if (pCsCvt->csflags1.uCsInit == TRUE) {
        CS_EXIT("vCsMemStatReport", rRetCode) ;
    }

}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vAddMemBlkToChain
**************************************************************************
*
*-
*   Description:
*       Add memory management block to memory management control
*       block chain.
*
*-  Return Values:
*       None
**************************************************************************
#endif

static void 
vAddMemBlkToChain(
      CS_MEMBLK *pCsMemBlk,             /* pointer to memorey mgt block  */
      P_VOID pvAlloc,                   /* allocated memory              */
      size_t stNumBytes,                /* size of allocation            */
      CHAR *cCallerFileName,            /* name of callers file          */
      int iLineNum                      /* line number in callers file   */
){
    RETCODE rRetCode = CS_RETCODE_SUCCESS ;

    if (pCsCvt->csflags1.uCsInit == TRUE) {
        CS_ENTER("vAddMemBlkToChain") ;
    }

    if ( pCsCvt->CsMemBlkHead != NULL) {
        pCsCvt->CsMemBlkTail->next = pCsMemBlk ;
        pCsMemBlk->previous = pCsCvt->CsMemBlkTail ;
    }
    else {
        pCsCvt->CsMemBlkHead = pCsMemBlk ;
        pCsMemBlk->previous = NULL ;
    }

    /********************************************************************
     * Initialize memory management block
     ********************************************************************
     */
    pCsMemBlk->next = NULL ;
    pCsCvt->CsMemBlkTail = pCsMemBlk ;
    pCsMemBlk->size = stNumBytes ;
    
    pCsMemBlk->cFileName = cCallerFileName ;        /* copy file name */

    pCsMemBlk->iLineNum = iLineNum ;
    pCsMemBlk->pvMemBlk = pvAlloc ;

#if 0
    printf(
 "** file %s, source line %d, block @ %p\n",
 pCsMemBlk->cFileName,pCsMemBlk->iLineNum,pCsMemBlk->pvMemBlk ) ;
#endif

    if (pCsCvt->csflags1.uCsInit == TRUE) {
        CS_EXIT("vAddMemBlkToChain", rRetCode) ;
    }

}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vDeChainMemBlk
**************************************************************************
*
*-  Description:
*       Remove memory management block from memory management block
*       chain and free block.
*
*-  Return Values:
*       None.
**************************************************************************
#endif

static void 
vDeChainMemBlk(
    CS_MEMBLK *pCsMemBlk                /* memory block to free         */
){
    
    RETCODE rRetCode = CS_RETCODE_SUCCESS ;

    if (pCsCvt->csflags1.uCsInit == TRUE) {
        CS_ENTER("vDeChainMemBlk") ;
    }

    if (!pCsMemBlk->previous) {
        pCsCvt->CsMemBlkHead = pCsMemBlk->next ;
    }
    else {
        pCsMemBlk->previous->next = pCsMemBlk->next ;
    }

    if (pCsMemBlk->next) {
        pCsMemBlk->next->previous = pCsMemBlk->previous ;
    }
    else  {
        pCsCvt->CsMemBlkTail = pCsMemBlk->previous ;
    }

#if 0
    printf(
    "** DEALLOC file %s, source line %d, block @ %p\n",
    pCsMemBlk->cFileName,pCsMemBlk->iLineNum,pCsMemBlk->pvMemBlk ) ;
#endif

    free(pCsMemBlk) ;

    if (pCsCvt->csflags1.uCsInit == TRUE) {
        CS_EXIT("vDeChainMemBlk", rRetCode) ;
    }
}
