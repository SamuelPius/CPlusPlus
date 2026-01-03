#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rMhPutQueuedInfo - queue message to a task''s notificationn queue
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "mhintrnl.h"
*
*       RETCODE rMhPutQueuedInfo(
*           TASK_NTFCN_BLOCK *pTaskTnb,         /* I TND */
*           COUNT            Priority,          /* I queue priority */
*           OFFSET           oFromSmBase,       /* I info to place on queue */
*           UWORD            uwFifoLifo         /* I fifo lifo flag */ 
*       ) ;
*
*-  Description:
*       This function places on a task''s notification queue based on
*       priority.
*
*-  Algorithm:
*       IF no free notification queue element for priority THEN
*           CALL rCsMsgPut for MH_QUEUED_EMPTY_FREE_POOL.
*           Return CS_STATUS_SUCCESS MH_QUEUED_EMPTY_FREE_POOL.
*       ENDIF.

*
*       Place pQueuedInfo on pending notification queue.
*       Return CS_STATUS_SUCCESS CS_REASON_UNSPECIFIED
*
*-  Implicit Inputs:
*       Message handler shared memory
*              
*-  Implicit Outputs:
*       None  
*              
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR:
*           MH_QUEUED_EMPTY_FREE_POOL
*              
*-  Messages Generated:
*       MH_QUEUED_EMPTY_FREE_POOL
*              
*+  External Calls Referenced:
*       rCsMsgPut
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
*   
**************************************************************************
#endif

#include "cs.h"
#include "mhintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

RETCODE rMhPutQueuedInfo(
    TASK_NTFCN_BLOCK *pTaskTnb,         /* I TND */
    COUNT            Priority,          /* I queue priority */
    OFFSET           oFromSmBase,       /* I info to place on queue */
    UWORD            uwFifoLifo         /* I fifo lifo flag */
) {

    TASK_NTFCN_Q    *pTaskNtfcnQ ;
    TASK_PRIORITY_Q MH_HUGE *pTaskPrtyQ ;

    /*********************************************************************  
     * ensure the priority is valid
     *********************************************************************  
     */
    if (Priority > pTaskTnb->PriorityCount) {
        Priority = pTaskTnb->PriorityCount;
    }

    /*********************************************************************
     * get the notification queue header for priority
     *********************************************************************
     */
    pTaskPrtyQ = (TASK_PRIORITY_Q *)
        (((P_SHMEM)pTaskTnb) + sizeof(TASK_NTFCN_BLOCK)) ;

    /*********************************************************************
     * get the next free queue entry
     *********************************************************************
     */
    if(!(Q_REMOVE_FIFO_HEAD(&pTaskPrtyQ[Priority-1].qFreeQueue,
        &pTaskNtfcnQ))){
        rCsMsgPut(MH_QUEUED_EMPTY_FREE_POOL, "%s %d",
            pTaskTnb->sDestName, Priority) ;
        return RETURN_CODE(CS_STATUS_SUCCESS, MH_QUEUED_EMPTY_FREE_POOL) ;
    }

    pTaskNtfcnQ->oMessage = oFromSmBase ;

    /*********************************************************************
     * put notification entry on the pending queue
     *********************************************************************
     */

    if (uwFifoLifo == MH_PUTQUE_LIFO) {
        Q_INSERT_FIFO_HEAD(&pTaskPrtyQ[Priority-1].qPendingQueue,
            pTaskNtfcnQ) ;
    }
    else {
        Q_INSERT_FIFO_TAIL(&pTaskPrtyQ[Priority-1].qPendingQueue,
            pTaskNtfcnQ) ;
    }

    return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;
}
