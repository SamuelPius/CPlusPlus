#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rMhReceive  --  Receive an Intertask Message
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*       #include    "mhintrnl.h"
*+
*       RETCODE
*       rMhReceive(
*           UWORD   uwBfrLen,   /* I -  Size of the receive buffer. */
*           UCHAR   *pucMsg,    /* O -> Message data buffer. */
*           UWORD   *puwMsgLen  /* O -> Number of message data bytes. */
*           )
*
*-  Description:
*       Retreives the intertask message from shared memory for the user.
*
*-  Algorithm:
*       CALL MACRO MH_GET_GLOBAL_LOC for each of the following to get
*           their global memory addresses:
*               CurrentStatus       MhUser
*               MhNtfcnInfo         uwMhAstReadFlag
*       Store MhUser information for non-blocking receives.
*       CALL rCsClearEvent WITH uwNotifyEvent from pMhNtfcnInfo.
*       IF a message is pending THEN
*           CALL rMhGetMsg.
*           Set rSts to return value from rMhGetMsg.
*           Clear the pMhAstReadFlag.
*       ELSE IF this is a blocking receive THEN
*           CALL rCsWaitEvents WITH uwNotifyEvent from pMhNtfcnInfo.
*           After wait is complete, CALL rMhGetMsg.
*           Set rSts to return value from rMhGetMsg.
*           Clear the pMhAstReadFlag.
*       ELSE
*           Set rSts to CS_STATUS_ERROR:MH_NO_DATA_TO_READ.
*           Set the pMhAstReadFlag.
*       ENDIF.
*       RETURN rSts.
*
*-  Implicit Inputs:
*        message data   - as placed in shared memory by the source task.
*        MsgDataHdr     - first block of the first buffer full of message
*               data.
*        uwNotifyEvent  - event used for requesting notification of
*               received message.
*       *pNtfcnQ        - this task''s notification queue providing, in
*               particular, the shared memory address where
*                           the message has been stored.
*       *pTaskDistList  - this task''s distribution list.
*-  Implicit Outputs:
*        DestCnt        - a field in the MsgDataHdr, it is decremented to
*               indicate this task has read the message.
*        MhAstReadFlag  - set/cleared to indicate to the notification AST
*               routine whether help it does/doesn''t need to perform the
*               read of the message.  Used for non-blocking reads.
*        MhControlInfo  - provides info regarding the just read message.
*        MhUser         - user information regarding the location of the
*               read message.  Used primarily for non-blocking receives.
*       *pNtfcnQ        - this task''s notifcation queue.  Updated to
*               remove the notification info for the message just read.
*        shared memory  - if this task is the last task to read the
*               message, the buffers comprising the message are freed.
*
*   Return Values:
*       CS_STATUS_ERROR:MH_NO_DATA_TO_READ
*       rRtnVal from rMhGetMsg
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       rCsClearEvent
*       rCsWaitEvents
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

#define FB_OVERHEAD ((UCHAR *)\
                        &(pSmLoc->DataDesc.FirstBlk.ucMsgData[0]) - \
                        (UCHAR *)&(pSmLoc->DataDesc))
#define RFB_OVERHEAD ((UCHAR *)\
                        &(pSmLoc->DataDesc.FirstBlk.MsgDataHdr) - \
                        (UCHAR *)&(pSmLoc->DataDesc))

#include    <string.h>

#include    "cs.h"
#include    "mhintrnl.h"
#if defined(CS_UNIX_IO)
#include    "csintrnl.h"
#endif

#if defined(ARCS_POSIX_1)
#include <errno.h>
#endif

#ifdef NOS
#include <mem.h>
#endif

#ifdef EVL
#include    "nostrace.h"
#endif

static RETCODE
rMhGetNtfcnInfo(
    MHIO_IMPURE_DATA    *pMhGlobal, /* I -> Global memory pointer */
    OFFSET             *poFromSmBase, /* O -> Retreives notification info */
    COUNT               *pPriority 
) ;

/*
 *  Source file name, compile date & time stamp.
 */
MODULE_ID ;

