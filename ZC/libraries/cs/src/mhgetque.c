#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rMhGetQueuedInfo - get notification queue element
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "mhintrnl.h"
*
*       RETCODE rMhGetQueuedInfo(
*           TASK_NTFCN_BLOCK *pTNB,      /* I TNB */
*           COUNT            Priority,      /* I priority */
*           OFFSET      *poMessage   /* O queued info */
*       ) ;    
*
*-  Description:
*       This function returns the next queued notification entry
*       for Priority.
*
*-  Algorithm:
*       IF Priority greater than max priorities THEN
*           Return CS_STATUS_ERROR MH_INVAILD_PRIORITY.
*       ENDIF.
*
*       Pull next queued element.
*
*       IF element pulled THEN
*           Return CS_STATUS_SUCCESS MH_QUEUED_ENTRY_RETURNED
*       ELSE
*           Return CS_STATUS_SUCCESS MH_QUEUED_ENTRY_NOT_RETURNED
*       ENDIF.
*
*-  Implicit Inputs:
*       Message handler shared memory.
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           MH_QUEUED_ENTRY_RETURNED
*           MH_QUEUED_ENTRY_NOT_RETURNED
*       CS_STATUS_ERROR:
*              
*-  Messages Generated:
*       MH_INVAILD_PRIORITY
*              
*+  External Calls Referenced:
*       None
*              
*-  Screens Displayed:
*       None
*              
*-  Database Tables Accessed:
*       None
*              
*-  System Dependencies:
*       VMS, NOS, SYSV
*              
*-  Notes:
*       This routine may not perform any blocking I/O because it may be called
*       while the process is holding a lock on shared memory.
*
*+  Revision History:
*       22-Mar-1995   S. Freyder     Remove rCsMsgPut calls - see notes above.
*                                    Also remove check for invalid priority,
*                                    the calling routine is trusted.
**************************************************************************
#endif

#include "cs.h"
#include "mhintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

RETCODE
rMhGetQueuedInfo(
    TASK_NTFCN_BLOCK *pTNB,             /* I TNB */
    COUNT            Priority,          /* I queues priority */
    OFFSET          *poMessage          /* O queued info */
) {
    TASK_NTFCN_Q    *pTaskNtfcnQ ;
    TASK_PRIORITY_Q MH_HUGE *pTaskPrtyQ ;


    /*********************************************************************
     * ensure the priority is valid
     *********************************************************************
     */
    if (Priority > pTNB->PriorityCount) {
        Priority = pTNB->PriorityCount;
    }           

    /*********************************************************************
     * get the notification queue header for priority
     *********************************************************************
     */
    pTaskPrtyQ = (TASK_PRIORITY_Q *)
        (((P_SHMEM)pTNB) + sizeof(TASK_NTFCN_BLOCK)) ;

    /*********************************************************************
     * get the next queued entry
     *********************************************************************
     */
    if(!(Q_REMOVE_FIFO_HEAD(&pTaskPrtyQ[Priority-1].qPendingQueue,
        &pTaskNtfcnQ))) {
        return RETURN_CODE(CS_STATUS_SUCCESS, MH_QUEUED_ENTRY_NOT_RETURNED) ;
    }

    *poMessage = pTaskNtfcnQ->oMessage ;
    pTNB->MsgsPending-- ;               /* update pending message count */

    /*********************************************************************
     * return the queued entry to the free queue
     *********************************************************************
     */
    Q_INSERT_FIFO_HEAD(&pTaskPrtyQ[Priority-1].qFreeQueue, pTaskNtfcnQ) ;

    return RETURN_CODE(CS_STATUS_SUCCESS, MH_QUEUED_ENTRY_RETURNED) ;
}   
