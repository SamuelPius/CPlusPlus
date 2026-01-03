/* MHSEND.C - Message send functions. */

#ifdef NOS
#include <mem.h>
#endif

#include <string.h>

#include    "cs.h"
#include    "mhintrnl.h"
#include    "csintrnl.h"
extern  CS_CVT *pCsCvt;
extern DIST_LIST *GpMhTapDistList ;
#define FB_OVERHEAD (UWORD)((UCHAR *)\
                        &(pFirstSmLoc->DataDesc.FirstBlk.ucMsgData[0]) - \
                        (UCHAR *)&(pFirstSmLoc->DataDesc))

/*
 *  Source file name, compile date & time stamp.
 */
MODULE_ID ;

char *
sMhMonitorMsgHdr(
    MH_STATUS   *pMsg
){
    static char MsgBuf[128] ;

    sprintf(MsgBuf,"(%u:%u) S=%lu L=%u T=%02X P=%u",
        pMsg->DestId,pMsg->SrcId,pMsg->ulSequence,pMsg->uwMsgSize,
        pMsg->ucTFMType,pMsg->Priority) ;
    return(MsgBuf) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name:  rMhPutMsg  -  Put the Message Into Shared Memory
**************************************************************************
*
*-  Description:
*       Prepends the message data header onto the message data and places
*       the message data into shared memory for access by each of the
*       available recipients.
*
*-  Algorithm:
*       Set rRtnVal to CS_STATUS_SUCCESS:CS_REASON_UNSPECIFIED.
*       CALL MACRO MH_ALLOC_MSG_BLK WITH *ppFirstSmMsgLoc.
*       IF the message block was allocated THEN
*           IF this message is to be saved in the transaction file THEN
*               Increment uwDestCnt in pMhSts.
*           ENDIF.
*           IF no priority has been set THEN
*               Set ucPriority in pMhSts to ucPriority from DefaultStatus
*                   in global memory.
*           ENDIF.
*           Place CurrentStatus from pMhSts followed by the first block of
*               pucMsg into *ppFirstSmMsgLoc.
*           WHILE there are more blocks of message data LOOP
*               CALL MACRO MH_ALLOC_MSG_BLK WITH pSmMsgLoc.
*               Place the subsequent block of message data into pSmMsgLoc.
*           ENDWHILE.
*       ELSE
*           Set rSts to CS_STATUS_ERROR:MH_UNABLE_ALLOC_MSG.
*       ENDIF.
*       RETURN rSts.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:CS_REASON_UNSPECIFIED
*       CS_ERROR:MH_UNABLE_ALLOC_MSG
*
**************************************************************************
#endif

static RETCODE
rMhPutMsg(
    UCHAR                *pucMsg,          /* I -> Msg data to be sent */
    MH_STATUS            *pMhSts,          /* I -> Info re: msg sending */
    COUNT                DestCount,        /* I -> Num Destinations */
    OFFSET               *poMessage        /* O -> Offset to FirstBlock */ 
)  {

#define MSG_BLK_DATA_LEN        (MH_MAX_MSG_BLOCK_SIZE - sizeof(QUEUE))
#define FIRST_MSG_BLK_DATA_LEN  (MSG_BLK_DATA_LEN - sizeof(MH_STATUS))
    UWORD        uwExtraMsg      = pMhSts->uwMsgSize -
                                    FIRST_MSG_BLK_DATA_LEN ;

    UWORD        uwMhStorageAmt ;

    COUNT        NumSmBlks      = 1 ;

    MSGBLK_HDR  *pFirstSmLoc ;
    MSGBLK_HDR  *pPrevSmMsgLoc ;
    MSGBLK_HDR  *pSmMsgLoc ;
    UCHAR       *pucMsgLoc      = pucMsg ;
    int         iDataLeft;
    DESTID      DestId;
    MH_SM_MAP   *pSm;
    OFFSET      oTemp;

    RETCODE      rSts           = RETURN_CODE(CS_STATUS_SUCCESS,
                                              CS_REASON_UNSPECIFIED) ;

    DestId = pMhSts->DestId;
    pSm = DESTID_TO_PSHMEM(DestId);
    oTemp = DestId; /* suppress compile warning until destid is really used*/
/*
 *  How many shared memory blocks of message data do we have ???
 */
    if (pMhSts->uwMsgSize > FIRST_MSG_BLK_DATA_LEN)  {
        NumSmBlks += (uwExtraMsg / MSG_BLK_DATA_LEN) ;
        NumSmBlks += (uwExtraMsg % MSG_BLK_DATA_LEN) ? 1 : 0 ;

    } /* end if of if (pMhSts->uwMsgSize > FIRST_MSG_BLK_DATA_LEN) */

/*
 *  Allocate a message block for the first blockfull of data, act on the
 *  sending control flags, and place the message header and first
 *  blockful of data into the allocated message block.
 */
    if ( MH_ALLOC_MSG_BLK(pFirstSmLoc,pSm) )  {
        uwMhStorageAmt      = MH_STORAGE_AMT(pFirstSmLoc) ;
        pFirstSmLoc->oFromSmBaseToNext = 0 ;

        iDataLeft = pMhSts->uwMsgSize ;             /* total length */
        pFirstSmLoc->DataDesc.FirstBlk.DestCount = DestCount ;

        pFirstSmLoc->DataDesc.FirstBlk.MsgDataHdr = *pMhSts ;
        memcpy(pFirstSmLoc->DataDesc.FirstBlk.ucMsgData,
               pucMsgLoc,
               min(uwMhStorageAmt - FB_OVERHEAD, iDataLeft)) ;

        pucMsgLoc += (uwMhStorageAmt - FB_OVERHEAD) ;
        iDataLeft -= (uwMhStorageAmt - FB_OVERHEAD) ;

        pPrevSmMsgLoc    = pFirstSmLoc ;

/*
 *      For each remaining block of message data, allocate a shared memory
 *          block, set up the linkage information and place the block in
 *          shared memory.
 */
        while ( iDataLeft > 0 )  {
            if ( !MH_ALLOC_MSG_BLK(pSmMsgLoc,pSm) )  {
                oTemp= MH_SM_OFFSET(pFirstSmLoc, pSm) ;
                MH_FREE_MSG(oTemp, pSm) ;
                rSts = RETURN_CODE(CS_STATUS_ERROR, MH_UNABLE_ALLOC_MSG) ;
                break;
            } /* end if of if ( !MH_ALLOC_MSG_BLK(SmMsgLoc) ) */

            pPrevSmMsgLoc->oFromSmBaseToNext   =
                MH_SM_OFFSET(pSmMsgLoc, pSm) ;

            pSmMsgLoc->oFromSmBaseToNext       = 0 ;

            memcpy(pSmMsgLoc->DataDesc.ucMsgData, 
                   pucMsgLoc, 
                   min(uwMhStorageAmt,iDataLeft)) ;

            pucMsgLoc      += uwMhStorageAmt ;
            iDataLeft     -= uwMhStorageAmt ;
            pPrevSmMsgLoc   = pSmMsgLoc ;

        } /* end while of while ( iDataLeft>0 ) */

    } 
    else  {
/*
 *  Let the caller know we couldn't allocate shared memory.
 */
        rSts = RETURN_CODE(CS_STATUS_ERROR, MH_UNABLE_ALLOC_MSG) ;

    } /* end if ( pFirstSmMsgLoc ) */

    if (CS_SUCCESS(rSts))  {
        *poMessage = (P_SHMEM)pFirstSmLoc - (P_SHMEM)pSm ;
    }
    else {
        *poMessage = 0 ;
    }
    return(rSts) ;
}


#ifdef PRIVATE_PROLOG
***************************************************************************
*-  Name:  rMhNotify  -  Notify Recipients of Pending Message
***************************************************************************
*
*-  Description:
*       Indicate to all available recipients there is a message in shared
*       memory awaiting their attention.
*
*-  Algorithm:
*       Fill in a working notification information block with the ulSrc
*           in *pMhSts and pSmLoc.
*       Set rRtnVal to CS_STATUS_SUCCESS:CS_REASON_UNSPECIFIED.
*       FOR each of the NtfcnQIndexes in the pDistList LOOP
*           CALL MACRO MH_GET_TNB WITH pDistList, an index counter, and
*               the address of a notification block.
*           Fill in the working notification block with the DestId
*               associated with this NtfcnQIndex.
*           CALL MACRO MH_PUT_QUEUE WITH the address of the working
*               notification block, ucPriority from pMhSts, and the
*               address of the notification information block.
*           CALL rMhNotifyTask WITH the global address of MhNtfcnInfo.
*           IF rSts from rMhNotifyTask is CS_STATUS_ERROR THEN
*               CALL MACRO MH_GET_QUEUE WITH the address of the
*                   working notification block, ucPriority from pMhSts,
*                   and the address of the notification information block.
*               IF this was to be the last destination to receive the
*                   message THEN
*                   CALL MACRO MH_FREE_MSG WITH pSmLoc.
*               ENDIF.
*           ENDIF.
*       ENDFOR.
*       RETURN rSts.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:CS_REASON_UNSPECIFIED
*       return Status from rMhNotifyTask
*
***************************************************************************
#endif

static void
vMhNotify(
    OFFSET      oMessage,           /* I -> Offset to message in SM */
    COUNT       Priority,
    QUEUE       *pTNL               /* I -> Task notification list */
)  {
    TASK_PRIORITY_Q *pTNQ;          /* Task notification queue */
    TASK_NTFCN_Q        *pTaskNotificationQueueEntry;
    TASK_NTFCN_BLOCK    *pTNB ;     /* -> target TNB */
#ifdef NOS
    QUEUE               *pNextTNLE;
#endif

/*
 *  For each recipient...
 */
#ifdef NOS
    for ( pTaskNotificationQueueEntry = (TASK_NTFCN_Q *)pTNL->pNext ;
        pTaskNotificationQueueEntry != (TASK_NTFCN_Q *)pTNL ;
        pTaskNotificationQueueEntry = (TASK_NTFCN_Q *)pNextTNLE ) {

        pNextTNLE = pTaskNotificationQueueEntry->qLinkage.pNext ;
#else
    while (Q_REMOVE_FIFO_HEAD(pTNL,&pTaskNotificationQueueEntry))  {
#endif

/* Calculate which notification block queue we're dealing with. */
        pTNB = MH_SM_ADDRESS(
            pTaskNotificationQueueEntry->oMessage,
            pCsCvt->pvMhSharedMemory
        ) ;
        pTaskNotificationQueueEntry->oMessage = oMessage ;
        pTNQ = (TASK_PRIORITY_Q *) ((P_SHMEM)pTNB + 
            sizeof(TASK_NTFCN_BLOCK) +
            (sizeof(TASK_PRIORITY_Q) *
            ( (Priority > pTNB->PriorityCount ? pTNB->PriorityCount :
              Priority) - 1 )) ) ;
        if (oMessage != 0)  {
            Q_INSERT_FIFO_TAIL(
                &(pTNQ->qPendingQueue),
                pTaskNotificationQueueEntry
            ) ;
            pTNB->MsgsPending++ ;       /* update pending message count */
            /*
             * now actually notify the task of message arrival.
             */
            rMhNotifyTask(&pTNB->MhNtfcnInfo) ;
        }
        else {
            /*
             * There is no message to send so return TNQE to the free queue.
             */
            Q_INSERT_FIFO_TAIL( 
                &(pTNQ->qFreeQueue), 
                pTaskNotificationQueueEntry
            ) ;
        }
    }
}

#ifdef PRIVATE_PROLOG
***************************************************************************
*-  Name:  bMhIsRecipient - Check if a TNB is a member of a TNL.
***************************************************************************
*
*-  Description:
*       Given a TNB and TNL pointer, search the TNL entries for a match
*       and return a T/F indication of whether the specified TNB was
*       found in the specified TNL.
***************************************************************************
#endif

static BOOLEAN
bMhIsRecipient(
    TASK_NTFCN_BLOCK    *pTNB,      /* I -> TNB to look for */
    QUEUE               *pTNL       /* I -> list to look in */
){
    TASK_NTFCN_Q        *pTNQE ;
    TASK_NTFCN_BLOCK    *pTNQTNB ;

    for (pTNQE=Q_GET_NEXT(pTNL) ; pTNQE != (TASK_NTFCN_Q *)pTNL ;
        pTNQE=Q_GET_NEXT(pTNQE))  {
        pTNQTNB = MH_SM_ADDRESS(pTNQE->oMessage,pCsCvt->pvMhSharedMemory) ;
        if (pTNQTNB == pTNB)  {     /* it is a recipient */
            return(TRUE) ;
        }
    }
    return(FALSE) ;
}

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rMhGetTNQE - Reserve one task notification queue entry
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "mhintrnl.h"
*
*       RETCODE rMhGetTNQE(
*           TASK_NTFCN_BLOCK *pTaskTnb,         /* I TND */
*           COUNT            Priority,          /* I queue priority */
*           QUEUE           *pTNL               /* O Task Notification List */
*       ) ;
*
*-  Description:
*       This function moves a task notification queue entry to
*       a task notification list.
*
*-  Algorithm:
*       IF priority is invalid THEN
*           Return CS_STATUS_SUCCESS MH_INVAILD_PRIORITY.
*       ENDIF.
*
*       IF no free notification queue element for priority THEN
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
*           MH_INVALID_PRIORITY
*           MH_QUEUED_EMPTY_FREE_POOL
*              
*-  Messages Generated:
*       MH_INVAILD_PRIORITY
*       MH_QUEUED_EMPTY_FREE_POOL
*              
*+  External Calls Referenced:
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

RETCODE 
rMhGetTNQE(
    TASK_NTFCN_BLOCK *pTaskTnb,         /* I -> Task Notification Block */
    COUNT            Priority,          /* I queue priority */
    QUEUE           *pTNL               /* O Task Notification List */
) {
    TASK_NTFCN_Q    *pTNQE ;            /* -> Task Notification Queue Entry */
    TASK_PRIORITY_Q MH_HUGE *pTaskPrtyQ ;

    /*
     * minimize requested priority with max priority of the task.
     */
    if (Priority > pTaskTnb->PriorityCount) {   /* if prio > max */
        Priority = pTaskTnb->PriorityCount ;    /* set to the max */
    }

    /*********************************************************************
     * get pointer to array of queue headers which immediately follows
     * the TNB.
     *********************************************************************
     */
    pTaskPrtyQ = (TASK_PRIORITY_Q *)
        (((P_SHMEM)pTaskTnb) + sizeof(TASK_NTFCN_BLOCK)) ;

    /*********************************************************************
     * get the next free queue entry
     *********************************************************************
     */
    if(!(Q_REMOVE_FIFO_HEAD(&pTaskPrtyQ[Priority-1].qFreeQueue,
        &pTNQE))){
        return RETURN_CODE(CS_STATUS_WARNING, MH_QUEUED_EMPTY_FREE_POOL) ;
    }

    /*********************************************************************
     * Store offset to target TNB in queue entry.
     *********************************************************************
     */
    pTNQE->oMessage =
        MH_SM_OFFSET(pTaskTnb,pCsCvt->pvMhSharedMemory) ;   /* TNB offset */

    /*********************************************************************
     * put notification entry on the task notification list
     *********************************************************************
     */
    Q_INSERT_FIFO_TAIL(pTNL,pTNQE) ;

    return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;
}

#ifdef PRIVATE_PROLOG
***************************************************************************
*-  Name:  rMhAddTNQE - Add a TNQE to the list - if we can.
***************************************************************************
*
*-  Description:
*
*-  Algorithm:
*
*-  Return Values:
*
*-  Revision History:
***************************************************************************
#endif

static BOOLEAN
bMhAddTNQE(
    TASK_NTFCN_BLOCK    *pTNB,      /* I -> Task Notification Block */
    MH_STATUS           *pMhSts,    /* I -> message header */
    MHIO_IMPURE_DATA    *pMh,       /* I -> MH impure data area */
    UWORD       uwNumRecipients,    /* I -  number of intended recipients */
    QUEUE       *pTNL,              /* O -> Task Notification list */    
    COUNT       *pDestCount,        /* O -> Number of tasks to notify */
    RETCODE     *pRc,               /* O -> return code */
    UWORD       uwStatusMask        /* I -> bits to test in status */
){
    RETCODE     rc ;
    UCHAR       ucTFMType = TFM_TYPE(pMhSts->ucTFMType) ;
    COUNT       Priority = pMhSts->Priority ;
    /*
     * if any of the specified bits are set in the task status, then
     * this send is a no-op.  ignore the tapper task bit for just a moment...
     */
    if (pTNB->uwStatus & (uwStatusMask&(~MH_TAPPER_TASK)))  {
        return(TRUE) ;              /* pretend we succeeded */
    }
    /*
     * if MH_TAPPER_TASK is set, it means we're being called to add a
     * recipient which is a member of the tap distribution list.  a couple
     * of checks must be done in order to provide these semantics:
     *
     *  * a tapper does not tap its own transmissions
     *  * a directed (at the tapper) message is not duplicated
     *  * a tap list recipient can control placement of tapped messages
     *    onto its receive queue via the MH_TAPPER_TASK status bit.  if
     *    the task does not have this bit set, it does not receive
     *    tapped messages.
     *  * any queue overflows associated with tapping messages are
     *    completely ignored.
     */
    if (uwStatusMask & MH_TAPPER_TASK)  {
        if (pTNB == GpMyTNB)  {     /* trying to tap ourselves! */
            return(TRUE) ;          /* pretend we succeeded */
        }
        if ((pTNB->uwStatus&MH_TAPPER_TASK) == 0)  {
            return(TRUE) ;
        }
        if (bMhIsRecipient(pTNB,pTNL))  {   /* already a recipient */
            return(TRUE) ;          /* pretend we succeeded */
        }
    }
    rc = rMhGetTNQE(pTNB,Priority,pTNL) ;
    if (REASON(rc) == MH_QUEUED_EMPTY_FREE_POOL)  {
        if (uwStatusMask & MH_TAPPER_TASK)  {
            return(TRUE) ;          /* tapper queue overflow is benign */
        }
        /*
         * we couldn't get a TNQE for this recipient.  if this is a
         * non-TFM message, then worry about flow control and logging.
         */
        if (GpMhMonitor != NULL)  {
            fprintf(GpMhMonitor," NQ %u",pTNB->DestId) ;
        }
        /*
         * record the failed DESTID if there is enough space in the list.
         * also, if we're the TFM, set the "send receive ready" bit in
         * the status word.
         */
        if (pMh->uwNumFailDest < pMh->uwMaxFailDest)  {
            pMh->pFailDest[pMh->uwNumFailDest++] = pTNB->DestId ;
            if (pCsCvt->csflags1.uIsTFM)  {
                pTNB->uwStatus |= MH_SEND_TFM_RCV_READY ;
            }
        }
        if (ucTFMType == MHTFM_NONE)  {
            /*
             * if only one recipient, and flow control is enabled, then
             * return the overflow indication.  otherwise log error
             * and keep going.
             */
            if (uwNumRecipients == 1)  {
                if (pMh->NonGuarFlow)  {
                    *pRc = rc ;
                    return(FALSE) ;
                }
                rCsMsgPut(MH_QUEUED_EMPTY_FREE_POOL, "%s %d",
                    pTNB->sDestName,Priority) ;
            }
        }
        /*
         * this used to check for MHTFM_RELIABLE, but that seems wrong.
         * we do it for all non MHTFM_NONE types.
         */
        else  {
            *pRc = rc ;             /* remember the overflow indication */
        }
    }
    else  {                         /* we got the notification info */
        if (GpMhMonitor != NULL)  {
            fprintf(GpMhMonitor," Q %u P %u",pTNB->DestId,pTNB->MsgsPending) ;
        }
        (*pDestCount)++ ;           /* count another destination */
    }
    return(TRUE) ;
}

#ifdef PRIVATE_PROLOG
***************************************************************************
*-  Name:  rMhGatherDistList - Gather TNQEs based on distribution list.
***************************************************************************
*
*-  Description:
*       Prior to task notification, guarantee that the task notification 
*       queue entries will be available.
*
*-  Algorithm:
*
*-  Return Values:
*
*-  Revision History:
***************************************************************************
#endif

static RETCODE
rMhGatherDistList(
    DIST_LIST   *pDistList,         /* I -> distribution list to send to */
    MH_STATUS   *pMhSts,            /* I -> header */
    QUEUE       *pTNL,              /* O -> Task Notification list */    
    COUNT       *pDestCount,        /* O -> Number of tasks to notify */
    MHIO_IMPURE_DATA *pMh,          /* I -> MH impure area */
    UWORD       uwStatusMask        /* I bits to test in status mask */
){
    RETCODE     rc ;
    int i ;
    TASK_NTFCN_BLOCK    *pNtfcnBlk ;
    RETCODE     rSts = CS_RETCODE_SUCCESS ;

    for ( i = 0 ; i < pDistList->NtfcnQIndexes ; ++i )  {
        if (!CS_SUCCESS(rc = MH_GET_TNB(pDistList,i+1,pNtfcnBlk))) {
            return(rc) ;
        }
        if (!bMhAddTNQE(
            pNtfcnBlk,
            pMhSts,
            pMh,
            pDistList->NtfcnQIndexes,
            pTNL,
            pDestCount,
            &rSts,
            uwStatusMask
            ))  {
            break ;
        }
    }
    return ( rSts ) ;
} 

#ifdef PRIVATE_PROLOG
***************************************************************************
*-  Name:  rMhDestIDListToTNBList - Map list of dest ID''s to list of TNBs.
***************************************************************************
*
*-  Description:
*       Given an array of destination ID values, build a list of TNB
*       pointers, and return its length and a pointer to it.
*
*-  Algorithm:
*       FOR each entry in destination ID list LOOP
*           IF the dest ID exists and points to a distribution list
*               with one recipient THEN
*               IF the TNB is not in the list THEN
*                   Add it.
*               ENDIF.
*           ENDIF.
*       ENDFOR.
*
*-  Return Values:
*
*-  Revision History:
*-  Notes:
*       The caller assumes ownership of any non-NULL list.
***************************************************************************
#endif

static RETCODE
rMhDestIDListToTNBList(
    UWORD   uwNumDest,                  /* I -  number of DestID values */
    DESTID  *pDest,                     /* I -> DestID array */
    UWORD   *puwNumTNB,                 /* O -> number of TNB entries */
    TASK_NTFCN_BLOCK    ***pppTNB       /* O ->-> resulting TNB list */
){
    RETCODE rc ;
    int     i, j, n ;
    TASK_NTFCN_BLOCK **ppTNB ;
    DIST_LIST   *pDistList ;
    RETCODE rStatus = CS_RETCODE_SUCCESS ;

    *puwNumTNB = 0 ;                    /* no entries in list */
    *pppTNB = NULL ;                    /* and no list allocated */

    ppTNB = CS_CALLOC(uwNumDest*sizeof *ppTNB) ;   /* get the list */
    if (ppTNB == NULL)  {               /* wow - couldn't get it */
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_MEMORY)) ;
    }
    for (i=0,n=0 ; i<uwNumDest ; i++)  {    /* for each DestID */
        /*
         * map DestID to a distribution list pointer.
         */
        if (CS_SUCCESS(rc=MH_DEST_LIST(pDest[i],pDistList)))  {
            /*
             * if there is only one recipient (a task or a route probably).
             */
            if (pDistList->NtfcnQIndexes == 1)  {   /* one recipient */
                /*
                 * map recipient index (1) to a TNB pointer.
                 */
                if (CS_SUCCESS(rc=
                    MH_GET_TNB(pDistList,1,ppTNB[n]))) {  /* got TNB */
                    /*
                     * now that we know the TNB for this recipient, see if it
                     * is already in our list.  if not, add it.
                     */
                    for (j=0 ; j<n ; j++)  {    /* for each in list */
                        if (ppTNB[j] == ppTNB[n])  {    /* if in list */
                            break ;     /* then bail out */
                        }
                    }
                    /*
                     * note that we already stored the pointer at the end
                     * of the array - all we need to do is just include it
                     * in the count.
                     */
                    if (j >= n)  {      /* not found in list */
                        n++ ;           /* count new element */
                    }
                }
            }
        }
        if (!CS_SUCCESS(rc))  {         /* something was amiss */
            rStatus = rc ;              /* so remember latest bogon */
        }
    }
    if (n != 0)  {                      /* if the list is non-empty */
        *puwNumTNB = n ;                /* store number of entries in list */
        *pppTNB = ppTNB ;               /* store list pointer */
    }
    else  {
        CS_FREE(ppTNB) ;                /* drop empty list */
    }
    return(rStatus) ;
}