RETCODE
rMhReceive(
    MHIO_IMPURE_DATA    *pMhGlobal, /* I -> Pointer to global memory. */
    UWORD               uwBfrLen,   /* I -  Size of the receive buffer. */
    UCHAR               *pucMsg,    /* O -> Message data buffer. */
    UWORD               *puwMsgLen  /* O -> # of message data bytes. */
)  {

    MH_STATUS           *pMhSts ;         
    MH_USER             *pMhUser ;        

    RETCODE              rRtnVal ;
    RETCODE              rSts       = RETURN_CODE(CS_STATUS_ERROR,
                                                  MH_DATA_READ) ;

                                                          
/*
 *  Establish local versions of certain global varaiables.
 */
    pMhSts      = &pMhGlobal->CurrentStatus ;
    pMhUser     = &pMhGlobal->MhUser ;
  
/*
 *  Keep track of user information for doing non-blocking receives.
 */
    pMhUser->pucMsg     = pucMsg ;
    pMhUser->uwBfrLen   = uwBfrLen ;
    *puwMsgLen = 0 ;                    /* assume no data transfer */
/*
 *  If a message is pending, get it.
 */
#if defined(ARCS_POSIX_1)
    CS_SET_SIGNALS(FALSE) ;             /* disable signals */
#endif
    rRtnVal = rCsClearEvent( pMhGlobal->uwNtfcnEvent ) ;
#if defined(ARCS_POSIX_1)
    CS_SET_SIGNALS(TRUE) ;              /* enable signals */
#endif
    if(!CS_SUCCESS(rRtnVal))   {        /* something wrong with clearevent */
        return rRtnVal ;                /* return it */
    }

    for ( ;; )  {                       /* forever... */
#ifdef VMS
        sys$setast(0) ;                 /* disable AST's */
#endif
#if defined(MH_SM_LOCK)
    rMhLockMhSharedMemory() ;       /* lock shared memory */
#endif
        rSts = rMhGetMsg( pMhGlobal ) ;
        if (REASON(rSts) == MH_QUEUED_ENTRY_NOT_RETURNED)  {    /* empty Q */
            vMhReceiveQueueEmpty() ;    /* signal it */
        }
#if defined(MH_SM_LOCK)
    rMhUnlockMhSharedMemory() ;     /* unlock shared memory */
#endif

        if ( REASON(rSts)!=MH_QUEUED_ENTRY_NOT_RETURNED )  {  /* if we shouldn't wait */
            break;                          /* bail from the loop */
        }
        if (GpMhMonitor != NULL)  {
            fflush(GpMhMonitor) ;
        }
        if ( pMhGlobal->FlagBlock )  {      /* if blocking receive */
#ifdef VMS
            sys$setast(1) ;                 /* enable asts */
#endif
#if defined(ARCS_POSIX_1)
        CS_SET_SIGNALS(TRUE) ;          /* enable signals */
#endif
            rSts = rCsWaitEvents( pMhGlobal->uwNtfcnEvent,CS_NULLEVENT ) ;

            if ( !CS_SUCCESS(rSts) )  {     /* if waitevents failed */
                break ;
            } /* end if of if ( !CS_SUCCESS(rSts) ) */
            rCsClearEvent(pMhGlobal->uwNtfcnEvent) ;

        } /* end if of if ( pMhGlobal->FlagBlock ) */
        else  {
            pMhGlobal->MhAstReadFlag = CS_FLAG_SET ;  /* AST does read */
            rSts = RETURN_CODE(CS_STATUS_SUCCESS, MH_NO_DATA_TO_READ) ;
            break ;

        } /* end else of if ( pMhGlobal->FlagBlock ) */

    } /* end of for ( ;; ) */

    pMhGlobal->rLastReadStatus = rSts ;

    if(RETURN_CODE(CS_STATUS_SUCCESS,MH_DATA_READ) == rSts){
        *puwMsgLen = pMhSts->uwMsgSize ;  /* store message length */
    }

    if(REASON(rSts) != MH_NO_DATA_TO_READ) {
        if(!CS_SUCCESS(rRtnVal = rCsSetEvent( pMhGlobal->uwNtfcnEvent))){
            rSts = rRtnVal ;            /* set failed status */
        }
    }

#ifdef VMS
    sys$setast(1) ;                     /* enable ast's */
#endif
#if defined(ARCS_POSIX_1)
    CS_SET_SIGNALS(TRUE) ;              /* enable signals */
#endif

    return (rSts) ;

} /* end of rMhReceive () */

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name:  rMhGetMsg  --  Get Message From Shared Memory
**************************************************************************
*
*-  Description:
*       Retreives the message from shared memory.
*
*   Algorithm:
*       CALL MACRO MH_GET_GLOBAL_LOC for each of the following to get
*           their global memory addresses:
*               CurrentStatus       MhNtfcnInfo     MhUser
*       Set rSts to CS_STATUS_SUCCESS:MH_DATA_READ.
*       CALL MhGetMsgAddr WITH pMhNtfcnInfo.
*       Set pSmloc and pFirstSmLoc to value returned from MhGetMsgAddr.
*       WHILE there is more of the message data to read LOOP
*           IF this is the first block of data to read
*               IF there is more data to read than the user buffer can
*                   hold THEN
*                   Set rSts to CS_STATUS_ERROR:MH_BFR_OFLOW.
*                   BREAK from the WHILE LOOP.
*               ENDIF.
*               Place the message data header information into pMhSts.
*               Set MsgLen in MhUser to Size from pMhSts.
*               Place the message data from the first block into
*                   pMhUser.pMsg.
*           ELSE
*               Place the message data into pMhUser.pMsg.
*           ENDIF.
*       ENDWHILE.
*       IF this is the last destination to read the message THEN
*           CALL MACRO MH_FREE_MSG WITH pFirstSmLoc.
*       ENDIF.
*       RETURN rSts.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:MH_DATA_READ  - when data has been successfully
*                                           retrieved from shared memory.
*       CS_STATUS_ERROR:MH_BFR_OFLOW    - when the buffer provided by the
*                                           user for receiving the message
*                                           is not large enough to contain
*                                           the message data.
*-  Notes:
*       CS_UNIX_IO:  CS_SET_SIGNALS() may not be called in the context
*                    of rMhGetMsg because it is called as a WaitEvent action
*                    routine.  In the future this restriction should be
*                    removed.
**************************************************************************
#endif

