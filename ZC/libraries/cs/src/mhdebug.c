#ifdef FILE_PROLOG
**************************************************************************
*- File:  mhdebug.c - MH debugging functions.
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       MH debugging functions.
*
*+  Contents:
*       EXTERNAL uwMhNumFreeBuffers     - Return free message data buffer count.
*+  Revision History:
**************************************************************************
#endif

#include    "cs.h"                              /* CS definitions */
#include    "csintrnl.h"                        /* CS internal definitions */
#include    "mhintrnl.h"                        /* MH internal definitions */

extern CS_CVT *pCsCvt ;                         /* -> CS CVT */

ULONGWORD
ulQueueCount(
    QUEUE       *pListHead                      /* I  -> listhead */
){
    ULONGWORD   ulCount ;                       /* the count */
    QUEUE       *pEntry ;                       /* -> entry */

    ulCount = 0 ;                               /* reset the count */
    for (pEntry=Q_GET_NEXT(pListHead) ; pEntry != pListHead ;
        pEntry = Q_GET_NEXT(pEntry))  {
        ulCount++ ;                             /* bump the count */
    }
    return(ulCount) ;                           /* yield the count */
}

ULONGWORD
ulMhNumFreeBuffers(
    void
){
    MH_SM_MAP   *pMhShMem ;                     /* -> MH shared memory */

    pMhShMem = pCsCvt->pvMhSharedMemory ;       /* -> shared memory base */
    if (pMhShMem == NULL)  {
        return(0) ;
    }
    return(ulQueueCount(&(pMhShMem->qFreeBufPool))) ; /* return entry count */
}

void
vMhTaskStatus(
    void
){
    DIST_LIST   *pTempList ;                    /* -> distribution list */
    MH_SM_MAP   *pMhShMem ;                     /* -> MH shared memory */
    OFFSET      *pOffset ;                      /* -> offset to TNB */
    TASK_NTFCN_BLOCK *pTNB ;                    /* -> current TNB */
    TASK_PRIORITY_Q *pTPQ ;                     /* -> per-priority queue */
    int         i ;                             /* loop control */
    ULONGWORD   ulTotalQ ;
    ULONGWORD   ulPendQ ;

    pMhShMem = pCsCvt->pvMhSharedMemory ;       /* -> shared memory base */
    if (pMhShMem == NULL)  {
        fprintf(stderr,"MH shared memory not present.\n") ;
        return ;
    }
    pTempList = MH_SM_ADDRESS(pMhShMem->oFirstDist,pMhShMem) ;
    for (;;)  {                                 /* for each dist list */
        if (pTempList->etType == DIST_TASK)  {  /* if this is a task */
            pOffset = MH_SM_ADDRESS(sizeof (*pTempList),pTempList) ;
            pTNB = MH_SM_ADDRESS(*pOffset++,pMhShMem) ;
#if defined(VMS) || defined(NOS)
            printf("%-16s: %5u P %08lX S %04X N%4d",
#else
            printf("%-16s: %5u P %6lu S %04X N%4d",
#endif
                pTempList->sDestName,
                pTempList->DestIdLow,
#if defined(ARCS_POSIX_1)
                (unsigned long)pTNB->MhNtfcnInfo.ProcessId,
#else
#if defined(NOS)
                pTNB->MhNtfcnInfo.ulTaskId
#else
                pTNB->MhNtfcnInfo.ulProcessId,
#endif
#endif
                pTNB->uwStatus,
                pTNB->MsgsPending
            ) ;
            pTPQ = (TASK_PRIORITY_Q *) (&pTNB[1]) ; /* -> first priority Q */
            for (i=0 ; i<pTNB->PriorityCount ; i++)  {  /* for each priority */
                ulPendQ = ulQueueCount(&pTPQ->qPendingQueue) ;
                ulTotalQ = ulQueueCount(&pTPQ->qFreeQueue)+ulPendQ ;
                printf(" %3ld/%-3ld",ulPendQ,ulTotalQ) ;
                pTPQ++ ;                        /* advance to next queue */
            }
            printf("\n") ;
        }
        if (pTempList->LenNext == 0)  {         /* if last list */
            break ;                             /* we're done */
        }
        pTempList = MH_SM_ADDRESS(pTempList->LenNext,pTempList) ;
    }
}