#ifdef PRIVATE_PROLOG
***************************************************************************
*-  Name:  rMhGatherDestIDList - Gather TNQEs based on list of DestIDs.
***************************************************************************
*
*-  Description:
*       Given an array of destination ID values, reserve the appropriate
*       TNQEs.
*
*-  Algorithm:
*
*-  Return Values:
*
*-  Revision History:
***************************************************************************
#endif

static RETCODE
rMhGatherDestIDList(
    UWORD       uwNumDest,          /* I - number of entries in destid array */
    DESTID      *pDest,             /* I -> DestID array */
    MH_STATUS   *pMhSts,            /* I -> message header */
    MHIO_IMPURE_DATA *pMh,          /* I -> MH impure data area */
    QUEUE       *pTNL,              /* O -> Task Notification list */
    COUNT       *pDestCount         /* O -> number of destinations added */
){
    int         i ;
    TASK_NTFCN_BLOCK **ppTNB ;      /* -> TNB pointer list */
    UWORD       uwNumTNB ;          /* # of entries in TNB pointer list */
    RETCODE     rc ;
    RETCODE     rStatus = CS_RETCODE_SUCCESS ;

    if (CS_SUCCESS(rc=rMhDestIDListToTNBList(
        uwNumDest,pDest,&uwNumTNB,&ppTNB)))  {
        for (i=0 ; i<uwNumTNB ; i++)  { /* for each task to be notified */
            if (!bMhAddTNQE(
                ppTNB[i],
                pMhSts,
                pMh,
                uwNumTNB,
                pTNL,
                pDestCount,
                &rStatus,
                (UWORD)MH_SEND_DISABLED
                ))  {
                break ;
            }
        }
    }
    if (ppTNB != NULL)  {           /* if a list was allocated */
        CS_FREE(ppTNB) ;            /* drop it */
    }
    return(rStatus) ;
}