RETCODE
rMhGetMsg(
    MHIO_IMPURE_DATA    *pMhGlobal  /* I -> Global memory pointer */
)  {
    UWORD            uwBytesRead      = 0 ;

    UWORD            uwMaxMsgMove ;
    UWORD            uwMhStorageAmt ;

    OFFSET          oFromSmBase ;

    MSGBLK_HDR      *pFirstSmLoc ;
    MH_SM_MAP       *pMhSmBase ;
    MH_STATUS       *pMhSts ;
    MH_USER         *pMhUser ;
    MSGBLK_HDR      *pSmLoc ;
    COUNT           Priority ;
    TASK_NTFCN_BLOCK    *pNtfcnBlk ;
    DIST_LIST           *pMhTask    = pMhGlobal->pMhTaskDistList ;
    UCHAR           *pucMsg ;
    MH_MSG_TRAILER  *pTrailer ;
    RETCODE          rRtnVal ;
    RETCODE          rSts           = RETURN_CODE(CS_STATUS_SUCCESS,
                                                  MH_DATA_READ) ;

    BOOLEAN         RawDataFlag ;

/*
 *  Get the shared memory base.
 */
    pMhSmBase = pMhGlobal->pMhSharedMem ;       /* get shared memory pointer */
/*
 *  Determine the shared memory location of the message data.
 */
    if(!CS_SUCCESS(rRtnVal = 
        rMhGetNtfcnInfo( 
            pMhGlobal, 
            &oFromSmBase,
            &Priority )
        )) {
        return rRtnVal ;
    }

    pMhSts          = &pMhGlobal->CurrentStatus ;
    pMhUser         = &pMhGlobal->MhUser ;
    pucMsg          = pMhUser->pucMsg ; /* where we'll store the message */

    SHMEM_PTR(pSmLoc) = SHMEM_PTR(pFirstSmLoc) =
                      MH_SM_ADDRESS(oFromSmBase, pMhSmBase) ;

    if(!CS_SUCCESS(rRtnVal = rCsIoControl( STDMH,
                              CSIOCTL_GET(CSIOCTL_RAW_DATA_MODE),
                              0L,
                              &RawDataFlag ))) {
        return rRtnVal ;
    }
    *pMhSts = pSmLoc->DataDesc.FirstBlk.MsgDataHdr;
    if (RawDataFlag)  {
        pMhSts->uwMsgSize += sizeof (MH_STATUS) ;
    }

/*
 *  Determine the amount of message data per block.
 */
    uwMhStorageAmt    = MH_STORAGE_AMT(pSmLoc) ;

    do  {
/*
 *      If this is the first block being read, check for overflow, update
 *          the current status, and copy the message data to the user's
 *          buffer.
 */
        if ( ! uwBytesRead )  {
            pFirstSmLoc = pSmLoc ;
            if ( (INT16)(pSmLoc->DataDesc.FirstBlk.MsgDataHdr.uwMsgSize) >
                 (INT16)(pMhUser->uwBfrLen - (RawDataFlag?sizeof(MH_STATUS):0) 
                ) )  {

                /*
                 * Reinsert message at head of queue.
                 */
                if (!CS_SUCCESS(rRtnVal = MH_GET_TNB(
                                         pMhTask, 
                                         1, 
                                         pNtfcnBlk))) {
                    return rRtnVal ;
                }

                if (!CS_SUCCESS(rRtnVal = 
                    rMhPutQueuedInfo(
                        pNtfcnBlk, 
                        Priority, 
                        oFromSmBase, 
                        MH_PUTQUE_LIFO
                    )))  {
                    return rRtnVal ;
                }
                fprintf(stderr,"\007\007\007\007OVERFLOW!!\n") ;
                return RETURN_CODE(CS_STATUS_ERROR, MH_BFR_OFLOW) ;

            } /* end if of if ( pSmLoc-> ... uwMsgSize > pMhUser->uwBfrLen ) */

            memcpy(pMhSts, &pSmLoc->DataDesc.FirstBlk.MsgDataHdr,
                   sizeof(MH_STATUS)) ;

            pMhSts->uwMsgSize += (RawDataFlag ? sizeof(MH_STATUS) : 0) ;
            uwMaxMsgMove =
                (UWORD)min(pMhSts->uwMsgSize,
                            (uwMhStorageAmt - (RawDataFlag ?
                                             RFB_OVERHEAD : FB_OVERHEAD))) ;

            memcpy(pucMsg, 
                   (RawDataFlag ? 
                       (UCHAR *)&(pSmLoc->DataDesc.FirstBlk.MsgDataHdr) :
                       pSmLoc->DataDesc.FirstBlk.ucMsgData),
                   uwMaxMsgMove) ;
            pucMsg += uwMaxMsgMove ;
            uwBytesRead       += uwMaxMsgMove ;

        } /* end if of if ( ! uwBytesRead ) */

/*
 *      Otherwise, this is subsequent data.  Append it to previous message
 *          data read.
 */
        else  {
            uwMaxMsgMove = (UWORD)min((pMhSts->uwMsgSize - uwBytesRead),
                                     uwMhStorageAmt) ;
            memcpy(pucMsg, 
                   pSmLoc->DataDesc.ucMsgData,
                   uwMaxMsgMove) ;

            pucMsg += uwMaxMsgMove ;
            uwBytesRead     += uwMaxMsgMove ;

        } /* end else of if ( ! uwBytesRead ) */

        /* First Assign pSmLoc, then compare to != pMhSmBase */
    } while ( (P_SHMEM)(SHMEM_PTR(pSmLoc) = 
                        MH_SM_ADDRESS(pSmLoc->oFromSmBaseToNext,pMhSmBase)) !=
          (P_SHMEM)pMhSmBase ) ;

/*
 *  If this is the last destination to read the message, free up the
 *      shared memory used by the message.  *** NOTE:  The code for if
 *      compare to (UWORD) 0 MUST, repeat, MUST stay as it is due to
 *      reentry and timing concerns in VMS.
 *
 * S. Freyder 20-May-1997.  Actually it is simply an issue of wanting an
 *                          atomic decrement and test operation.
 */
    if ( --(pFirstSmLoc->DataDesc.FirstBlk.DestCount) ==
         (UWORD)0 )  {
        MH_FREE_MSG(oFromSmBase, pMhSmBase) ;

    } /* end if of if ( --(pFirstSmLoc->DataDesc...DestCount) == 0 ) */
/*
 * for non-raw reads with a trailer present, adjust message size
 * and TFM type, and extract position information.
 */
    if (!RawDataFlag)  {
        if (pMhSts->ucTFMType & MH_MSG_TRAILER_PRESENT)  {
            pMhSts->uwMsgSize -=
                MH_MSG_TRAILER_GET_SIZE(pMhSts,pMhUser->pucMsg) ;
            pTrailer = (MH_MSG_TRAILER *)
                (pMhUser->pucMsg+pMhSts->uwMsgSize) ;
            pMhSts->ucTFMType = TFM_TYPE(pMhSts->ucTFMType) ;
            pMhGlobal->MsgPosition = pTrailer->Position ;
            pMhGlobal->ulFence = pTrailer->ulFence ;
        }
        else  {             /* no trailer */
            pMhGlobal->MsgPosition = 0xffffffff ; /* MHTFM_INVALID_POSITION */
            pMhGlobal->ulFence = 1 ;        /* dummy fence */
        }
    }
#ifdef EVL
    vInsertTraceLog(EVC_MH_RECV,T_VARBUF(sizeof *pMhSts,pMhSts),T_END) ;
#endif
    if (GpMhMonitor != NULL)  {
        fprintf(GpMhMonitor,"%s-R %u %s P %u\n",
            sMhMonitorTime(),
            GMyDestId,
            sMhMonitorMsgHdr(pMhSts),
            GpMyTNB->MsgsPending
        ) ;
#if defined(CS_UNIX_IO) && !defined(WNT)
flush_again: ;
#endif
        fflush(GpMhMonitor) ;
        if (ferror(GpMhMonitor))  {
#if defined(CS_UNIX_IO) && !defined(WNT)
            if (errno == EINTR)  {
                clearerr(GpMhMonitor) ;
                goto flush_again ;
            }
            CS_LPRINTF("MH monitor write errno %d\n",errno) ;
#endif
            exit(2) ;
        }
    }

    return ( rSts ) ;

} /* end of rMhGetMsg () */

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name:  rMhGetNtfcnInfo  --  Get Notification Information
**************************************************************************
*
*-  Description:
*       Retrieves the shared memory address the next message to be read
*       for this task.
*
*-  Algorithm:
*       Set rRtnVal to CS_STATUS_ERROR:MH_NO_MSGS_PENDING
*       CALL MACRO MH_GET_TNB WITH pMhTask, zero for the index, and the
*           address of NtfcnBlk.
*       FOR each Priority above the minimum in NtfcnBlk LOOP
*           CALL MACRO MH_GET_QUEUE WITH the address of NtfcnBlk,
*               the current priority, and the address of NtfcnInfo.
*           IF NtfcnInfo is NOT NULL THEN
*               BREAK from the FOR LOOP.
*           ENDIF.
*       ENDFOR.
*       IF the priority is greater than zero THEN
*           RETURN MsgBlk from NtfcnInfo.
*       ELSE
*           RETURN NULL.
*       ENDIF.
*
*-  Return Values:
*       The shared memory address of the first byte of the first block of
*           message data.  If there are no messages pending, this value is
*           NULL.
*
**************************************************************************
#endif