#ifdef PRIVATE_PROLOG
***************************************************************************
*-  Name:  rMhGatherExclusionList - Gather TNQEs based on exclusion list.
***************************************************************************
*
*-  Description:
*       Given a message header destination, gather a list of TNQEs which
*       send to all recipients implied by the header DestID, except those
*       in the specified DestID array.
*
*-  Algorithm:
*
*-  Return Values:
*
*-  Revision History:
***************************************************************************
#endif

static RETCODE
rMhGatherExclusionList(
    UWORD       uwNumDest,          /* I - number of entries in destid array */
    DESTID      *pDest,             /* I -> DestID array */
    MH_STATUS   *pMhSts,            /* I -> message header */
    MHIO_IMPURE_DATA *pMh,          /* I -> MH impure data area */
    QUEUE       *pTNL,              /* O -> Task Notification list */
    COUNT       *pDestCount         /* O -> number of destinations added */
){
    int         i, j ;
    TASK_NTFCN_BLOCK **ppTNB ;      /* -> TNB pointer list */
    TASK_NTFCN_BLOCK *pNtfcnBlk ;   /* -> TNB under scrutiny */
    UWORD       uwNumTNB ;          /* # of entries in TNB pointer list */
    RETCODE     rc ;
    RETCODE     rStatus = CS_RETCODE_SUCCESS ;
    DIST_LIST   *pDistList ;

    /*
     * map header DestID to a distribution list.
     */
    if (!CS_SUCCESS(rc=MH_DEST_LIST(pMhSts->DestId,pDistList)))  {
        return RETURN_CODE(CS_STATUS_WARNING, REASON(rc)) ;
    }
    /*
     * map exclusion list to TNB list.
     */
    rMhDestIDListToTNBList(uwNumDest,pDest,&uwNumTNB,&ppTNB) ;
    /*
     * for each member of the header DestID distribution list, get the
     * TNB pointer, and if it is not in the exclusion list then add a TNQE
     * for it.
     */
    for (i=0 ; i<pDistList->NtfcnQIndexes ; i++)  {
        if (!CS_SUCCESS(rc = MH_GET_TNB(pDistList,i+1,pNtfcnBlk))) {
            rStatus = rc ;
            break ;
        }
        for (j=0 ; j<uwNumTNB ; j++)  {
            if (ppTNB[j] == pNtfcnBlk)  {       /* its in the list */
                break ;             /* so get out */
            }
        }
        if (j >= uwNumTNB)  {       /* if not found in exclusion list */
            if (!bMhAddTNQE(
                pNtfcnBlk,
                pMhSts,
                pMh,
                pDistList->NtfcnQIndexes,
                pTNL,
                pDestCount,
                &rStatus,
                (UWORD)MH_SEND_DISABLED
                ))  {
                break ;
            }
        }
    }
    if (ppTNB != NULL)  {           /* if a list was allocated */
        CS_FREE(ppTNB) ;            /* drop it */
    }
    return(rStatus) ;
}
    
#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rMhSend  -  Send Intertask Message Via the Message Handler
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*       #include    "mhintrnl.h"
*       #include    "csintrnl.h"
*
*       RETCODE
*       rMhSend(
*           MH_STATUS *pMhSts, /* I -> Message header. */
*           UCHAR   *pucMsg    /* I -> Message to be sent. */
*       ) ;
*
*-  Description:
*       Transfers the provided message data to the tasks indicated by the
*       destination identification.
*
*-  Algorithm:
*       Fill in ulDest and Size of the CurrentStatus block in global
*           memory.
*       IF Message should go to Tfm THEN.
*           CALL MACRO MH_DIST_LIST WITH MhTfmDestId and pDistList to get
*               the distribution list for this task.
*       ELSE.
*           CALL MACRO MH_DIST_LIST WITH DestId and pDistList to get the
*               distribution list for this task.
*       ENDIF.
*       CALL rMhPutMsg WITH pDistList, pucMsg, pMhSts, and the address of
*           pSmMsgLoc to place the message into shared memory.
*       IF rSts from rMhPutMsg is CS_SUCCESS THEN
*           CALL rMhNotify WITH pDistList, pSmMsgLoc, and pMhSts to
*               notify each destination task it has a message pending.
*       RETURN rSts.
*
*-  Implicit Inputs:
*        MhControlInfo      - provides information informing rMhSend about
*               how to send the message.
*       *pDistList          - provides information informing rMhSend about
*               where to send the message.
*        ulTaskId           - provides rMhsend with the identification
*               information for this task.
*
*-  Implicit Outputs:
*       message data        - the data the user is sending to other tasks
*               as placed in shared memory.
*       *pNtfcnBlk          - information rMhSend provides to the
*               destination task(s) indicating where in shared memory the
*               message data has been placed.
*       task notification   - an indication given to each of the
*               destination tasks it has a message pending.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:CS_REASON_UNSPECIFIED
*       Return values from MhPutMsg
*-  Messages Generated:
*       None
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
*       None
*
*-  Notes:
*       None
*
*+  Revision History:
*
***************************************************************************
#endif