static RETCODE
rMhGetNtfcnInfo(
    MHIO_IMPURE_DATA    *pMhGlobal, /* I -> Global memory pointer */
    OFFSET         *poFromSmBase,   /* O -> Retreives notification info */
    COUNT           *pPriority      /* O -> Priority of retrieved queue */
)  {
    COUNT                i ;

    DIST_LIST           *pMhTask    = pMhGlobal->pMhTaskDistList ;
    TASK_NTFCN_BLOCK    *pNtfcnBlk ;

    RETCODE              rRtnVal ;

    UWORD                uwReason ;
    UWORD                uwSts      = CS_STATUS_SUCCESS ;
    COUNT                PriorityFilter =pMhGlobal->PriorityFilter;



/*
 *  Get the task notification block for this task and, for each of the
 *      priorities indicated, ...
 */
    if (!CS_SUCCESS(rRtnVal = MH_GET_TNB(
                                         pMhTask, 
                                         1, 
                                         pNtfcnBlk))) {
        return rRtnVal ;
    }

    uwReason=MH_QUEUED_ENTRY_NOT_RETURNED;
    for ( i = pNtfcnBlk->PriorityCount ; i > PriorityFilter ; --i )  {

/*
 *      Get the first notification information packet from the queue for
 *      the current priority.
 *      NOTE:  As soon as there is such a packet, break out of the
 *             priority loop.
 */
        uwReason = REASON(MH_GET_QUEUE(pNtfcnBlk, i, poFromSmBase)) ;

        if ( (uwReason == MH_QUEUED_ENTRY_RETURNED) ||
             (uwReason == MH_PRIORITY_TOO_LOW) )  {
            break ; /* from for (i=NtfcnBlk.PriorityCount ; i>0 ; --i) */

        } /* end if of if ( uwReason == ENTRY_RETURNED || PRIO_TOO_LOW ) */

    } /* end of for ( i = NtfcnBlk.PriorityCount ; i > 0 ; --i ) */

        
    *pPriority = (i==PriorityFilter ? 0 : i) ;

    if ( uwReason != MH_QUEUED_ENTRY_RETURNED )  {
        *poFromSmBase = (OFFSET)0 ;
        uwSts       = CS_STATUS_ERROR ;

    } /* end if of if ( uwReason != MH_QUEUED_ENTRY_RETURNED ) */

    return ( RETURN_CODE(uwSts, uwReason) ) ;

} /* end of rMhGetNtfcnInfo () */