extern char GpucSrcDump[] ;
extern char GpucDestDump[] ;
extern FILE *GpfArcsLog ;

#define BIT_SET(a,b)  ((a[b>>3]&(1<<(b&7)))!=0)

#if defined(MH_SM_LOCK)

RETCODE rMhSendMsg(IO_CONTROL *,MH_STATUS *,UCHAR *pucMsg) ;
    
RETCODE rMhSend(
    IO_CONTROL  *pIoControl,
    MH_STATUS   *pMhSts,
    UCHAR       *pucMsg
) {
/*
 * this jacket routine is used to lock and unlock shared memory around the
 * invokation of rMhSend (which for this implementation is renamed to
 * rMhSendMsg).
 */
    RETCODE rc ;
    
    rMhLockMhSharedMemory() ;
    rc = rMhSendMsg(pIoControl,pMhSts,pucMsg) ;
    rMhUnlockMhSharedMemory() ;
    return(rc) ;
}
#endif
    
#if defined(MH_SM_LOCK)
RETCODE
rMhSendMsg(
#else
RETCODE
rMhSend(
#endif
    IO_CONTROL          *pIoControl,    /* I -> I/O control block */
    MH_STATUS           *pMhSts,
    UCHAR               *pucMsg         /* I -> Message */
){
    DIST_LIST           *pDistList ;
    MH_SM_MAP           *pSm ;
    DEF_Q_ENTRY(QUEUE,TNL) ;            /* TNL listhead */
    QUEUE               *pTNL ;         /* init from QUEUE_INIT value */
    RETCODE             rc ;
    RETCODE             rGatherStatus = CS_RETCODE_SUCCESS ;
    RETCODE             rPutStatus ;
    OFFSET              oMessage ;
    COUNT               DestCount ;
    MH_MSG_TRAILER      *pTrailer ;
    DESTID              TfmDest ;
    COUNT               TapDestCount = 0 ;

    PTR_Q_ENTRY(pTNL,TNL) ;             /* get aligned pointer to TNL */
    QUEUE_INIT(pTNL) ;                  /* make it an empty list */
    DestCount = 0 ;                     /* no recipients yet */
    pDistList = NULL ;                  /* assume no distribution list */
    pTrailer = NULL ;                   /* assume no trailer */
    ((MHIO_IMPURE_DATA *)(pIoControl->pvProcessSpecificImpureData))->
        uwNumFailDest = 0 ;             /* no failed dests yet */
/*
 *  Check maximum message size.
 */
    if( pMhSts->uwMsgSize >  MH_MAX_MSG_SIZE )  {
        return(RETURN_CODE(CS_STATUS_WARNING,MH_MESSAGE_TOO_LONG));
    }
/*
 *  Get the shared memory base
 */
    pSm = DESTID_TO_PSHMEM(1);

#if defined(MH_SEND_SELECTIVE_LOGGING)
/*
**** start of debugging code -- SDF.
 */
    { DESTID srcid = (pMhImpure->RawDataMode ? ((MH_STATUS *)pucMsg)->SrcId :
        pMhSts->SrcId) ;

        if (BIT_SET(GpucSrcDump,srcid) ||
            BIT_SET(GpucDestDump,pMhSts->DestId))  {
            fprintf(GpfArcsLog,
                "MHSEND: Message from source %d to destination %d%s\n",
                srcid,pMhSts->DestId,
                (pMhImpure->RawDataMode ? " (Raw)" :  "")) ;
            dumper(pucMsg,uwMsgLen,0,GpfArcsLog) ;
        }
    }
/*
**** end of debugging code -- SDF.
 */
#endif
    if (GpMhMonitor != NULL)  {         /* monitoring queue depth */
        fprintf(GpMhMonitor,"%s S %u %s",
            sMhMonitorTime(),
            GMyDestId,
            sMhMonitorMsgHdr(pMhSts)
        ) ;
    }
    /*
     * this logic is a little bit hairy.  we need to build a list of
     * receivers of this message.  this takes the form of a list of Task
     * Notification Queue Entries (TNQEs).  this message could go to the TFM,
     * to a distribution list, to a distribution list with some recipients
     * excluded, or to an inclusion list (ignoring the destination ID in the
     * header).
     *
     * if the invoking task is not the TFM, and this message' TFMType
     * indicates a TFM-related message, route the message either to the
     * global TFM destination, or to a distribution list-specific
     * TFM.  in either case, the DestId field in the header is ignored.
     */
    if ((!pCsCvt->csflags1.uIsTFM) &&
        (TFM_TYPE(pMhSts->ucTFMType) != MHTFM_NONE))  {  /* route to TFM */
        switch (TFM_TYPE(pMhSts->ucTFMType))  { /* dispatch on message type */
            /*
             * downstream messages.
             */
            case MHTFM_RELIABLE:  {
                /*
                 * this message is heading downstream.  we need
                 * to use source-based routing to select the proper TFM.
                 * map the header SrcId field to a distribution list, and
                 * obtain the TFM DestId from there.  note that if we don't
                 * find the source, we bail with an error.
                 */
                if (!CS_SUCCESS(rc=MH_DEST_LIST(pMhSts->SrcId,pDistList)))  {
                    return(RETURN_CODE(CS_STATUS_WARNING,REASON(rc))) ;
                }
                TfmDest = pDistList->TFMDestId ;    /* set TFM destination */
                break ;
            }
            default:  {
                TfmDest = pSm->MhTfmDestId ;    /* set global TFM dest */
                break ;
            }
        }
        /*
         * at this point, the routing is going to be to whatever is in
         * TfmDest.  map it to a distribution list and join common code.
         */
        if (GpMhMonitor != NULL)  {
            fprintf(GpMhMonitor," TF %u",TfmDest) ;
        }
        if (!CS_SUCCESS(rc = MH_DEST_LIST(TfmDest,pDistList)))  {
            return(RETURN_CODE(CS_STATUS_WARNING,REASON(rc))) ;
        }
    }
    else  {
        /*
         * first, check if there is a trailer with either an inclusion list or
         * an exclusion list.  although we might process a trailer, we never
         * strip it from the message.  that is the job of MHRECV.  note also
         * that if we have a trailer with an unrecognized type, we ignore it,
         * for purposes of routing, but it is still transmitted.
         */
        if (pMhSts->ucTFMType & MH_MSG_TRAILER_PRESENT)  {   /* trailer! */
            pTrailer = (MH_MSG_TRAILER *)(&pucMsg[pMhSts->uwMsgSize-
                MH_MSG_TRAILER_GET_SIZE(pMhSts,pucMsg)]) ;
            switch (pTrailer->ucType)  {        /* dispatch on trailer type */
                case MH_TRAILER_DEST_INCL:  {   /* inclusion list */
                    if (GpMhMonitor != NULL)  {
                        int zz ;
                        fprintf(GpMhMonitor," I") ;
                        for (zz=0 ; zz<pTrailer->ucNumDest ; zz++)  {
                            fprintf(GpMhMonitor," %u",pTrailer->Dest[zz]) ;
                        }
                    }
                    rGatherStatus = rMhGatherDestIDList(
                        pTrailer->ucNumDest,
                        pTrailer->Dest,
                        pMhSts,
                        (MHIO_IMPURE_DATA *)
                            pIoControl->pvProcessSpecificImpureData,
                        pTNL,
                        &DestCount
                    ) ;
                    break ;
                }
                case MH_TRAILER_DEST_EXCL:  {   /* exclusion list */
                    if (GpMhMonitor != NULL)  {
                        int zz ;
                        fprintf(GpMhMonitor," E") ;
                        for (zz=0 ; zz<pTrailer->ucNumDest ; zz++)  {
                            fprintf(GpMhMonitor," %u",pTrailer->Dest[zz]) ;
                        }
                    }
                    rGatherStatus = rMhGatherExclusionList(
                        pTrailer->ucNumDest,
                        pTrailer->Dest,
                        pMhSts,
                        (MHIO_IMPURE_DATA *)
                            pIoControl->pvProcessSpecificImpureData,
                        pTNL,
                        &DestCount
                    ) ;
                    break ;
                }
                default:  {             /* unknown type */
                    if (GpMhMonitor != NULL)  {
                        fprintf(GpMhMonitor," UT %u",pTrailer->ucType) ;
                    }
                    /* fall through */
#if defined __has_attribute
#  if __has_attribute(fallthrough)
                    __attribute__ ((fallthrough));
#  endif
#endif
                }
                case MH_TRAILER_NORMAL:  {  /* normal trailer */
                    pTrailer = NULL ;   /* pretend there was no trailer */
                    break ;
                }
            }
        }
        if (pTrailer == NULL)  {        /* if no trailer processing done */
            if (!CS_SUCCESS(rc = MH_DEST_LIST(pMhSts->DestId,pDistList)))  {
                return RETURN_CODE(CS_STATUS_WARNING, REASON(rc)) ;
            }
        }
    }
    /*
     * at this point, we have:
     *
     *  pTNL        -> list of recipients (which might be empty)
     *  pDistList   -> distribution list to add to TNL, or NULL if a gather
     *                 has already been done
     *  DestCount   =  number of recipients so far (maybe zero)
     *  rGatherStatus- status from any gather operation done so far
     */
    if (pDistList != NULL)  {       /* sending to distribution list */
        rGatherStatus = rMhGatherDistList(
            pDistList,              /* I -> Tasks to notify */
            pMhSts,                 /* I -> header */
            pTNL,                   /* O -> Task Notification list */    
            &DestCount,             /* O -> Number of tasks to notify */
            (MHIO_IMPURE_DATA *)
                (pIoControl->pvProcessSpecificImpureData),
            MH_SEND_DISABLED
        ) ;
    }
    /*
     * MH tap support.  if tapping is enabled, and this task is not a
     * TFM, and this is not a TFM control message, then add the recipients
     * of the tap distribution list to the list of tasks we're sending the
     * message to.
     */
    if (GpMhTapDistList != NULL)  {
#if defined(NO_TAP_TFM)
        if ((!pCsCvt->csflags1.uIsTFM) &&
            (pMhSts->ucTFMType == MHTFM_NONE ||
             pMhSts->ucTFMType == MHTFM_RELIABLE)
        ){
#endif
            rMhGatherDistList(
                GpMhTapDistList,    /* I -> Tasks to notify */
                pMhSts,             /* I -> header */
                pTNL,               /* O -> Task Notification list */    
                &TapDestCount,      /* IO -> Number of tasks to notify */
                (MHIO_IMPURE_DATA *)
                    (pIoControl->pvProcessSpecificImpureData),
                MH_SEND_DISABLED|MH_TAPPER_TASK
                ) ;

                DestCount += TapDestCount ;

#if defined(NO_TAP_TFM)
        }
#endif
    }
    /*
     * regardless of the outcome of gathering the TNQEs, if there were some
     * destinations placed on the TNL, then call vMhPutMsg to put the message
     * into shared memory, then call rMhNotify to notify all tasks of
     * message receipt.  this needs a little explanation.
     *
     * rMhGatherTNQEs collects the "envelopes" that the message is going to
     * be delivered in from each tasks receive queue (each of the tasks
     * implied by the distribution list).  for each task that it successfully
     * takes an envelope from, it makes an entry in the TNL (Task Notification
     * List).  it might return an error indication - like "queue full", but
     * still put SOME of the tasks onto the list (depending on the TFMType of
     * message being sent, priority, etc).
     *
     * once an envelope has been taken, it MUST be either delivered to the
     * recipient, or placed back on the "pile" of available envelopes.  this
     * is the job of vMhNotify.  if there ARE any recipients in the list, we
     * call rMhPutMsg to actually store this message data into shared memory.
     * unfortunately, this call might fail due to a lack of message buffer
     * space.  in this case, oMessage will be zeroed.  when vMhNotify is
     * called, for each task in the list, it either places the message into
     * the envelope and delivers it, or (if oMessage came back zero) it
     * returns the (already taken) envelope to the pile it was originally
     * taken from.
     */
    if (DestCount != 0)  {          /* if there are some recipients */
        rPutStatus = rMhPutMsg(pucMsg,pMhSts,DestCount,&oMessage) ;
        vMhNotify(
            oMessage,               /* I -> Offset to message in SM */
            pMhSts->Priority,       /* I -> Desired priority */
            pTNL                    /* I -> Task notification list */
        ) ;
    }
    else  {
        rPutStatus = CS_RETCODE_SUCCESS ;
    }
    /*
     * if we failed to put the message into shared memory, then return
     * whatever status we got from rMhPutMsg.  otherwise return the status
     * we got from rMhGatherTNQEs.
     */
    if (CS_SUCCESS(rPutStatus))  {      /* if PutMsg worked */
        rPutStatus = rGatherStatus ;    /* use gather status */
    }
    if (GpMhMonitor != NULL)  {
        if (!CS_SUCCESS(rPutStatus))  {
            fprintf(GpMhMonitor," ER %u\n",REASON(rPutStatus)) ;
        }
        else  {
            fprintf(GpMhMonitor,"\n") ;
        }
        fflush(GpMhMonitor) ;
    }
    return(rPutStatus) ;            /* yield appropriate status */
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vMhReceiveQueueEmpty - Receive queue is empty signal.
**************************************************************************
*
*-  Description:
*       Called whenever a task attempts to read from STDMHIN and there
*       are no pending messages.  Sends an MHTFM_RECEIVE_READY message to
*       the TFM if the MH_SEND_TFM_RCV_READY flag is set in the TNB.
*
*-  Implicit inputs:
*       MH shared memory is locked (assuming locking is required).
*
*-  Return Values:
**************************************************************************
#endif

void
vMhReceiveQueueEmpty(
    void
){
    MH_STATUS Message ;
    IO_CONTROL  *pIoControl ;
    RETCODE     rc ;

    if ((GpMyTNB->uwStatus & MH_SEND_TFM_RCV_READY) == 0)  {  
        return ;                        /* no need to send receive ready msg */
    }
    /*
     * map STDMHOUT to an I/O control pointer, and if we can't then bail
     * out.  this actually is a bad thing, but don't worry about it here.
     */
    if ( (pIoControl = CsIoGetIOC(STDMHOUT)) == NULL) {
        return ;
    }
    /*
     * generate a receive ready message and launch it.
     */
    Message.uwMsgSize = 0 ;
    Message.DestId = 0 ;
    Message.SrcId = GMyDestId ;
    Message.ulSequence = 0 ;
    Message.Priority = 255 ;            /* highest priority */
    CS_UTC_TIME(Message.TimeStamp) = CS_GET_UTC_TIME ;    /* request time */
    Message.ucTFMType = MHTFM_RECEIVE_READY ;
    /*
     * this logic looks a bit wierd - clearing the bit, sending the message
     * and setting it again if the send fails - but it is proper.  consider
     * the logic of simply clearing the bit if the send is successful.  this
     * creates a race condition when the TFM fills the queue back up, and
     * sets the flag BEFORE we get control back from rMhSend[Msg]().  this
     * would result in us clearing the flag - which means we lose an
     * indication that we're supposed to send a receive ready message!
     */
    GpMyTNB->uwStatus &= ~MH_SEND_TFM_RCV_READY ;  /* turn off the flag */
    /*
     * since we already hold the lock (if there is one), don't call through
     * the standard entry point which takes out and releases the lock.
     */
#if defined(MH_SM_LOCK)
    rc = rMhSendMsg(pIoControl,&Message,(UCHAR *)"") ;   /* send the message */
#else
    rc = rMhSend(pIoControl,&Message,(UCHAR *)"") ;
#endif
    if (!CS_SUCCESS(rc))  {             /* TFM's queue was full! */
        GpMyTNB->uwStatus |= MH_SEND_TFM_RCV_READY ;  /* turn it back on */
    }
}
