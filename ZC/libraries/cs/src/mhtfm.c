#ifdef FILE_PROLOG
**************************************************************************
*- File:  mhtfm.c - Transaction File Manager routines
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       This file contains all routines specific to the transaction
*       file manager.  The purpose of the transaction file manager
*       is to support retransmission requests within the common 
*       services message handling system .
*
*+  Contents:
*- PRIVATE_PROLOG ShowCheckPoint - Show the checkpoint header structure
*- PRIVATE_PROLOG ShowRLink - Show a Reliable Link status structure
*- PRIVATE_PROLOG ShowHeader - Show a message header.
*- PRIVATE_PROLOG vEmptyRLink - Nullify the contents of an RLink status.
*- PRIVATE_PROLOG rSetBreakTimer - Set processing break timer to config value.
*- PRIVATE_PROLOG rMhTfmReadMessageBytes - Read bytes from transaction file.
*- PRIVATE_PROLOG rMhTfmReadMessageWord - Read a word from transaction file.
*- PRIVATE_PROLOG rMhTfmReadMessageHeader - Read a message header.
*- PRIVATE_PROLOG rMhTfmWaitForTFFreeSpace - Wait for fence bumps to free space
*- PRIVATE_PROLOG rReadAndForwardMessage - Retransmit the next message from disk.
*- PRIVATE_PROLOG rWriteCheckPoint - Write the checkpoint buffer to a file.
*- EXTERNAL_PROLOG rCheckPoint - Checkpoint the transaction file manager
*- PRIVATE_PROLOG rMhTfmWriteTFHead - Write a message record at TF head location
*- PRIVATE_PROLOG rMhTfmRetransmit - Handle active retransmission requests.
*- PRIVATE_PROLOG rMhTfmBumpFences - Bump overwrite fences.
*- PRIVATE_PROLOG rMhTfmReliableTransmit - Reliably transmit a message
*- PRIVATE_PROLOG rMhTfmDispatch - Read in and dispatch transaction file manager
*- PRIVATE_PROLOG rMhTfmLoop - Main Loop for Transaction File Manager
*- EXTERNAL_PROLOG rMhTfmMain - Start up Transaction File Manager
*
*+  Revision History:
**************************************************************************
#endif

#define TFM

#include <string.h>
#include <time.h>
#include <errno.h>
#include "cs.h"
#include "tptxdef.h"
#include "csintrnl.h"
#include "mhintrnl.h"
#include "mhtfmint.h"
#include "mhtfsrch.h"
#include "mhtfmint.p"

#define TFM_FORWARD_PRIORITY 1  /* priority to forward message @ head */

#define CompId MH
extern CS_CVT *pCsCvt ;         /* -> common services impure data root */

static UWORD GuwBreakDelay ;    /* retransmit timer value - in ticks */
static UWORD GuwBreakEvent ;    /* execute retransmit when this event is set */
static BOOLEAN GbBreakTimerSet = FALSE ;    /* true when the timer is active */
static BOOLEAN GbAckAllMessages = FALSE ;

static UWORD GuwAlwaysSet ;     /* event which is always set */
static UWORD GuwMhEvent ;       /* message handler read completion event */
static BOOLEAN GbMhReadPending ;    /* TRUE if MH read pending */
static UWORD GuwMinuteEvent ;   /* one minute timer event */
static UWORD GuwTFMCPEvent ;    /* checkpoint timer event */
static BOOLEAN GbMhTfmAbnormalTermination = FALSE ;

RETCODE rMhTfmLoop(void) ;

static MH_MSG_TRAILER *GpMhTfmMessageTrailer ;
/*
 * TFM1 to TFM2 gateway.
 */
#define MHTFM1_NONE              0   /* No TFM function -- normal message */
#define MHTFM1_RELIABLE          1   /* Reliable transmission */
#define MHTFM1_RETRANSMIT        2   /* Retransmit request */
#define MHTFM1_BUMP_FENCE        3   /* Update transaction file wrap fence */
#define MHTFM1_NO_RETRANSMIT     4   /* Retransmit failure signal */
#define MHTFM1_RELIABLE_RESET    5   /* Force reset of link states */
#define MHTFM1_STATE_REQUEST     6   /* Ask adjacent TFM for RLink state */
#define MHTFM1_FENCE_VIOLATION   7   /* No retransmit from before fence */
#define MHTFM1_MAXIMUM_STATE_EXCEEDED 8  /* Future state retransmission reqd */
#define MHTFM1_RETRIEVE_ARCHIVE_2     9  /* Last resort disk retrieval. */
#define MHTFM1_CANCEL_REQUEST_2  10  /* Cancel last resort disk retrieval. */
#define MHTFM1_FENCE_REQUEST     11  /* Request fence from next TFM */
#define MHTFM1_BUMP_ACK          12  /* Update transaction commit ack */
#define MHTFM1_ACK_REQUEST       13  /* Request ack from next TFM */

#define MINUTES_BETWEEN_FENCE_BUMP_CHECKS 15

#define IF_ERROR_TRACE_AND_RETURN(_err)                         \
    if (STATUS(rStatus=(_err))!=CS_STATUS_SUCCESS)  {           \
        return(rMhTfmErrorTrace(rStatus,__LINE__)) ;            \
    }

static BOOLEAN  GbTfm1Gateway = FALSE ;
static LONGWORD GlAckMinutes = 0 ;
static LONGWORD GlFenceMinutes = 0 ;
static LONGWORD GlFenceDays = 0 ;
static ULONGWORD GulSyncCacheTTL = 15 ; /* default sync cache TTL */

typedef struct _add_src_info  {
    DESTID  Id ;                /* add if src route through this ID */
    UCHAR   ucSyncType ;        /* requested sync type */
} ADD_SRC_INFO ;

typedef struct _upstream_tfm_info  {
    QUEUE Q ;                   /* linkage */
    DESTID  Id ;                /* nettalker's destid */
    UWORD   uwVersion ;         /* upstream TFM version */
#define TV_UNKNOWN  0           /* don't know what version */
#define TV_TFM1     1           /* TFM 1 */
#define TV_TFM2     2           /* TFM 2 */
} UPSTREAM_TFM_INFO ;

static DEF_Q_ENTRY(QUEUE,TfmList) ;
static QUEUE *GpTfmList ;
static DEF_Q_ENTRY(QUEUE,TfmScanList) ;
static QUEUE *GpTfmScanList ;       /* -> scan listhead */
static DEF_Q_ENTRY(QUEUE,TfmSyncMsgList) ;
static QUEUE *GpTfmSyncMsgList ;    /* -> sync message listhead */

static size_t GstTfmScanBufferSize = 1024*10 ; /* temp testing */

#define TFM_NUM_FAIL_DEST   256
static DESTID   GpMhTfmFailDest[TFM_NUM_FAIL_DEST] ;
/*
 * define CS_DLPRINTF - link CLPRINTF except enabled by datadump.
 */
#define CS_DATADUMP_DO   (CompIdTable[CompId].uDbugDump)
#define CS_DLPRINTF if (CS_DATADUMP_DO)  vCsLogPrintF
/*
 * transition macros.  remove as legacy code is converted.
 */
#define UTFHEAD ((TF_POSITION)TFHEAD)
#define FENCE(_prl)     \
    (_prl->ulFenceGoal > _prl->ulFence ? _prl->ulFenceGoal : _prl->ulFence)

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmErrorTrace - Provide error traceback.
**************************************************************************
*
*-  Description:
*       Called by IF_ERROR_TRACE_AND_RETURN macro when the RETCODE
*       indicates a non-success status.  Logs an error to the ARCS log
*       and sends an alarm if the alarm channel is configured.
*
*-  Return Values:
*       Returns the same RETCODE as was passed in.
*
**************************************************************************
#endif

static RETCODE
rMhTfmErrorTrace(
    RETCODE rc,
    int iLine
){
    CS_TFM_ERROR_LOG_TX TfmAlarm ;
    size_t stLen ;

    TfmAlarm.ulOsError = (ULONGWORD)errno ; /* capture errno ASAP */

    CS_LPRINTF("Error in mhtfm.c line %u status %u reason %u errno %lu\n",
        iLine,STATUS(rc),REASON(rc),TfmAlarm.ulOsError) ;

    if (GTfmAlarmHandle != 0)  {
        TfmAlarm.uwTxId = TX_TFM_ERROR_LINE_NOTIFICATION ;
        TfmAlarm.ulLineNumber = (ULONGWORD)iLine ;
        TfmAlarm.rc = rc ;

        rCsIoWrite(
            &TfmAlarm,
            1,
            sizeof(TfmAlarm),
            &stLen,
            GTfmAlarmHandle
        ) ;
    }

    GbMhTfmAbnormalTermination = TRUE ;

    return(rc) ;
}


static UPSTREAM_TFM_INFO *
pFindTfmInfo(
    DESTID  Id
){
    UPSTREAM_TFM_INFO *pNext ;

    pNext = (UPSTREAM_TFM_INFO *)GpTfmList ;
    while ((pNext = (UPSTREAM_TFM_INFO *)Q_GET_NEXT(pNext)) !=
        (UPSTREAM_TFM_INFO *)GpTfmList)  {
        if (pNext->Id == Id)  {             /* if the destid matches */
            return(pNext) ;                 /* yield pointer to it */
        }
    }
    return((UPSTREAM_TFM_INFO *)NULL) ;        /* sorry - not found */
}

static UWORD
uwUpstreamTfmVersion(
    DESTID  Id
){
    UPSTREAM_TFM_INFO *p ;

    if ((p=pFindTfmInfo(Id)) == NULL)  {
        return(TV_UNKNOWN) ;
    }
    return(p->uwVersion) ;
}

static RETCODE
rSetTfmVersion(
    DESTID  Id,
    UWORD   uwTfmVersion
){
    UPSTREAM_TFM_INFO *p ;

    if ((p=pFindTfmInfo(Id)) == NULL)  {
        p = calloc(1,sizeof *p) ;
        if (p == NULL)  {
            return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_INSUF_MEMORY)) ;
        }
        p->Id = Id ;
        Q_INSERT_FIFO_HEAD(GpTfmList,p) ;    /* insert in queue */
    }
    p->uwVersion = uwTfmVersion ;
    return(CS_RETCODE_SUCCESS) ;
}

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name:  rMarkEndOfTransactionFile - Mark TF with end of data marker.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*   RETCODE rMarkEndOfTransactionFile(void)
*-
*       Macro call:
*               none
*
*-  Description:
*       Write a UWORD to a location in a file.
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*
*-  Return Values:
*       All unhandled error RETCODEs
*       CS_STATUS_SUCCESS
*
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
*
*+  Revision History:
***************************************************************************
#endif

RETCODE rMarkEndOfTransactionFile(void) {
    size_t ItemsWritten;
    RETCODE rStatus =
    RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED) ;
    UWORD uwWordToWrite = END_OF_TRANSACTION_FILE;

    /*              
     *  At given file location, write given word.
     */
    IF_ERROR_TRACE_AND_RETURN( 
        rCsIoControl (
            GTFHandle,        /* I  ARCS file number */
            CSIOCTL_SEEK,       /* I  control operation */
            TFHEAD,               /* I  file position */
            SEEK_SET            /* I relative to start of file */
        )
    );
    IF_ERROR_TRACE_AND_RETURN( 
        rCsIoWrite(
            &uwWordToWrite,
            1,                  /* I size of items to write  */
            sizeof(UWORD),
            (size_t *)&ItemsWritten, /* O number of items written */
            GTFHandle             /* I transaction file   */
        )
    );
    return rStatus;
}

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name:  ShowCheckPoint -- Show the checkpoint header structure
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*   void ShowCheckPoint(void);
*-
*       Macro call:
*               none
*
*-  Description:
*       Show the checkpoint information via debug comments.
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*
*-  Return Values:
*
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
*
*+  Revision History:
***************************************************************************
#endif

void
ShowCheckPoint(
    void
){
    MH_CP_BUFFER *p = GpMhTfmCheckPoint ;
    int i ;
    MH_RLINK_STATUS *pRLink ;

    if (p)  {
        i = p->wIndexOfMinimumRLinkFenceLoc ;   /* minimum fence RLink */
        pRLink = INDEX_TO_RLINK_POINTER(i);     /* pointer to it */

        CS_CLPRINTF(
            "CP: H=%lX T=%lX F=%lX S=%lu MF=(%d:%d) Sp=%lu",
            p->lTFHead,
            p->lTFTail,
            p->lFence,
            p->ulSequence,
            pRLink->Id.Source,pRLink->Id.Destination,
            MODULO_NORMALIZE2(pRLink->lFenceLoc,TFHEAD,GlTFSize)-TFHEAD 
        ) ;
    }
    else {
        CS_CLPRINTF("Null Checkpoint pointer!");
    }
}

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name:  ShowRLink -- Show a Reliable Link status structure
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*   void ShowRLink(MH_RLINK_STATUS *p);
*-
*       Macro call:
*               none
*
*-  Description:
*        Show a Reliable Link status structure via debug comments.
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*
*-  Return Values:
*
*-  Messages Generated:
*       None
*
*-  Notes:
*
*+  Revision History:
***************************************************************************
#endif

void
ShowRLink(
    MH_RLINK_STATUS *p
){
#if 1
    if(p){
        CS_CLPRINTF(
            "(%d,%d) S(%lu,%lX) F(%lu,%lX,G%lu) t(%lX,%lX)",
            p->Id.Source,p->Id.Destination,
            p->ulState,p->lStateLoc,
            p->ulFence,p->lFenceLoc,p->ulFenceGoal,
            p->TimeRange.Start,p->TimeRange.Stop
        ) ;
    }
    else {
        CS_CLPRINTF("Null RLink pointer.");
    }
#endif
}

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name:  ShowHeader -- Show a message header.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       void ShowHeader(MH_STATUS *pm)
*-
*       Macro call:
*               none
*
*-  Description:
*       Show a message header via debug comments.
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*
*-  Return Values:
*
*-  Messages Generated:
*       None
*
*-  Notes:
*
*+  Revision History:
***************************************************************************
#endif

void
ShowHeader(
    MH_STATUS *pm
){
    if(pm){
        CS_CLPRINTF(
            "(%d,%d) S=%lu P=%d L=%d T=%02X",
            pm->SrcId,
            pm->DestId,
            pm->ulSequence,
            pm->Priority,
            pm->uwMsgSize,
            pm->ucTFMType
        );
    }
    else {
        CS_CLPRINTF("Null Message pointer.");
    }
}

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  vEmptyRLink -- Nullify the contents of an RLink status.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       void vEmptyRLink( MH_RLINK_STATUS *pRLink )
*-
*       Macro call:
*               none
*
*-  Description:
*       Indicate, via there is no data in the TF for an RLink via its status.
*       This is used when an RLink should be considered "empty", as in
*       the case where a backup fence has caught up with the that RLinks
*       most recent message in the transaction file.  (This example 
*        should only occur when the fence is forced forward by an extended
*        period of allowable overwrites and very slow or no incoming traffic 
*        on the RLink.)
*
*       The ulState is retained as an indication of the next expected 
*       sequence number for the RLink.
*       
*       
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*
*-  Return Values:
*
*-  Messages Generated:
*       None
*
*-  Notes:
*
*+  Revision History:
***************************************************************************
#endif
static void vEmptyRLink( MH_RLINK_STATUS *pRLink ){

/*  Set the RLink's file locations to -1 and all sequence numbers to 0,
    except the RLink's next expected sequence number. */
    pRLink->lStateLoc = -1 ;
    pRLink->ulFence = pRLink->ulFenceGoal = 0 ;
    pRLink->lFenceLoc = -1 ;
}


#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  vSetIndexOfMinimumRLinkFenceLoc -- in GpMhTfmCheckpoint.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       void vSetIndexOfMinimumRLinkFenceLoc(void);
*-
*       Macro call:
*               none
*
*-  Description:
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*
*-  Return Values:
*
*-  Messages Generated:
*       None
*
*-  Notes:
*
*+  Revision History:
***************************************************************************
#endif

#if 0

static void
vSetIndexOfMinimumRLinkFenceLoc(
    void
){
    UWORD uwMinimumRLinkFenceLocIndex,uwIndex;
    LONGWORD NormalizedModulusLocation1,NormalizedModulusLocation2;
    MH_RLINK_STATUS *pRLink;

/* Minimum location index defaults to 0. */
    uwMinimumRLinkFenceLocIndex=0;  
/* Make sure minimum location starts out bigger than possible. */
    NormalizedModulusLocation2 = GlTFSize+GlTFSize ;
/* FOR all RLink indexes DO */
    for( uwIndex=0 ; uwIndex<NRLINKS ; uwIndex++ ) {
/*     Maintain minimum modulus location and its index. */
        pRLink= INDEX_TO_RLINK_POINTER(uwIndex);
    if(pRLink->lStateLoc==-1){
        continue;
    }
    NormalizedModulusLocation1=MODULO_NORMALIZE2(pRLink->lFenceLoc,TFHEAD,GlTFSize);
    if( NormalizedModulusLocation1 <= NormalizedModulusLocation2 ){
        uwMinimumRLinkFenceLocIndex=uwIndex;
        NormalizedModulusLocation2=NormalizedModulusLocation1;
    }
    }
/* ENDFOR */
    GpMhTfmCheckPoint->wIndexOfMinimumRLinkFenceLoc=uwMinimumRLinkFenceLocIndex;
/* Save result in checkpoint structure for later use. */
}

#endif

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  rSetBreakTimer -- Set processing break timer to config value.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE rSetBreakTimer(void)
*-
*       Macro call:
*               none
*
*-  Description:
*       Set processing break timer to config value.
*       The break timer is mainly used in nonpreemptive operating systems
*       to let other tasks process while the TFM is busy retransmitting
*       or going through other lengthy state transitions.  On preemptive
*       operating systems, it should be set to 0 and the normal operating
*       system scheduling priorities should control the allocation of
*       system resource time.
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*
*-  Return Values:
*
*-  Messages Generated:
*       None
*
*-  Notes:
*
*+  Revision History:
***************************************************************************
#endif

static RETCODE
rSetBreakTimer(
    void
){
    RETCODE rStatus = RETURN_CODE(CS_STATUS_SUCCESS,
                                  CS_REASON_UNSPECIFIED) ; 
    /*
     * if the retransmit timer needs to be set, then set it.
     */
    if (!GbBreakTimerSet)  {
        IF_ERROR_TRACE_AND_RETURN(
            rCsSetTimer(
                GuwBreakEvent,                /* I  - event  */
                GuwBreakDelay,                /* I  - # of 10ms ticks */
                MHTFM_BREAK_TIMER_ID          /* I  - timer ID */
            )
        ) ;
        GbBreakTimerSet = TRUE ;
#ifdef DETAILED_RETRANSMIT_COMMENTS
        CS_CLPRINTF(
            "break timer started: %d ticks.",
            GuwBreakDelay
        ) ;
#endif
    }
    return rStatus ;
}

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  rMhTfmReadMessageBytes -- Read bytes from transaction file.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       rMhTfmReadMessageBytes(
*           LONGWORD lLoc,
*           void *pMessageBuffer,
*           UWORD   uwReadLength
*       )
*-
*       Macro call:
*               none
*
*-  Description:
*        Read bytes from transaction file.
*        This is just a simplified version of rCsIoRead that presumes
*        one wants to read from the transaction file.
*
*-  Implicit Inputs:
*       GTFHandle
*
*-  Implicit Outputs:
*
*-  Return Values:
*
*-  Messages Generated:
*       None
*
*-  Notes:
*
*+  Revision History:
***************************************************************************
#endif

static RETCODE                                              
rMhTfmReadMessageBytes(
    LONGWORD lLoc,
    void *pMessageBuffer,
    UWORD   uwReadLength
){
    RETCODE rStatus ;
    size_t ItemsRead;

/*  Read header of message at lLoc. */
    IF_ERROR_TRACE_AND_RETURN( 
        rCsIoControl (
            GTFHandle,              /* I  ARCS file number */
            CSIOCTL_SEEK,           /* I  control operation */
            lLoc,                   /* I  file position */
            SEEK_SET                /* IO relative to start of file */
        )
    );
    
    IF_ERROR_TRACE_AND_RETURN( 
        rCsIoRead(
            pMessageBuffer,
            uwReadLength,
            1,                      /* I number of items to read*/
            (size_t *)&ItemsRead,   /* O number of items read */
            GTFHandle               /* I transaction file */
        )
    );
    return rStatus;
}

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  rMhTfmReadMessageWord -- Read a word from transaction file.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE
*       rMhTfmReadMessageWord(
*           LONGWORD lLoc,
*           UWORD *puwMessageWord
*       )
*-
*       Macro call:
*               none
*
*-  Description:
*       Read a word from transaction file.
*       This is typically used to detect END_OF_TRANSACTION_FILE
*       thereby preventing attempts to read past the end of physical
*       file resulting from reading longer entities such as message
*       headers or entire message records (header+body).
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*
*-  Return Values:
*
*-  Messages Generated:
*       None
*
*-  Notes:
*
*+  Revision History:
***************************************************************************
#endif

static RETCODE
rMhTfmReadMessageWord(
    LONGWORD lLoc,
    UWORD *puwMessageWord
){
    RETCODE rStatus ;

    IF_ERROR_TRACE_AND_RETURN(
        rMhTfmReadMessageBytes(
            lLoc,
            puwMessageWord,
            sizeof(*puwMessageWord)
        )
    ) ;
    return rStatus;
}

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name:  rMhTfmReadMessageHeader -- Read a message header.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE
*       rMhTfmReadMessageHeader(
*           LONGWORD lLoc,
*           MH_STATUS *pMessageHeader
*       )
*-
*       Macro call:
*               none
*
*-  Description:
*       Read a message header.
*       Frequently, it is desirable to read only a message header
*       rather than the entire message record, as during searches
*       through the transaction file.  The main thing this saves is
*       stack space since space doesn''t need to be reserved for
*       the message body on the stack.  Secondarily, it saves on
*       transfers from disk, however, the transfer time (basically
*       just a memory to memory move instruction) is a miniscule 
*       compared to the overhead of going through the file system
*       interface (buffer caching etc.).
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*
*-  Return Values:
*
*-  Messages Generated:
*       None
*
*-  Notes:
*
*+  Revision History:
***************************************************************************
#endif

RETCODE
rMhTfmReadMessageHeader(
    TF_POSITION lLoc,
    MH_STATUS *pMessageHeader
){
    RETCODE rStatus ;

/*  Read header of message at lLoc. */
    IF_ERROR_TRACE_AND_RETURN( 
        rMhTfmReadMessageBytes(lLoc,pMessageHeader,sizeof(MH_STATUS))
    ) ;
    return rStatus ;
}

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  rMhTfmWaitForTFFreeSpace - Wait for fence bumps to free space
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE 
*       rMhTfmWaitForTFFreeSpace(
*           LONGWORD lSpaceNeeded
*       );
*-
*       Macro call:
*               none
*
*-  Description:
*       Wait for free space to become available in the TF before
*       processing more messages that consume space in the TF.
*
*-  Algorithm:
*   Filter out acceptance of messages that would cause TF writes.
*   Set GpSpaceNeeded to the amount of free space needed in TF to continue.
*   Save global buffers necessary to process fence bumps and retransmits.
*   CALL rMhTfmLoop.
*   Restore global buffers.
*   Set GpSpaceNeeded to 0.
*   Unset the filter.
*   RETURN CS_STATUS_SUCCESS.
*       
*
*-  Implicit Inputs:
*       Transaction file with configured name.
*       GpMhTfmCheckPoint
*
*-  Implicit Outputs:
*       Transaction file with configured name.
*       GpMhTfmCheckPoint
*
*-  Return Values:
*       All unhandled error RETCODEs
*       CS_STATUS_SEVERE:CS_REASON_UNSPECIFIED
*       CS_STATUS_SEVERE:MH_TFM_SEARCH_ERROR
*       CS_STATUS_SUCCESS
*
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
*       This routine is kind of tricky in that it calls the main
*       loop of the TFM recursively.  This has all sorts of ramifications
*       and dangers, but most derive from 2 considerations:  1) global
*       variables that must be saved and restored on entry and exit
*       to the recursion and 2) the size of the stack on NOS (or other
*        operating systems where the stack is preallocated and can 
*        overflow).
*
*       A more formally correct design would have the globals
*       *RtMessage and *RtBody saved and restored at their point of 
*       usage rather than here.  The only problem with this is
*       these buffers are allocated from the heap and therefore
*       to allocate and deallocate everytime one enters or leaves
*       rMhTfmRetransmit would be prohibitively expensive.
*
*+  Revision History:
***************************************************************************
#endif

static RETCODE 
rMhTfmWaitForTFFreeSpace(
       LONGWORD lSpaceNeeded
)   {
    RETCODE rStatus =
    RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED) ;
/*  Save rMhTfmLoop loop variables. */
    MH_STATUS   *pMhTfmMessage =   GpMhTfmMessage ;
    UCHAR       *pMhTfmBody    =   GpMhTfmBody;
    MH_STATUS   *pMhTfmRtMessage=  GpMhTfmRtMessage ;
    UCHAR       *pMhTfmRtBody  =   GpMhTfmRtBody ;
    UWORD       uwMhTfmTerminate =   GwMhTfmTerminate;
    CS_TFM_ALARM_TX TfmAlarm;
    size_t      ItemsWritten;

/*
*/

/*  Filter out acceptance of messages that would cause TF writes. */
    rCsIoControl(STDMHIN,CSIOCTL_SET(CSIOCTL_FILTER),1,0);

    GlSpaceNeeded = lSpaceNeeded;

    CS_MSG_BEGIN
        0,
        "WAITING FOR %ld BYTES.",GlSpaceNeeded
    CS_MSG_END;
    if (GTfmAlarmHandle!=0)  {
        TfmAlarm.uwTxId = TX_TFM_ALARM;
        TfmAlarm.uwAlarmType = TFM_TRANS_FILE_OVERFLOW ;
        rCsIoWrite(
            &TfmAlarm,
            1,
            sizeof(TfmAlarm),
            &ItemsWritten,
            GTfmAlarmHandle
        );
    }


/*  Process filtered messages and RLink states. */
    IF_ERROR_TRACE_AND_RETURN(rMhTfmLoop());

    CS_CLPRINTF("DONE WAITING FOR FREE SPACE.");
#if 0
    if (GTfmAlarmHandle!=0)  {
        TfmAlarm.uwTxId = TX_TFM_ALARM;
        TfmAlarm.uwAlarmType = ???
        rCsIoWrite(
            &TfmAlarm,
            1,
            sizeof(TfmAlarm),
            &ItemsWritten,
            GTfmAlarmHandle
        );
    }
#endif

    GlSpaceNeeded = 0;

/*  Stop filtering. */
    rCsIoControl(STDMHIN,CSIOCTL_SET(CSIOCTL_FILTER),0,0);

/* Restore main loop variables. */
    GpMhTfmMessage  = pMhTfmMessage ;
    GpMhTfmBody     = pMhTfmBody ;
    GpMhTfmRtMessage= pMhTfmRtMessage ;
    GpMhTfmRtBody   = pMhTfmRtBody ;
    GwMhTfmTerminate = uwMhTfmTerminate ;

    return rStatus;
}

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  rMhTfmAssertRLink -- Check RLink consistency with assertions.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*   RETCODE
*   rMhTfmAssertRLink(
*       MH_RLINK_STATUS *pRLink
*   )
*
*-
*       Macro call:
*               none
*
*-  Description:
*       Given an RLink status and checkpoint buffer, check its
*       internal consistency by asserting various relations between
*       file pointers and sequence numbers that should hold.
*       If any do not hold, log a message to that effect and cause
*       the TFM to terminate processing at that point.
*
*-  Algorithm:
*       RETURN CS_STATUS_SUCCESS.
*       
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*
*-  Return Values:
*
*-  Notes:
*       None
*
*+  Revision History:
***************************************************************************
#endif

static RETCODE
rMhTfmAssertRLink(
    MH_RLINK_STATUS *pRLink
){

#define MAX(x,y) (x>y?x:y)
#define S pRLink->ulState
#define SL pRLink->lStateLoc
#define F pRLink->ulFence
#define FL pRLink->lFenceLoc
#define FG pRLink->ulFenceGoal

    if (pRLink->lStateLoc != -1)  {

        TFM_ASSERT( S>=FENCE(pRLink) ,pRLink);
    
        TFM_ASSERT( F<=FG || FG==0 ,pRLink);

    }
    return RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED);
}    

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  rWriteCheckPoint -- Write the checkpoint buffer to a file.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE 
*       rWriteCheckPoint(void)
*
*-
*       Macro call:
*               none
*
*-  Description:
*       Write the checkpoint buffer to a checkpoint file.
*       Include 32-bit checksum.
*
*-  Algorithm:
*       RETURN CS_STATUS_SUCCESS.
*       
*
*-  Implicit Inputs:
*       GCPHandle
*
*-  Implicit Outputs:
*
*-  Return Values:
*
*-  Notes:
*       None
*
*+  Revision History:
***************************************************************************
#endif

static RETCODE 
rWriteCheckPoint(void){
    RETCODE rStatus =
    RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED) ;
    size_t ItemsWritten;

    CHECKSUM = ulCheckSum32(
        (UCHAR *)GpMhTfmCheckPoint,
        CPSIZE_WO_CHECKSUM
    );

/*          Write GpMhTfmCheckPoint to checkpoint file. */
    IF_ERROR_TRACE_AND_RETURN( 
        rCsIoControl (GCPHandle,CSIOCTL_SEEK,0L,SEEK_SET)
    );

    IF_ERROR_TRACE_AND_RETURN( 
        rCsIoWrite(
            GpMhTfmCheckPoint,
            1,
            CPSIZE,
            (size_t *)&ItemsWritten,
            GCPHandle
        )
    );
    return rStatus;
}

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  rCheckPoint - Checkpoint the transaction file manager
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "mhtfmint.h"
*+
*       RETCODE 
*       rCheckPoint(
*                   void
*       );
*
*-
*       Macro call:
*               none
*
*-  Description:
*       Checkpoint the current transaction file manager.
*       This will write out the checkpoint buffer, toggle
*       the checkpoint file pointer and cancel the checkpoing
*       timer if it is set.
*
*       NOTE:  Currently this is an external routine because
*       cttfmcpo.c references it.  cttfmcpo.c should probably
*       be referencing rWriteCheckPoint instead which is currently
*       a private routine.
*
*-  Algorithm:
*       RETURN CS_STATUS_SUCCESS.
*       
*
*-  Implicit Inputs:
*       Transaction file with configured name.
*       GpMhTfmCheckPoint
*
*-  Implicit Outputs:
*       Checkpoint file
*       GpMhTfmCheckPoint
*
*-  Return Values:
*       All unhandled error RETCODEs
*       CS_STATUS_SUCCESS
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       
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
***************************************************************************
#endif

RETCODE 
rCheckPoint(
        void
){
    RETCODE rStatus ;

    IF_ERROR_TRACE_AND_RETURN(rWriteCheckPoint());

    /*
     *  Flush all buffers for TF and CPF.
     */
    IF_ERROR_TRACE_AND_RETURN( 
        rCsIoControl (
            GCPHandle,              /* I  ARCS file number          */
            CSIOCTL_FLUSH,          /* I  control operation         */
            0L,                     /* I  file position             */
            NULL                    /* IO relative to start of file */
        )
    );
    IF_ERROR_TRACE_AND_RETURN( 
        rCsIoControl (
            GTFHandle,              /* I  ARCS file number          */
            CSIOCTL_FLUSH,          /* I  control operation         */
            0L,                     /* I  file position             */
            NULL                    /* IO relative to start of file */
        )
    );
    IF_ERROR_TRACE_AND_RETURN(
        rCsIoControl(
            GCPHandle,
            CSIOCTL_COMMIT_FILE,
            0,
            NULL
        )
    ) ;
    IF_ERROR_TRACE_AND_RETURN(
        rCsIoControl(
            GTFHandle,
            CSIOCTL_COMMIT_FILE,
            0,
            NULL
        )
    ) ;
    /*
     * Toggle check point file
     */
    GCPHandle = (GCPHandle == GCPHandle1 ? GCPHandle2 : GCPHandle1) ;
    GpMhTfmCheckPoint->ulSequence++;    /* Next checkpoint version */

    if (GbCPSet)  {
        IF_ERROR_TRACE_AND_RETURN(
            rCsCancelTimer(
            MHTFM_CP_TIMER_ID       /* I  - timer ID */
            )
        ) ;
        GbCPSet = FALSE;
    }

    GbNeedCP = FALSE;
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED));
}

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  vRLinkTransit -- Advance an RLink triad state if possible.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       void vRLinkTransit(
*               ULONGWORD *pulState,
*               LONGWORD *plLoc,
*               ULONGWORD *pulStateGoal,
*               LONGWORD lMessageLoc,
*               MH_RLINK_STATUS *pRLink
*       ) 
*-
*       Macro call:
*               none
*
*-  Description:
*       Advance an RLink triad state if possible.
*       A message has been read from the transaction file.  
*       This routine tests a given RLink triad to see if its state
*       can be transitioned toward its goal state based on the 
*       contents of that message.
*
*       See mhtfmint.h for a more formal discussion of triads.
*
*       A triad consists of a current sequence number, a goal
*       sequence number and a file location.  The term "state"
*       is the combination of all three variables in the triad.
*       If any of them must change for any reason, this is a
*       state transition.  At times, the term "state" will be used
*       interchangeably with "sequence number" but this is merely
*       a shorthand for the "database state", which the sequence number
*       represents on a per RLink basis.
*
*-  Algorithm:
*   IF goal is nonzero THEN 
*       IF loc is beyond current THEN 
*           IF message sequence # <= goal state THEN 
*               Set state and loc to message''s 
*               IF message sequence equals the goal state THEN 
*                   Terminate search for goal. 
*               ENDIF. 
*           ENDIF. 
*       ENDIF. 
*   ENDIF. 
*
*-  Notes:
*
*+  Revision History:
***************************************************************************
#endif

static void
vRLinkTransit(
    ULONGWORD *pulState,
    LONGWORD *plLoc,
    ULONGWORD *pulStateGoal,
    LONGWORD lMessageLoc,
    MH_RLINK_STATUS *pRLink,
    LONGWORD lNextLoc
){

/*  IF goal is nonzero THEN */
    if(*pulStateGoal!=0){

/*      IF message read is at least the current loc THEN */
        if(
                MODULO_NORMALIZE2(lMessageLoc,TFHEAD,GlTFSize)
            >=
                MODULO_NORMALIZE2(*plLoc,TFHEAD,GlTFSize)
        ) {

/*          IF message sequence # <= goal state THEN */
            if(GpMhTfmRtMessage->ulSequence <= *pulStateGoal){

                CS_CLPRINTF("DOING TRANSIT HELP.");
                ShowRLink(pRLink);
                
/*              Set state and loc to message's */
                *plLoc = lMessageLoc;
                *pulState = GpMhTfmRtMessage->ulSequence;


/*              IF message sequence equals the goal state THEN */
                if(*pulState == *pulStateGoal){

/*                  Terminate search for goal. */
                    *pulStateGoal = 0;

/*              ELSE */
                }else{

/*                  Transit to next message in transaction file. */
                (*plLoc) = lNextLoc;
                *pulState = 0;

/*              ENDIF.*/
                }
                CS_CLPRINTF("Did transit help.");
                ShowRLink(pRLink);

/*          ELSE IF We've overshot the goal THEN */                
            } else if(lMessageLoc == *plLoc) {
                CS_CLPRINTF("Restarting search from TFTAIL.");
                *pulState = 0;
                *plLoc = TFTAIL;
/*          ENDIF. */
            }
/*      ENDIF. */
        }

/*  ENDIF. */
    }
}

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  rRLinkTransitHelp -- Try helping an RLinks triads.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE rRLinkTransitHelp(
*           MH_RLINK_STATUS *pRLink,
*           LONGWORD lMessageLoc
*       ) 
*-
*       Macro call:
*               none
*
*-  Description:
*       Given a message header and its rlink status, see if the message can
*       help transit any of the triads in the given rlink status.
*
*-  Algorithm:
*
*
*-  Notes:
*
*+  Revision History:
***************************************************************************
#endif

static RETCODE
rRLinkTransitHelp(
    MH_RLINK_STATUS *pRLink,
    LONGWORD lMessageLoc,
    LONGWORD lNextLoc
) {
    RETCODE rStatus =
    RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED) ;

    vRLinkTransit(
        &(pRLink->ulFence),
        &(pRLink->lFenceLoc),
        &(pRLink->ulFenceGoal),
        lMessageLoc,
        pRLink,
        lNextLoc
    );
    return rStatus;
}

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  rMhTfmLocHelp - Help various triads based on location just read.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE 
*       rMhTfmLocHelp
*               LONGWORD lLoc,         /* IO TF location of currentmessage*/
*           );
*-
*       Macro call:
*               none
*
*-  Description:
*       Given a transaction file location
*       variable, and a sequence number, help various triads
*       advance their states if their file location matches or
*       the sequence number could be advanced.
*
*
*-  Algorithm:
*       RETURN CS_STATUS_SUCCESS.
*       
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*
*-  Return Values:
*       All unhandled error RETCODEs
*       CS_STATUS_SEVERE:CS_REASON_UNSPECIFIED
*       CS_STATUS_SEVERE:MH_TFM_SEARCH_ERROR
*       CS_STATUS_SUCCESS
*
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
*
*+  Revision History:
***************************************************************************
#endif

static RETCODE
rMhTfmLocHelp (
    LONGWORD lLoc
){
    RETCODE rStatus =
    RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED) ;
    LONGWORD lNextLoc;
    MH_RLINK_STATUS *pRLink;
    int i;
    static BOOLEAN bBogusBoolean = FALSE;
    BOOLEAN bAtEOTF;
    UWORD uwMsgSize;

/*  IF we're not at the newest data already THEN */
    bAtEOTF = GpMhTfmRtMessage->uwMsgSize == END_OF_TRANSACTION_FILE ;
    if( 
        (INT16)(uwMsgSize=GpMhTfmRtMessage->uwMsgSize) >= 0 || bAtEOTF
    ){

/*      See if any RLinks can benefit from knowledge of this message. */
        if(bAtEOTF){
            lNextLoc = 0;
        }else{
            if(uwMsgSize > MH_MAX_MSG_SIZE){
               IF_ERROR_TRACE_AND_RETURN(
                   RETURN_CODE(
                       CS_STATUS_ERROR,
                       MH_MESSAGE_TOO_LONG
                   )
                );
            }
            lNextLoc = lLoc+uwMsgSize+sizeof(MH_STATUS);
        }
        for(i= 0 ;i<NRLINKS;i++){
            pRLink= INDEX_TO_RLINK_POINTER(i);
            if(
                GpMhTfmRtMessage->SrcId == pRLink->Id.Source &&
            GpMhTfmRtMessage->DestId == pRLink->Id.Destination
            ) {
                CS_CLPRINTF("Before transit help.");
                if(pRLink->lStateLoc!=-1){
                    ShowRLink(pRLink);
                   IF_ERROR_TRACE_AND_RETURN(
                       rRLinkTransitHelp(pRLink,lLoc,lNextLoc)
                   );
                }
            } else {
                if(pRLink->ulFenceGoal && pRLink->lFenceLoc==lLoc){
                    pRLink->lFenceLoc = lNextLoc;
                    pRLink->ulFence = 0;
                    CS_CLPRINTF("HELPED FENCE");
                    ShowRLink(pRLink);
                }
            }
        }
    }
    else{

/*      Log and return MH_TFM_FIND_ERROR.    */
        pRLink = NULL ;
        TFM_ASSERT(bBogusBoolean,pRLink);
    }
    return rStatus;
}



#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmSendRaw - Send a Raw message on STDMHOUT
**************************************************************************
*
*-  Description:
*       Given a message header pointer, send the header and data via
*       STDMHOUT.  Assumes it is in raw mode.
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rMhTfmSendRaw(
    MH_STATUS   *pMsg
){
    size_t      stLen ;

    return(rCsIoWrite(pMsg,1,sizeof *pMsg+pMsg->uwMsgSize,&stLen,STDMHOUT)) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmScanRetransmit - Retransmit a message during a scan.
**************************************************************************
*
*-  Description:
*       During a scan operation, this routine is called each time a
*       message whose RLink is found in the scan list is encountered.
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rMhTfmScanRetransmit(
    TF_SCAN_CONTROL *pScan,
    MH_STATUS   *pMsg,
    MH_RLINK_STATUS *pRLink
){
    MH_MSG_TRAILER *pTrailer ;

    memcpy(GpMhTfmRtMessage,pMsg,sizeof *pMsg+pMsg->uwMsgSize) ;
    pMsg = GpMhTfmRtMessage ;
    pTrailer = (MH_MSG_TRAILER *)
        (((char *)&pMsg[1])+pMsg->uwMsgSize) ;
    pTrailer->Position = pScan->BufPosition ;   /* set file position */
    pTrailer->ulFence = FENCE(pRLink) ;         /* set fence sequence # */
    pTrailer->ucType = MH_TRAILER_DEST_INCL ;   /* inclusion list */
    pTrailer->ucNumDest = 1 ;                   /* one destination in list */
    pTrailer->Dest[0] = pScan->RLSyncMsg.ReqDestId ;    /* set dest id */
    /*
     * update message size in header to include trailer, and
     * store the trailer size in the trailer.
     */
    pMsg->uwMsgSize += MH_MSG_TRAILER_SET_SIZE(pTrailer) ;
    pMsg->ucTFMType |= MH_MSG_TRAILER_PRESENT ;

    return(rMhTfmSendRaw(pMsg)) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vMhTfmBytesFromHead - Compute distance between TFHEAD and positon.
**************************************************************************
*
*-  Description:
*       Given a TF_POSITION value, compute a new TF_POSITION value which
*       contains a count of the number of bytes the head would have to
*       advance in order to reach the specified position.
*
*-  Return Values:
**************************************************************************
#endif

static void
vMhTfmBytesFromHead(
    TF_POSITION     *pPosition,             /* I -> position */
    TF_POSITION     *pHeadBytes             /* O -> resulting count */
){
    if (*pPosition >= TFHEAD)  {            /* beyond head */
        *pHeadBytes = (*pPosition)-TFHEAD ; /* compute distance */
    }
    else  {                                 /* below head */
        *pHeadBytes = (GlTFSize-TFHEAD)+(*pPosition) ;
    }
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: iMhTfmComparePositions - Compare two positions in TF.
**************************************************************************
*
*-  Description:
*       Given two TF positions, determine the relationship in terms of
*       age.  Positions below TFHEAD are newer than those that are
*       above TFHEAD.
*
*-  Return Values:
**************************************************************************
#endif

static int
iMhTfmComparePositions(
    TF_POSITION     *pPosA,
    TF_POSITION     *pPosB
){
    TF_POSITION DistA ;
    TF_POSITION DistB ;

    vMhTfmBytesFromHead(pPosA,&DistA) ;
    vMhTfmBytesFromHead(pPosB,&DistB) ;
    if (DistA < DistB)  {                   /* A older than B */
        return(-1) ;
    }
    else if (DistA > DistB)  {
        return(1) ;
    }
    return(0) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vMhTfmUpdateScanCounts - Update RLink scan counts.
**************************************************************************
*
*-  Description:
*       Given a TF_SCAN_CONTROL, modify the scan counts of the RLinks
*       associated with the scan.
*
*-  Return Values:
**************************************************************************
#endif

static void
vMhTfmUpdateScanCounts(
    TF_SCAN_CONTROL *pScan,
    BOOLEAN bStarting
){
    int     i ;
    MH_RLINK_STATUS *pRLink ;
    MH_RLINK_SYNC_INFO *pSync ;

    pSync = pScan->RLSyncMsg.RLScan ;
    for (i=0 ; i<pScan->RLSyncMsg.uwNumRLinks ; i++,pSync++)  {
        pRLink = INDEX_TO_RLINK_POINTER(i) ;
        if (bStarting)  {
            if (pSync->Position)  {
                pRLink->uwActiveScans++ ;
            }
        }
        else if (pRLink->uwActiveScans > 0)  {
            if (pSync->Position)  {
                pRLink->uwActiveScans-- ;
            }
        }
    }
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmGetRouteDest - Get routing destination for a DestId.
**************************************************************************
*
*-  Description:
*       Given a destination ID, map it to the DestID of the TNB to which
*       this message would be routed if a message were sent to it.
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rMhTfmGetRouteDest(
    DESTID  DestId,                         /* I - dest ID to be mapped */
    DESTID  *pRouteId                       /* O -> target dest ID */
){
    RETCODE             rc ;
    DIST_LIST           *pDistList ;
    TASK_NTFCN_BLOCK    *pTNB ;

    *pRouteId = 0 ;                         /* an invalid destid */
    if (CS_SUCCESS(rc=MH_DEST_LIST(DestId,pDistList)))  {
        if (pDistList->NtfcnQIndexes == 1)  {   /* one recipient */
            if (CS_SUCCESS(MH_GET_TNB(pDistList,1,pTNB)))  {
                CS_CLPRINTF("Dest %d routes through %d",DestId,pTNB->DestId) ;
                *pRouteId = pTNB->DestId ;
            }
        }
        else  {
            rc = RETURN_CODE(CS_STATUS_WARNING,MH_NOT_TASK) ;
        }
    }
    return(rc) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: bMhTfmIsRoutedTo - Indicate whether DESTID routes to specified one.
**************************************************************************
*
*-  Description:
*       Given a DESTID, return a T/F indication of whether a message
*       sent to that DESTID would be routed to the specified DESTID.
*
**************************************************************************
#endif

static BOOLEAN
bMhTfmIsRoutedTo(
    DESTID  DestId,                         /* I - dest ID to be checked */
    DESTID  RouteId                         /* I - target dest ID */
){
    RETCODE             rc ;
    DIST_LIST           *pDistList ;
    TASK_NTFCN_BLOCK    *pTNB ;
    int                 i ;

    if (CS_SUCCESS(rc=MH_DEST_LIST(DestId,pDistList)))  {
        for (i=1 ; i<=pDistList->NtfcnQIndexes ; i++)  {
            MH_GET_TNB(pDistList,i,pTNB) ;
            if (pTNB->DestId == RouteId)  { /* we found it */
                return(TRUE) ;
            }
        }
    }
    return(FALSE) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmAddIfSrcRoute - Add RLink if source routes to specified dest.
**************************************************************************
*
*-  Description:
*       Adds specified RLink to the sync message if the source route for
*       the RLink is via the specified destination.
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rMhTfmAddIfSrcRoute(
    TF_SCAN_CONTROL *pScan,                 /* I -> scan control info */
    void    *pvParam,                       /* I -> Dest ID */
    int     iRLink,                         /* I  - RLink index */
    MH_RLINK_SYNC_INFO *pInfo               /* O -> scan info to fill in */
){
    // unused parameters
    (void)pScan;

    ADD_SRC_INFO        *pAddSrcInfo = pvParam ;
    MH_RLINK_STATUS     *pRLink = INDEX_TO_RLINK_POINTER(iRLink) ;
    DESTID              DestId ;

    if (CS_SUCCESS(rMhTfmGetRouteDest(pRLink->Id.Source,&DestId)))  {
        if (DestId == pAddSrcInfo->Id)  {   /* an RLink of interest! */
            /*
             * this RLink matches the search criteria, add it to
             * the list.  add either fence or state, depending on
             * requested sync type.
             */
            pInfo->Id = pRLink->Id ;    /* copy link ID */
            if (pAddSrcInfo->ucSyncType == TFSC_FENCE)  {
                pInfo->Position = MHTFM_POSITION_UNKNOWN ;
                pInfo->ulSequence = FENCE(pRLink) ;
            }
            else  {
                pInfo->Position = pRLink->UpTFPosition ;    /* position */
                pInfo->ulSequence = pRLink->ulState ;
            }
            pScan = NULL ;              /* quiet compiler */
            return(CS_RETCODE_SUCCESS) ;
        }
    }
    /*
     * if we get here, either there was a bad problem, or we aren't interested
     * in this RLink for the current purpose.
     */
    return(RETURN_CODE(CS_STATUS_WARNING,CS_REASON_UNSPECIFIED)) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmAddSyncFwdFail - Add RLink for forwarding at head failure.
**************************************************************************
*
*-  Description:
*       Adds all RLinks to the specified sync.
*
*-  Implicit inputs:
*       GpMhTfmMessage
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rMhTfmAddSyncFwdFail(
    TF_SCAN_CONTROL *pScan,                 /* I -> scan control info */
    void    *pvParam,                       /* I -> Dest ID */
    int     iRLink,                         /* I  - RLink index */
    MH_RLINK_SYNC_INFO *pInfo               /* O -> scan info to fill in */
){
    // unused parameter
    (void)pScan;

    MH_RLINK_STATUS     *pRLink = INDEX_TO_RLINK_POINTER(iRLink) ;
    DESTID              DestId = *((DESTID *)pvParam) ;

    pInfo->Id = pRLink->Id ;                /* copy RLink Id */
    pInfo->Position = FALSE ;               /* no retransmit */
    if (bMhTfmIsRoutedTo(pRLink->Id.Destination,DestId))  {
        pInfo->ulSequence = pRLink->ulState ;
    }
    else  {                                 /* doesn't route through here */
        pInfo->ulSequence = 0 ;             /* track sequence numbers though */
        pScan = NULL ;                      /* quiet compiler */
    }
    return(CS_RETCODE_SUCCESS) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmScanStop - Stop a scan operation.
**************************************************************************
*
*-  Description:
*       Given a TF_SCAN_CONTROL, perform the operations required to
*       stop the scan.  If the scan is already stopped, this function is
*       mostly a no-op - except that it still performs error masking.
*
*-  Return Values:
*       Whatever return codes are passed in, modified by the masking logic.
**************************************************************************
#endif

static RETCODE
rMhTfmScanStop(
    TF_SCAN_CONTROL *pScan,
    RETCODE     rc
){
    if (pScan->RLSyncMsg.uwNumRLinks != 0)  {   /* scan is active */
        vMhTfmUpdateScanCounts(pScan,FALSE) ;   /* decrement scan counters */
        CS_DLPRINTF("-SCAN SSL %08lX TFH %08lX SEL %08lX ER %u\n",
            pScan->ScanStart,
            TFHEAD,
            pScan->BufPosition+((TF_POSITION)pScan->stBufferUsed-
                (TF_POSITION)pScan->stBufferIndex),
            REASON(rc)
        ) ;
        CS_DLPRINTF("-RD %u TS %lu ARL %d\n",
            pScan->RLSyncMsg.ReqDestId,
            pScan->ulNumRetransmit,
            pScan->stActiveRLinks
        ) ;
        /*
         * zero out the RLink count in the scan control.  scans are never
         * started unless the count is non-zero, and this serves as a flag to
         * ScanPropagate that this scan is done.  it also guarantees that
         * if this routine is called again, that the scan counts will not
         * be decremented again (even though a check in UpdateScanCounts
         * does ensure they don't count through zero).
         */
        pScan->RLSyncMsg.uwNumRLinks = 0 ;      /* scan is finished */
    }
    switch (REASON(rc))  {
        /* insert any reason codes you want to mask here. */
        /*
         * a find error is the most common result of a bogus scan starting
         * position.  we ignore this so that the TFM does not die in this
         * case.  
         */
        case MH_TFM_FIND_ERROR:  {
            rc = CS_RETCODE_SUCCESS ;
            break ;
        }
    }
    return(rc) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vMhTfmScanAbortRoute - Abort scan for specified downstream route.
**************************************************************************
*
*-  Description:
*       Given a DestId (like a NetTalker DestId), abort any
*       scan whose requestor is either this DestId, or whose requestor
*       routes through this DestId.
*
*-  Return Values:
**************************************************************************
#endif

static void
vMhTfmScanAbortRoute(
    DESTID      RouteId                 /* Id to abort */
){
    TF_SCAN_CONTROL *pScan ;
    TF_SCAN_CONTROL *pScanNext ;
    DESTID      RouteDestId ;           /* DestId of scan downstream route */
    BOOLEAN     bRemove ;

    pScanNext = (TF_SCAN_CONTROL *)Q_GET_NEXT(GpTfmScanList) ;
    while (pScanNext != (TF_SCAN_CONTROL *)GpTfmScanList)  {
        pScan = pScanNext ;                 /* entry we'll scrutinize */
        pScanNext = (TF_SCAN_CONTROL *)Q_GET_NEXT(pScan) ;
        bRemove = FALSE ;
        if (pScan->RLSyncMsg.ReqDestId == RouteId)  {
            bRemove = TRUE ;
        }
        else  {
            if (CS_SUCCESS(rMhTfmGetRouteDest(
                pScan->RLSyncMsg.ReqDestId,&RouteDestId)))  {
                if (RouteDestId == RouteId)  {
                    bRemove = TRUE ;
                }
            }
        }
        if (bRemove)  {
            Q_REMOVE_FIFO_HEAD(Q_GET_PREV(pScan),&pScan) ;
            rMhTfmScanStop(pScan,RETURN_CODE(CS_STATUS_SUCCESS,
                CS_REASON_ABORT)) ;         /* stop the scan */
            vMhTfmScanFree(pScan) ;         /* drop the info */
        }
    }
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vMhTfmAddScansToTrailer - Add scan requestors to trailer.
**************************************************************************
*
*-  Description:
*       Given an RLink pointer and a trailer pointer, go through the list
*       of active scans and for each scan that includes this RLink, add
*       the scan requestor''s dest ID to the DestID list in the specified
*       trailer.  Note that any destinations already listed in the trailer
*       are not removed, nor are they duplicated.
*
*-  Return Values:
**************************************************************************
#endif

static void
vMhTfmAddScansToTrailer(
    MH_RLINK_STATUS *pRLink,                /* I -> RLink */
    MH_MSG_TRAILER  *pTrailer               /* IO-> trailer */
){
    int     i ;
    TF_SCAN_CONTROL *pScan ;
    RLINK_INDEX     RLinkIndex = RLINK_POINTER_TO_INDEX(pRLink) ;

    pScan = (TF_SCAN_CONTROL *)GpTfmScanList ;
    while ((pScan=(TF_SCAN_CONTROL *)Q_GET_NEXT(pScan)) !=
        (TF_SCAN_CONTROL *)GpTfmScanList)  {
        /*
         * if the RLink is part of this scan, and if it is enabled for
         * retransmission, then add it to the Dest array in the trailer.
         */
        if (RLinkIndex < pScan->RLSyncMsg.uwNumRLinks)  {   /* in the scan */
            /*
             * if this RLink is active in this scan, include it.
             */
            if (pScan->RLSyncMsg.RLScan[RLinkIndex].Position)  {
                /*
                 * active scan for this RLink, add DestId to trailer if it
                 * is not already there.
                 */
                for (i=0 ; i<pTrailer->ucNumDest ; i++)  {
                    if (pTrailer->Dest[i] ==
                        pScan->RLSyncMsg.ReqDestId)  {  /* in there */
                        break ;
                    }
                }
                if (i >= pTrailer->ucNumDest)  {    /* not found in list */
                    pTrailer->Dest[pTrailer->ucNumDest++] =
                        pScan->RLSyncMsg.ReqDestId ;
                }
            }
        }
    }
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: pMhTfmScanFindRequestor - Find scan for specified requestor.
**************************************************************************
*
*-  Description:
*       Find the first scan list entry whose requestor DESTID matches
*       the specified one.
*
*-  Return Values:
*       Pointer to first matching entry, or NULL if no match.
**************************************************************************
#endif

static TF_SCAN_CONTROL *
pMhTfmScanFindRequestor(
    DESTID      RequestorID
){
    TF_SCAN_CONTROL *pScan ;

    for (pScan=Q_GET_NEXT(GpTfmScanList) ;
        pScan != (TF_SCAN_CONTROL *)GpTfmScanList ;
        pScan=Q_GET_NEXT(pScan))  {
        if (pScan->RLSyncMsg.ReqDestId == RequestorID)  {
            return(pScan) ;
        }
    }
    return(NULL) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vMhTfmScanAbortRequestor - Abort scan for specified requestor.
**************************************************************************
*
*-  Description:
*       Given a DESTID, abort any active scan with matching requestor ID.
*       Assumes this routine is always called before starting a scan, so
*       only the first matching entry is deleted.  note that the scan
*       control structures are actually "owned" by ScanPropagate(), but
*       we can assume ownership by removing from the list.  this routine
*       is only called prior to initiation of a new scan.  although we
*       currently delete only the first entry, pretend we could delete
*       more than one to allow for future expansion.
*
*-  Return Values:
**************************************************************************
#endif

static void
vMhTfmScanAbortRequestor(
    DESTID      RequestorID,
    UCHAR       ucSyncType
){
    TF_SCAN_CONTROL *pScan ;
    TF_SCAN_CONTROL *pScanNext ;

    pScanNext = (TF_SCAN_CONTROL *)Q_GET_NEXT(GpTfmScanList) ;
    while (pScanNext != (TF_SCAN_CONTROL *)GpTfmScanList)  {
        pScan = pScanNext ;                 /* entry we'll scrutinize */
        pScanNext = (TF_SCAN_CONTROL *)Q_GET_NEXT(pScan) ;
        if (pScan->RLSyncMsg.ReqDestId == RequestorID &&
            pScan->ucSyncType == ucSyncType)  {
            Q_REMOVE_FIFO_HEAD(Q_GET_PREV(pScan),&pScan) ;
            rMhTfmScanStop(pScan,RETURN_CODE(CS_STATUS_SUCCESS,
                CS_REASON_ABORT)) ;         /* stop the scan */
            vMhTfmScanFree(pScan) ;         /* drop the info */
            break ;
        }
    }
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vMhTfmScanAbortRLink - Abort all scans for specified RLink.
**************************************************************************
*
*-  Description:
*       Given an RLink pointer, locate the associated distribution list
*       and for each recipient, call vMhTfmScanAbortRoute with the
*       DESTID of that recipient.
*
*-  Return Values:
**************************************************************************
#endif

static void
vMhTfmScanAbortRLink(
    MH_RLINK_STATUS     *pRLink
){
    RETCODE             rc ;
    DIST_LIST           *pDistList ;
    TASK_NTFCN_BLOCK    *pTNB ;
    int                 i ;

    if (CS_SUCCESS(rc=MH_DEST_LIST(pRLink->Id.Destination,pDistList)))  {
        for (i=1 ; i<=pDistList->NtfcnQIndexes ; i++)  {
            MH_GET_TNB(pDistList,i,pTNB) ;
            vMhTfmScanAbortRoute(pTNB->DestId) ;
        }
    }
}

#if defined(SCAN_DEBUG)

static void
vMhTfmShowScanQueue(
    void
){
    TF_SCAN_CONTROL *pScan ;
    TF_SCAN_CONTROL *pScanNext ;

    pScanNext = (TF_SCAN_CONTROL *)Q_GET_NEXT(GpTfmScanList) ;
    while (pScanNext != (TF_SCAN_CONTROL *)GpTfmScanList)  {
        pScan = pScanNext ;                 /* entry we'll scrutinize */
        pScanNext = (TF_SCAN_CONTROL *)Q_GET_NEXT(pScan) ;
        CS_CLPRINTF("Scan @ %p reqId = %d\n",pScan,
            pScan->RLSyncMsg.ReqDestId) ;
    }
}

#endif

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vMhTfmAdvanceHead - Advance head and abort scans as necessary.
**************************************************************************
*
*-  Description:
*       Given a byte count, advance TFHEAD that many bytes and check if
*       any scans need to be terminated because the head has run across
*       the end of their scan buffers.
*
*-  Return Values:
**************************************************************************
#endif

static void
vMhTfmAdvanceHead(
    size_t  stBytes                         /* I  - bytes to advance head */
){
    TF_SCAN_CONTROL *pScan ;
    TF_SCAN_CONTROL *pScanNext ;
    TF_POSITION NewHead ;
    TF_POSITION BufEnd ;

    NewHead = TFHEAD+stBytes ;              /* compute new head position */
    pScanNext = (TF_SCAN_CONTROL *)Q_GET_NEXT(GpTfmScanList) ;
    while (pScanNext != (TF_SCAN_CONTROL *)GpTfmScanList)  {
        pScan = pScanNext ;
        pScanNext = (TF_SCAN_CONTROL *)Q_GET_NEXT(pScan) ;
        BufEnd = pScan->BufPosition+((TF_POSITION)pScan->stBufferUsed-
                    (TF_POSITION)pScan->stBufferIndex) ;
        /*
         * if the buffer end position is between TFHEAD and NewHead,
         * then we must abort this scan.  note that we also
         * include the LEOF marker size in this computation - because
         * WriteTfHead appends the LEOF to every write.  note too that the
         * low end of the check is not inclusive - because a scan doesn't
         * read across the head and so it is common for the end of the buffer
         * to be positioned at the head.
         */
        if (UTFHEAD < BufEnd &&
            BufEnd <= (NewHead+(TF_POSITION)sizeof (UWORD)))  {
            Q_REMOVE_FIFO_HEAD(Q_GET_PREV(pScan),&pScan) ;
            CS_LPRINTF("Scan @ %08lX..%08lX overtaken by Head @ %08lX",
                pScan->ScanStart,BufEnd,NewHead) ;
            rMhTfmScanStop(pScan,RETURN_CODE(CS_STATUS_SUCCESS,
                CS_REASON_ABORT)) ;         /* stop the scan */
            vMhTfmScanFree(pScan) ;         /* drop the info */
        }
    }
    TFHEAD = NewHead ;                      /* update the head */
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmScanMessage - Handle a message encountered during a scan.
**************************************************************************
*
*-  Description:
*       Given a TF_SCAN_CONTROL, and a message pointer, process the
*       message.
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rMhTfmScanMessage(
    TF_SCAN_CONTROL *pScan,
    MH_STATUS       *pMsg
){
    RETCODE         rStatus = CS_RETCODE_SUCCESS ;
    MH_RLINK_STATUS *pRLink ;
    RLINK_INDEX     RLinkIndex ;
    MH_RLINK_SYNC_INFO  *pSync ;

    pRLink = pFindRLink(pMsg->SrcId,pMsg->DestId) ;
    if (pRLink == NULL)  {          /* ouch!  bogus RLink */
        rStatus = RETURN_CODE(CS_STATUS_ERROR,MH_TFM_FIND_ERROR) ;
    }
    else  {
        /*
         * see if this RLink is part of this scan.
         */
        RLinkIndex = RLINK_POINTER_TO_INDEX(pRLink) ;
        if (RLinkIndex < pScan->RLSyncMsg.uwNumRLinks)  {   /* in scan */
            /*
             * yes, it is the scan we're involved in, see if the sequence
             * number is the correct one.  if so, and if this RLink is
             * actually in retransmit, call the processing routine.
             * if not in retransmit, or if message processing was
             * successful, advance the sequence number.
             */
            pSync = &pScan->RLSyncMsg.RLScan[RLinkIndex] ;
            /*
             * see if we're at or above the goal.
             */
            if (pMsg->ulSequence >= pSync->ulSequence)  {
                /*
                 * if we're above the goal, set the goal to where we are now.
                 */
                if (pMsg->ulSequence > pSync->ulSequence)  {
                    pSync->ulSequence = pMsg->ulSequence ;
                }
                if (pSync->Position)  {
                    rStatus = (*(pScan->rProcessMsg))(pScan,pMsg,pRLink) ;
                    if (CS_SUCCESS(rStatus))  {
                        pScan->ulNumRetransmit++ ;
                    }
                }
                else  {
                    rStatus = CS_RETCODE_SUCCESS ;
                }
                /*
                 * if all went well with the processing of this message,
                 * then bump the sequence number.
                 */
                if (CS_SUCCESS(rStatus))  {     /* message was processed */
                    pSync->ulSequence++ ;
                    /*
                     * see if we've reached the current state for this
                     * RLink.  if so, turn off the scan if it was on.
                     * note that we will still continue to track sequence
                     * numbers for this RLink - assuming we hit some more
                     * transactions for it before the scan ends.
                     */
                    if (pSync->ulSequence == pRLink->ulState)  {
                        if (pSync->Position)  { /* scan was active */
                            pSync->Position = FALSE ;   /* now inactive */
                            pScan->stActiveRLinks-- ;   /* discount it */
                            /*
                             * precaution - don't let RLink scan count
                             * decrement through zero.
                             */
                            if (pRLink->uwActiveScans > 0)  {
                                pRLink->uwActiveScans-- ;
                            }
                        }
                    }
                }
            }
        }
    }
    return(rStatus) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: bMhTfmMessagePending - T/F indication of STDMHIN message pending.
**************************************************************************
*
*-  Description:
*       Returns a T/F indication of whether there is a message waiting on
*       STDMHIN.  Note that we are as conservative as possible - any error
*       condition causes a TRUE return, or if there is no read pending
*       we return a TRUE indication.
*
*-  Return Values:
**************************************************************************
#endif

static BOOLEAN
bMhTfmMessagePending(
    void
){
    RETCODE rc ;

    if (GbMhReadPending)  {
        /*
         * this might look strange, but it is absolutely correct.  some
         * implementations only set the event when you call rCsWaitEvents.
         * since we don't want to stall, we include AlwaysSet which guarantees
         * that if GuwMhEvent is clear, that we will still return from
         * WaitEvents immediately.
         */
        rCsWaitEvents(GuwMhEvent,GuwAlwaysSet,CS_NULLEVENT) ;
        if (CS_SUCCESS(rc=rCsClearEvent(GuwMhEvent)))  {
            switch (REASON(rc))  {
                case CS_REASON_EVENT_WAS_CLEAR:  {  /* nothing yet */
                    return(FALSE) ;
                }                
                case CS_REASON_EVENT_WAS_SET:  {
                    /*
                     * set the event so that the main loop will know that it
                     * has a message pending.
                     */
                    rCsSetEvent(GuwMhEvent) ;       /* keep it set */
                }
            }
        }
    }
    return(TRUE) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmTfScanContinue - Continue a scan operation.
**************************************************************************
*
*-  Description:
*       Given a TF_SCAN_CONTROL, perform the operations required to
*       continue the scan.  If the scan is finished, remove it from the
*       scan list.
*
*       BufPosition         - current TF.DAT position of Buffer[BufferIndex]
*       StartPosition       - original scan start position
*       stBufferSize        - allocated size of buffer
*       stBufferUsed        - number of bytes in the buffer
*       stBufferIndex       - current index into buffer
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rMhTfmScanContinue(
    TF_SCAN_CONTROL *pScan
){
    MH_STATUS       *pMsg ;
    RETCODE         rStatus = CS_RETCODE_SUCCESS ;
    size_t          stLen ;
    TF_POSITION     ReadPosition ;
    BOOLEAN         bMessageProcessed ;

    rSetBreakTimer() ;                  /* make sure we do it again! */

    CS_CLPRINTF(
        "Scan %5d %p @ %08lX",
        pScan->RLSyncMsg.ReqDestId,pScan,pScan->BufPosition
    ) ;
        
    bMessageProcessed = FALSE ;

    while (!bMessageProcessed)  {
        /*
         * as long as there are "message length length" bytes in the
         * buffer, keep on truckin.
         */
        while ((pScan->stBufferIndex+sizeof pMsg->uwMsgSize) <=
            pScan->stBufferUsed)  {
            CS_CLPRINTF("Scan @ %08lX H=%08lX",pScan->BufPosition,TFHEAD) ;
            pMsg = (MH_STATUS *)&pScan->pucBuffer[pScan->stBufferIndex] ;
            if (pMsg->uwMsgSize == END_OF_TRANSACTION_FILE)  {  /* LEOF! */
                /*
                 * time to wrap.  this is very simple, just reset everything
                 * and bail from the loop.  note that although there is
                 * a sliding LEOF at TFHEAD, we will never see that here
                 * because we never read across TFHEAD.
                 */
                pScan->stBufferUsed = 0 ;       /* nothing in buffer */
                pScan->stBufferIndex = 0 ;      /* start of buffer */
                pScan->BufPosition = 0 ;        /* start of file */
                CS_CLPRINTF("Wrapping") ;
                break ;                         /* go do a read */
            }
            stLen = sizeof *pMsg+pMsg->uwMsgSize ;
            /*
             * perform some validation on what should now be a good message
             * in the buffer.
             */
            if (stLen > (MH_MAX_MSG_SIZE+sizeof (MH_STATUS)))  { /* too big! */
                return(rMhTfmScanStop(pScan,RETURN_CODE(CS_STATUS_SUCCESS,
                    MH_MESSAGE_TOO_LONG))) ;
            }
            /*
             * if we have a complete message in the buffer, process it.
             */
            if ((pScan->stBufferIndex+stLen) <= pScan->stBufferUsed)  {
                if (pMsg->ucTFMType != MHTFM_RELIABLE ||    /* bad type, or */
                    pMsg->Priority != TFM_PRIORITY)  {  /*  bad priority */
                    return(rMhTfmScanStop(pScan,RETURN_CODE(CS_STATUS_SUCCESS,
                        MH_TFM_FAILED_ASSERT))) ;
                }
                rStatus = rMhTfmScanMessage(pScan,pMsg) ;
                if (!CS_SUCCESS(rStatus))  {
                    return(rStatus) ;
                }
                bMessageProcessed = TRUE ;
                pScan->stBufferIndex += stLen ; /* advance beyond msg */
                pScan->BufPosition += stLen ;   /* advance position */
#if 0
                /*
                 * if we're not supposed to scan all the way to TFHEAD, then
                 * check if we've arrived at the stopping position, and if
                 * so, stop the scan.
                 */
                if (pScan->ScanStop != MHTFM_POSITION_UNKNOWN)  {
                    if (pScan->BufPosition == pScan->ScanStop)  {
                        return(rMhTfmScanStop(pScan,CS_RETCODE_SUCCESS)) ;
                    }
                }
#endif
            }
            else  {
                break ;                     /* partial message */
            }
        }
        /*
         * at this point, we've exhausted the current buffer.  copy any partial
         * message up to the beginning of the buffer, update Used,
         * and Index, then read another chunk.
         */
        if (pScan->stBufferIndex < pScan->stBufferUsed)  {  /* partial msg */
            memcpy(pScan->pucBuffer,&pScan->pucBuffer[pScan->stBufferIndex],
                pScan->stBufferUsed-pScan->stBufferIndex) ;
        }
        pScan->stBufferUsed = pScan->stBufferUsed-pScan->stBufferIndex ;
        pScan->stBufferIndex = 0 ;
        /*
         * if we're at TFHEAD, the scan is finished.
         */
        ReadPosition = pScan->BufPosition+pScan->stBufferUsed ;
        CS_CLPRINTF("RP=%08lX BP=%08lX H=%08lX",ReadPosition,
            pScan->BufPosition,TFHEAD) ;
        if (ReadPosition == TFHEAD)  {      /* we've reached newest data */
            return(rMhTfmScanStop(pScan,CS_RETCODE_SUCCESS)) ;
        }
        /*
         * at this point, we are ready to read another chunk of the TF into
         * Buffer[Used] from TF position ReadPosition for length
         * Size-Used.  note that this seek needs to be offset
         * from BufPosition by Used bytes because BufPosition is now
         * the position of Buffer[0] and we're reading into Buffer[Used].
         */
        IF_ERROR_TRACE_AND_RETURN( 
            rCsIoControl(GTFHandle,CSIOCTL_SEEK,ReadPosition,SEEK_SET)
        ) ;
        /*
         * if we're below TFHEAD, make sure we don't read across it. otherwise
         * make sure we don't read beyond EOF.
         */
        stLen = pScan->stBufferSize-pScan->stBufferUsed ;   /* read length */
        if (ReadPosition < TFHEAD)  {       /* if we're below the head */
            if ((TFHEAD-ReadPosition) < (TF_POSITION)stLen)  {
                stLen = TFHEAD-ReadPosition ;
                CS_CLPRINTF("Read %d @ %08lX H=%08lX",stLen,
                    ReadPosition,TFHEAD) ;
            }
        }
        else if ((TF_POSITION)stLen > (GlTFSize-ReadPosition))  {
            stLen = GlTFSize-ReadPosition ;     /* truncate read */
        }
        /*
         * remember - we've already checked to see if ReadPosition was at
         * TFHEAD.  if stLen is now zero, it means we were reading at a
         * point above the head, and we've run all the way to EOF without
         * finding an LEOF marker.  one might argue that we should just
         * wrap at this point, but we're going to stop the scan instead.
         */
        if (stLen == 0)  {              /* bad news */
            CS_LPRINTF("Potential missing TF LEOF") ;
            return(rMhTfmScanStop(pScan,CS_RETCODE_SUCCESS)) ;
        }
        rStatus = rCsIoRead(
            &pScan->pucBuffer[pScan->stBufferUsed],
            1,
            stLen,
            (size_t *)&stLen,
            GTFHandle
        ) ;
        if (!CS_SUCCESS(rStatus))  {
            CS_LPRINTF("Read error @ %08lX len %d H=%08lX S=%08lX",
                pScan->BufPosition+pScan->stBufferUsed,
                pScan->stBufferSize-pScan->stBufferUsed,
                TFHEAD,GlTFSize
            ) ;
            break ;                         /* this is trouble */
        }
        pScan->stBufferUsed += stLen ;      /* accumulate bytes used */
#if 0
        if (bMhTfmMessagePending())  {      /* sorry - gotta go! */
            CS_CLPRINTF("Stalling due to pending msg.") ;
            break ;
        }
#endif
    }

    return(rStatus) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmScanPropagate - Propagate active scans.
**************************************************************************
*
*-  Description:
*       Call rMhTfmScanContinue for each active scan.
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rMhTfmScanPropagate(
    BOOLEAN bAllScans
){
    RETCODE         rStatus = CS_RETCODE_SUCCESS ;
    TF_SCAN_CONTROL *pScan ;
    TF_SCAN_CONTROL *pLastEntry ;
    UWORD           uwNumActiveScans ;
    UWORD           uwNumStalledScans ;
    BOOLEAN         bBail ;

    for (;;)  {
        uwNumActiveScans = 0 ;
        uwNumStalledScans = 0 ;
        pLastEntry = (TF_SCAN_CONTROL *)Q_GET_PREV(GpTfmScanList) ;
        bBail = FALSE ;
        while (Q_REMOVE_FIFO_HEAD(GpTfmScanList,&pScan))  {
            rStatus = rMhTfmScanContinue(pScan) ; /* continue scanning */
            if (MHTFM_TRANSCIENT_MH_ERROR(rStatus))  {
                rStatus = CS_RETCODE_SUCCESS ;  /* mask the error */
                uwNumStalledScans++ ;       /* count a stalled scan */
            }
            /*
             * if the scan is still active and there was no error indication,
             * then insert at the tail.  otherwise stop the scan and free it.
             */
            if (pScan->RLSyncMsg.uwNumRLinks != 0 &&
                CS_SUCCESS(rStatus))  {     /* if scan still active */
                Q_INSERT_FIFO_TAIL(GpTfmScanList,pScan) ; /* insert at tail */
                uwNumActiveScans++ ;        /* count number active */
            }
            else  {                         /* scan is finished */
                rStatus = rMhTfmScanStop(pScan,rStatus) ; /* stop the scan */
                vMhTfmScanFree(pScan) ;     /* drop it */
            }
            if (!CS_SUCCESS(rStatus))  {    /* something bad */
                bBail = TRUE ;
                break ;
            }
            if (bMhTfmMessagePending())  {  /* message is waiting */
                bBail = TRUE ;
                break ;
            }
            if (!bAllScans)  {              /* if not to do all scans */       
                bBail = TRUE ;
                break ;
            }
            if (pScan == pLastEntry)  {     /* if all pending scans done */
                break ;
            }
        }
        if (bBail)  {                       /* we're finished */
            break ;
        }
        if (uwNumActiveScans == 0)  {       /* no scans remain */
            break ;
        }
        if (uwNumActiveScans == uwNumStalledScans)  {   /* all stalled */
            break ;                         /* bail out */
        }
    }
    return(rStatus) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmTfScan - Begin a scan operation.
**************************************************************************
*
*-  Description:
*       Given a TF_SCAN_CONTROL, perform the operations required to
*       initiate and continue the scan.  note well - once the scan
*       has been put on the scan list, ownership of the scan control
*       structures is implicitly passed to ScanPropagate().
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rMhTfmTfScan(
    TF_SCAN_CONTROL *pScan,
    RETCODE         (*rProcessMsg)(
        TF_SCAN_CONTROL *,MH_STATUS *,MH_RLINK_STATUS *)
){
    pScan->BufPosition = pScan->ScanStart ;     /* set buffer position */
    pScan->HeadStart = TFHEAD ;                 /* remember head at SOS */
    pScan->rProcessMsg = rProcessMsg ;          /* set msg processor */
    vMhTfmUpdateScanCounts(pScan,TRUE) ;        /* increment scan counts */
    CS_DLPRINTF(
        "+SCAN SSL %08lX TFH %08lX RD %u NRL %u ARL %d\n",
        pScan->ScanStart,pScan->HeadStart,
        pScan->RLSyncMsg.ReqDestId,
        pScan->RLSyncMsg.uwNumRLinks,pScan->stActiveRLinks
    ) ;
    Q_INSERT_FIFO_HEAD(GpTfmScanList,pScan) ;   /* put at start of list */
    return(rMhTfmScanPropagate(FALSE)) ;        /* continue the scan */
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmScanStartPosition - Find starting scan position.
**************************************************************************
*
*-  Description:
*       Given an RLink pointer and a desired sequence number, determine
*       the best starting position at which to begin a search for the
*       specified sequence number.  Uses the RLink date index.
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rMhTfmScanStartPosition(
    MH_RLINK_STATUS *pRLink,                /* I -> RLink */
    ULONGWORD   ulSequence,                 /* I -  goal sequence # */
    time_t      TimeNow,                    /* I -  current time */
    TF_POSITION *pPosition,                 /* O -> starting position */
    DATEIDX_T   **ppDateIndexUsed           /* O ->-> date index entry used */
){
    int     i ;
    ULONGWORD ulDayNow ;
    DATEIDX_T   *pDI ;

    ulDayNow = DAYS(TimeNow) ;          /* get today's day */
    for (i=0 ; i<INDEX_DAYS ; i++)  {   /* loop backwards in time */
        pDI = &pDateIndex(pRLink)[(ulDayNow-i)%INDEX_DAYS] ;
        if (pDI->Position == MHTFM_POSITION_UNKNOWN)  {
            continue ;                  /* ignore invalid entry */
        }
        /*
         * this index entry is valid, if the message we're looking for is
         * newer than that reflected in this index entry, then this is the
         * entry we want.  if the requestor specified a starting position,
         * then use that position as the starting position, otherwise use
         * the position from this index entry as the starting position.
         */
        if (pDI->ulSequence <= ulSequence)  {   /* bingo! */
            if (*pPosition == MHTFM_POSITION_UNKNOWN)  {
                *pPosition = pDI->Position ;    /* set position */
                *ppDateIndexUsed = pDI ;
            }
            return(CS_RETCODE_SUCCESS) ;    /* success */
        }
    }
    *pPosition = TFTAIL ;               /* no hit on dateindex - use TFTAIL */
    return(CS_RETCODE_SUCCESS) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmScanUpdateStartPosition - Update starting scan position.
**************************************************************************
*
*-  Description:
*       Given an RLink pointer, a scan list entry, and a current starting
*       position, modify the starting position to ensure that messages
*       implied by this scan list entry can be retrieved by the scan.
*       If the requestor specifys an explicit starting position, it is only
*       used if there is an applicable date index entry for the requested
*       sequence number.
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rMhTfmScanUpdateStartPosition(
    TF_SCAN_CONTROL *pScan,                 /* IO -> scan control */
    MH_RLINK_STATUS *pRLink,                /* I -> RLink in checkpoint */
    MH_RLINK_SYNC_INFO *pInfo,              /* I -> RLink scan info */
    MH_RLINK_SYNC_INFO *pSync,              /* I -> RLink sync info */
    TF_POSITION     *pStartPos              /* IO-> scan starting position */
){
    RETCODE rc ;
    DATEIDX_T   *pDateIndexUsed = NULL ;

    rc = rMhTfmScanStartPosition(
        pRLink,
        pInfo->ulSequence,
        pScan->RequestTime,
        &pInfo->Position,
        &pDateIndexUsed
        ) ;
    if (!CS_SUCCESS(rc))  {
        return(rc) ;
    }
    /*
     * adopt new start point if this position is below the current one.
     * remember which RLink sync entry and which date index entry we used.
     */
    if (iMhTfmComparePositions(&pInfo->Position,pStartPos) < 0)  {
        *pStartPos = pInfo->Position ;      /* set new earlier start point */
        pScan->pOldestRLinkSync = pSync ;   /* remember associated sync */
        pScan->pDateIndexUsed = pDateIndexUsed ;    /* and date index */
    }
    return(CS_RETCODE_SUCCESS) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmAddSyncRLink - Add sync msg RLink to scan RLink list.
**************************************************************************
*
*-  Description:
*       This routine is called once for each RLink we know.  it populates
*       the scan information with sequence numbers from the associated
*       sync message, or if the RLink is not part of the scan, with a zero
*       sequence number.
*       The Position member changes meaning here.  On input, it is a
*       possible scan starting location, on output it is the retransmission
*       enabled flag for the scan.
*
*-  Return Values:
*       CS_RETCODE_SUCCESS if the RLink was added
*       CS_STATUS_WARNING if the RLink was unknown or already in sync.
**************************************************************************
#endif

static RETCODE
rMhTfmAddSyncRLink(
    TF_SCAN_CONTROL *pScan,                 /* I -> scan control info */
    void    *pvParam,                       /* I -> unused */
    int     iRLink,                         /* I  - RLink index */
    MH_RLINK_SYNC_INFO *pInfo               /* O -> scan info to fill in */
){
    // unused parameter
    (void)pInfo;
    
    MH_RLINK_STATUS *pRLink ;
    RLINK_SYNC_MSG *pMsg = pvParam ;
    MH_RLINK_SYNC_INFO *pSync ;             /* -> sync entry in sync msg */
    MH_RLINK_SYNC_INFO *pScanSync ;         /* -> sync entry in scan */
    int     i ;

    if (iRLink == 0)  {                     /* first call */
        /*
         * we want to preset the scan starting point to the newest position
         * in the file - which is TFHEAD-1.  we need to do it circularly
         * though, so worry about the TFHEAD == 0 case.  also, keep a copy
         * of this position around in BufPosition so we can check later to
         * see if we didn't compute a good start point - TFHEAD-1 is certainly
         * an invalid scan start position!
         */
        if (TFHEAD != 0)  {
            pScan->ScanStart = TFHEAD-1 ;   /* start just below head */
        }
        else  {
            pScan->ScanStart = GlTFSize ;   /* wrap */
        }
        pScan->BufPosition = pScan->ScanStart ; /* save for later compare */
        /*
         * this time value is used so that we get a consistent time
         * throughout the start point computation logic that needs the
         * current time in order to align the rightmost edge of the
         * dateindex window.
         */
        pScan->RequestTime = CS_GET_UTC_TIME ;  /* remember current time */
    }
    pScanSync = &pScan->RLSyncMsg.RLScan[iRLink] ;
    /*
     * compute RLink pointer from index, and search sync message for a
     * matching RLink.
     */
    pRLink = INDEX_TO_RLINK_POINTER(iRLink) ;
    pScanSync->Id = pRLink->Id ;            /* copy RLink Id to scan sync */
    for (i=0, pSync=pMsg->RLScan ; i<pMsg->uwNumRLinks ;
        i++, pSync++)  {
        if (pSync->Id.Source == pRLink->Id.Source &&
            pSync->Id.Destination == pRLink->Id.Destination)  { /* found it */
            pScanSync->ulSequence = pSync->ulSequence ;
            pScanSync->Position = pSync->Position ;
            break ;
        }
    }
    /*
     * if not found in SYNC request, disable scanning for this RLink.
     */
    if (i >= pMsg->uwNumRLinks)  {          /* RLink not part of SYNC req. */
        pScanSync->ulSequence = 0 ;         /* zero sequence number */
        pScanSync->Position = FALSE ;       /* turn off retransmit */
    }
    /*
     * if found, and if lower than state, and if we actually HAVE some
     * transactions stored for this RLink, include it in the scan and
     * update the start point accordingly.
     */
    else if (pScanSync->ulSequence != 0 &&
        pScanSync->ulSequence < pRLink->ulState &&
        ((TF_POSITION)pRLink->lStateLoc) != MHTFM_POSITION_UNKNOWN)  {
        rMhTfmScanUpdateStartPosition(      /* update starting position */
            pScan,pRLink,pScanSync,pSync,&pScan->ScanStart) ;
        pScanSync->Position = TRUE ;        /* turn on retransmit */
    }
    /*
     * otherwise disable scanning.
     */
    else  {
        pScanSync->Position = FALSE ;
    }
    return(CS_RETCODE_SUCCESS) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmCreateRLink - Create an RLink for the current message.
**************************************************************************
*
*-  Description:
*       Given a message pointed to by GpMhTfmMessage, create the necessary
*       RLink status structure and initialize it.
*
*-  Return Values:
*       CS_RETCODE_SUCCESS if the RLink was successfully created
*       CS_STATUS_ERROR,MH_TFM_INSUFFICIENT_MEMORY if the checkpoint
*           array needed to expand and there was not enough memory.
**************************************************************************
#endif

static RETCODE
rMhTfmCreateRLink(
    void
){
    int i ;
    RETCODE rc ;

    if (NRLINKS == NRLINKS_MAX)  {
        /*
         * no room for new entry, reallocate the checkpoint array.
         */
        NRLINKS_MAX += GuwIncrementRLinkSize ;
        GpMhTfmCheckPoint = CS_REALLOC(GpMhTfmCheckPoint,CPSIZE);
        if (GpMhTfmCheckPoint == NULL)  {    /* if failed then */
            return(RETURN_CODE(CS_STATUS_ERROR,MH_TFM_INSUFFICIENT_MEMORY)) ;
        }
        GpRLinkStates = &(GpMhTfmCheckPoint->RLinkStatuses[0]) ;
    }

    GpMhTfmRLink = INDEX_TO_RLINK_POINTER(NRLINKS) ;
    NRLINKS++ ;

    memset((void *)GpMhTfmRLink,0,sizeof(MH_RLINK_STATUS)) ;
    GpMhTfmRLink->Id.Source = GpMhTfmMessage->SrcId;
    GpMhTfmRLink->Id.Destination = GpMhTfmMessage->DestId ;
    GpMhTfmRLink->lStateLoc = -1 ;      /* no messages yet */
    /*
     * Initialize date index for RLink.
     */
    for (i=0 ; i<INDEX_DAYS ; i++)  {
        NULLIFY_DATEIDX(GpMhTfmRLink,i) ;
    }
    GpMhTfmRLink->UpTFPosition = MHTFM_POSITION_UNKNOWN ;
    GbNeedCP = TRUE;           /* Save this message ASAP. */
    rc = rMhTfmBuildRLinkIndex() ;
    if (!CS_SUCCESS(rc))  {
        return(rc) ;
    }
    GpMhTfmRLink->ulState = 1 ;
    return(CS_RETCODE_SUCCESS) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vSetRouteDestTfmVersion - Set TFM version associated with dest.
**************************************************************************
*
*-  Description:
*       Given a dest id, find the Nettalker it routes through (source
*       route) and set the associated TFM version to that supplied.
**************************************************************************
#endif

static void
vSetSourceTfmVersion(
    DESTID  Id,
    UWORD   uwVersion
){
    DESTID  RouteId ;
    RETCODE rc ;

    if (CS_SUCCESS(rc=rMhTfmGetRouteDest(Id,&RouteId)))  {
        if (RouteId != Id)  {       /* not a local source */
            rSetTfmVersion(RouteId,uwVersion) ;
        }
    }
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rSendTfm1Sync - Send sync message to TFM1 system.
**************************************************************************
*
*-  Description:
*       Given pointers to previous and current sync messages, compare
*       the sequence numbers for each RLink, and synthesize a TFM1
*       MHTFM_RETRANSMIT, MHTFM_BUMP_FENCE, or MHTFM_BUMP_ACK message.
**************************************************************************
#endif

static void
vSendTfm1Sync(
    TF_SCAN_CONTROL *pPrev,
    TF_SCAN_CONTROL *pCurr
){
    RETCODE rc ;
    UWORD uwNumRLinks = pCurr->RLSyncMsg.uwNumRLinks ;
    MH_RLINK_SYNC_INFO *pSync1 ;
    MH_RLINK_SYNC_INFO *pSync2 ;
    int i ;
    BOOLEAN bSendAll ;
    MH_STATUS Msg ;

    switch (pCurr->ucSyncType)  {
        case TFSC_SYNC:  {
            Msg.ucTFMType = MHTFM1_RETRANSMIT ;
            break ;
        }
        case TFSC_FENCE:  {
            Msg.ucTFMType = MHTFM1_BUMP_FENCE ;
            break ;
        }
        case TFSC_ACK:  {
            Msg.ucTFMType = MHTFM1_BUMP_ACK ;
            break ;
        }
    }
    CS_CLPRINTF("Processing TFM1 type %d\n",Msg.ucTFMType) ;
    if (pPrev == NULL)  {
        bSendAll = TRUE ;
    }
    else if (pPrev->RLSyncMsg.uwNumRLinks != uwNumRLinks)  {
        bSendAll = TRUE ;
    }
    else  {
        bSendAll = FALSE ;
    }
    pSync2 = pCurr->RLSyncMsg.RLScan ;
    if (bSendAll)  {
        pSync1 = pSync2 ;
    }
    else  {
        pSync1 = pPrev->RLSyncMsg.RLScan ;
    }
    /*
     * now, for each RLink, either send it unconditionally, or send if
     * higher than previous.
     */
    CS_CLPRINTF("Expanding TFM1 %u for NetDest %u:\n",Msg.ucTFMType,
        pCurr->stBufferIndex) ;
    for (i=0 ; i<(int)uwNumRLinks ; i++)  {
        if (pSync1->Id.Source != pSync2->Id.Source ||
            pSync1->Id.Destination != pSync2->Id.Destination)  {
            /*
             * this shouldn't be happening - the RLink lists should be
             * matching unless lengths were different.
             */
            CS_LPRINTF("TFM1 %02X RLink %u (%u:%u) expected (%u:%u)\n",
                Msg.ucTFMType,
                i,
                pSync1->Id.Source,pSync1->Id.Destination,
                pSync2->Id.Source,pSync2->Id.Destination
            ) ;
            /*
             * compensate - switch to sendall mode.
             */
            i-- ;
            bSendAll = TRUE ;
            pSync1 = pSync2 ;
            continue ;
        }
        if ((pSync1->ulSequence < pSync2->ulSequence) || bSendAll)  {
            Msg.uwMsgSize = 0 ;
            Msg.SrcId = pSync2->Id.Destination ;
            Msg.DestId = pSync2->Id.Source ;
            Msg.Priority = 255 ;              /* highest priority */
            Msg.ulSequence = pSync2->ulSequence ;   /* desired seq # */
            if (Msg.ucTFMType != MHTFM1_RETRANSMIT)  {
                Msg.ulSequence-- ;
            }
            CS_UTC_TIME(Msg.TimeStamp) = CS_GET_UTC_TIME ;    /* request time */
            rc = rMhTfmSendRaw(&Msg) ;
            if (!CS_SUCCESS(rc))  {
                pSync2->ulSequence = pSync1->ulSequence ;
            }
            CS_CLPRINTF("   Src %5u Dest %5u Seq %lu reason %u\n",
                pSync2->Id.Source,pSync2->Id.Destination,
                pSync2->ulSequence,REASON(rc)
            ) ;
        }
        pSync1++ ;
        pSync2++ ;
    }
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmSendSyncConditionally - Conditionally send a sync message.
**************************************************************************
*
*-  Description:
*       Given a sync message, and DestId, determine whether or not to send
*       the sync message.  If the sync message is a duplicate of the last
*       one sent to this DestId, it is not sent unless the "send always"
*       flag is set.
*
*-  Return Values: CS_RETCODE_SUCCESS and 
*                  value from  rMhTfmSendRaw
**************************************************************************
#endif

static TF_SCAN_CONTROL *
pSearchSyncCache(
    DESTID  DestId,
    UCHAR   ucSyncType
){
    TF_SCAN_CONTROL *pScan ;

    for (pScan=Q_GET_NEXT(GpTfmSyncMsgList) ;
        pScan != (TF_SCAN_CONTROL *)GpTfmSyncMsgList ;
        pScan=Q_GET_NEXT(pScan))  {
        if (pScan->stBufferIndex == DestId &&
            pScan->ucSyncType == ucSyncType)  {
            return(pScan) ;
        }
    }
    return(NULL) ;
}

static void
vDeleteSyncCacheEntry(
    TF_SCAN_CONTROL *pScan
){
    Q_REMOVE_FIFO_HEAD(Q_GET_PREV(pScan),&pScan) ;
    vMhTfmScanFree(pScan) ;         /* free old entry */
}

static void
vFlushSyncCacheForDestId(
    DESTID  DestId,
    UCHAR   ucSyncType
){
    TF_SCAN_CONTROL *pScan ;

    if ((pScan=pSearchSyncCache(DestId,ucSyncType)) != NULL)  {
        vDeleteSyncCacheEntry(pScan) ;
    }
}
    
RETCODE
rMhTfmSendSyncConditionally(
    TF_SCAN_CONTROL *pNewScan,
    DESTID DestId,
    BOOLEAN bSendAlways
){
    RETCODE rc = CS_RETCODE_SUCCESS ;
    TF_SCAN_CONTROL *pScan ;
    BOOLEAN bScanDiffers = TRUE ;           /* assume new scan is different */
    MH_STATUS       *pMsg ;
    BOOLEAN bCacheTimeout = FALSE ;

    pNewScan->stBufferIndex = DestId ;      /* remember NetTalker destid */
    if ((pScan=pSearchSyncCache(DestId,pNewScan->ucSyncType)) != NULL)  {
        if (GulSyncCacheTTL != 0)  {
            if (CS_UTC_TIME(pNewScan->RLSyncMsg.Header.TimeStamp) >=
                (CS_UTC_TIME(pScan->RLSyncMsg.Header.TimeStamp)+
                (time_t)GulSyncCacheTTL))  {
                bCacheTimeout = TRUE ;
            }
        }
        /*
         * there is a cached sync for this DestId, see if the new one
         * is a duplicate of it.
         */
        if ((!bCacheTimeout) && (pScan->RLSyncMsg.uwNumRLinks ==
            pNewScan->RLSyncMsg.uwNumRLinks))  {
            /*
             * compare the RLink sync array with the last one sent, if
             * they match, there is no need to send this sync message.
             */
            if ((memcmp( pScan->RLSyncMsg.RLScan, 
                       pNewScan->RLSyncMsg.RLScan, 
                       (sizeof pScan->RLSyncMsg.RLScan[0] *
                       pScan->RLSyncMsg.uwNumRLinks))) == 0 ) {
                bScanDiffers = FALSE ;
                CS_LPRINTF("Duplicate sync Id = %u\n",DestId) ;
            }
        }
    }
    /*
     * at this point, we have:
     *
     * bScanDiffers = TRUE if this is not a duplicate
     * bSendAlways  = TRUE if we should send message even if duplicate
     * pNewScan     = pointer to sync which was passed to us
     * pScan        = pointer to cached sync (or NULL if none)
     */
    if (bScanDiffers || bSendAlways)  {
        pMsg = &pNewScan->RLSyncMsg.Header ;    /* get header pointer */
        /*
         * if we're running in gateway mode, then dispatch based on the
         * TFM version of the upstream node.
         */
        if (GbTfm1Gateway)  {
            switch (uwUpstreamTfmVersion(DestId))  {
                case TV_UNKNOWN:  {
                    rc = RETURN_CODE(CS_STATUS_WARNING,CS_REASON_UNSPECIFIED) ;
                    break ;
                }
                case TV_TFM1:  {
                    vSendTfm1Sync(pScan,pNewScan) ;
                    rc = CS_RETCODE_SUCCESS ;
                    break ;
                }
                case TV_TFM2:  {
                    rc = rMhTfmSendRaw(pMsg) ;
                    break ;
                }
            }
        }
        else  {
            rc = rMhTfmSendRaw(pMsg) ;
        }
        if (!CS_SUCCESS(rc))  {
            /*
             * need to check for a queue overflow here and do something
             * intelligent.  for now, just log it.  future work.
             *
             * an unspecified warning means we didn't send because the
             * system type was unknown - don't encache this sync and don't
             * log any diagnostics.
             */
            if (rc != RETURN_CODE(CS_STATUS_WARNING,CS_REASON_UNSPECIFIED))  {
                CS_LPRINTF(
                    "Sync message len %d to NetTalker %u failed reason %d",
                    pMsg->uwMsgSize,DestId,REASON(rc)
                ) ;
            }
            rc = CS_RETCODE_SUCCESS ;           /* mask any error */
            vMhTfmScanFree(pNewScan) ;          /* drop the scan */
        }
        else  {
            /*
             * we successfully sent this message.  replace or insert this
             * scan into the cache if different than last, or no last.
             */
            if (bScanDiffers)  {
                if (pScan != NULL)  {           /* something cached */
                    vDeleteSyncCacheEntry(pScan) ;
                }
                /*
                 * add the new scan to the sync message list.
                 */
                Q_INSERT_FIFO_HEAD(GpTfmSyncMsgList,pNewScan) ;
            }
            else  {
                vMhTfmScanFree(pNewScan) ;      /* drop the scan */
            }
            rc = CS_RETCODE_SUCCESS ;
        }
    }
    else  {
        vMhTfmScanFree(pNewScan) ;              /* drop the scan */
    }
    return(rc) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vMhTfmSendSync - Send sync to upstream TFM.
**************************************************************************
*
*-  Description:
*       Given a DestId, send a sync to the TFM upstream of this DestId.
*       The sync includes all RLinks whose upstream route is through
*       the specified DestId.
*
*-  Return Values:
**************************************************************************
#endif

static void
vMhTfmSendSync(
    DESTID  DestId,
    UCHAR   ucSyncType,
    BOOLEAN bSendIfDuplicate
){
    RETCODE rc ;
    TF_SCAN_CONTROL *pScan ;
    MH_STATUS       *pMsg ;
    ADD_SRC_INFO    SrcInfo ;

    /*
     * build a sync message consisting of every RLink whose source route is
     * through DestId.
     */
    SrcInfo.Id = DestId ;
    SrcInfo.ucSyncType = ucSyncType ;
    rc = rMhTfmPrepareSearch(&SrcInfo,0,NRLINKS,rMhTfmAddIfSrcRoute,0,&pScan) ;
    if (!CS_SUCCESS(rc))  {             /* bummer - probably outta memory */
        /*
         * we should set a timer here and periodically attempt to
         * do this again.  future work.
         */
         return ;
    }
    /*
     * at this point, we have most of our sync message constructed.  we need
     * to fill in the header and send it out.  we can use the first entry
     * in the list to populate the header destID - it really doesn't matter
     * as long as the routing is correct on the first hop.  once this hits
     * the remote system, it'll be routed directly to the TFM regardless of
     * the header destID because it's a SYNC message.
     */
    if (pScan->RLSyncMsg.uwNumRLinks != 0) {    /* if we have some RLinks */
        rCsIoControl(STDMHOUT,CSIOCTL_GET(CSIOCTL_SOURCE),0,
            &pScan->RLSyncMsg.ReqDestId) ;  /* set requestor dest id */
        /*
         * fill in the message header.
         */
        pMsg = &pScan->RLSyncMsg.Header ;   /* get header pointer */
        pMsg->uwMsgSize = RLINK_SYNC_MSG_SIZE(pScan->RLSyncMsg) ;
        pMsg->SrcId = pScan->RLSyncMsg.RLScan[0].Id.Destination ;
        pMsg->DestId = pScan->RLSyncMsg.RLScan[0].Id.Source ;
        pMsg->Priority = 255 ;              /* highest priority */
        CS_UTC_TIME(pMsg->TimeStamp) = CS_GET_UTC_TIME ;    /* request time */
        pMsg->ucTFMType = MHTFM_SYNC ;      /* assume TFM2 sync request */
        pScan->ucSyncType = ucSyncType ;    /* set sync type */
        rMhTfmSendSyncConditionally(pScan,DestId,bSendIfDuplicate) ;
    }
    else  {
        CS_CLPRINTF("No RLinks in scan") ;
        vMhTfmScanFree(pScan) ;                 /* nothing to do! */
    }
}

static RETCODE
rSendSyncAllTfm1(
    UCHAR   ucSyncType
){
    UPSTREAM_TFM_INFO *pNext ;

    pNext = (UPSTREAM_TFM_INFO *)GpTfmList ;
    while ((pNext = (UPSTREAM_TFM_INFO *)Q_GET_NEXT(pNext)) !=
        (UPSTREAM_TFM_INFO *)GpTfmList)  {
        if (pNext->uwVersion == TV_TFM1)  {
            vMhTfmSendSync(pNext->Id,ucSyncType,FALSE) ;
        }
    }
    return(CS_RETCODE_SUCCESS) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmForwardFenceBump - Forward a fence bump.
**************************************************************************
*
*-  Description:
*       Forwards the specified fence bump message to all appropriate
*       upstream TFMs.
*
*-  External variables:
*       Uses GpMhTfmRtMessage as a temporary buffer.
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rMhTfmForwardFenceBump(
    CS_TIME_T *pTime
){
    int     i, j ;
    int     iNumRoute ;
    DESTID  RouteDest ;
    MH_RLINK_STATUS *pRLink ;
    CS_LINK_ID  *pMsgRLink = (CS_LINK_ID *)GpMhTfmRtMessage ;
    MH_STATUS Msg ;

    memset(&Msg,0,sizeof Msg) ;
    Msg.ucTFMType = MHTFM_BUMP_FENCE ;
    Msg.TimeStamp = *pTime ;
    Msg.Priority = 255 ;
    iNumRoute = 0 ;                         /* no routes so far */
    for (i=NRLINKS-1 ; i>=0 ; i--)  {       /* for each RLink */
        pRLink = INDEX_TO_RLINK_POINTER(i) ;    /* get pointer */
        rMhTfmGetRouteDest(pRLink->Id.Source,&RouteDest) ;
        /*
         * if the route destination was found, and it is not a local
         * task, then add it to the list if it isn't already there.
         */
        if (RouteDest != 0 && RouteDest != pRLink->Id.Source)  {
            for (j=0 ; j<iNumRoute ; j++)  {    /* for each route */
                if (pMsgRLink[i].Destination == RouteDest)  {
                    break ;                 /* already there, so bail out */
                }
            }
            if (j >= iNumRoute)  {          /* not in list */
                pMsgRLink[iNumRoute].Destination = RouteDest ;
                pMsgRLink[iNumRoute].Source = pRLink->Id.Source ;
                iNumRoute++ ;
            }
        }
    }
    /*
     * now we have a list of the unique upstream routes - generate a fence
     * bump message for each.
     */
    Msg.SrcId = 0 ;                         /* not needed */
    for (i=0 ; i<iNumRoute ; i++)  {        /* for each route */
        Msg.DestId = pMsgRLink[i].Source ;  /* set destination */
        rMhTfmSendRaw(&Msg) ;               /* send it */
    }
    return(CS_RETCODE_SUCCESS) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmBumpFences - Bump RLink fences based on a time value.
**************************************************************************
*
*-  Description:
*       Given a sync message with a UTC time, bump all RLink
*       fences to the closest date index entry which is OLDER than the
*       time specified in the header.
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rMhTfmBumpFences(
    CS_TIME_T   *pTime,
    BOOLEAN     bForward
){
    int         i ;
    ULONGWORD   ulFenceDay ;
    int         iIndex ;
    MH_RLINK_STATUS *pRLink ;
    DATEIDX_T   *pDI ;
    ULONGWORD   ulStopDay ;
    ULONGWORD   ulDay ;

    CS_CLPRINTF("Fence bump UTC time %08lX\n",pTime->CalendarTime) ;
    ulFenceDay = DAYS(CS_UTC_TIME(*pTime)) ;
    for (i=NRLINKS-1 ; i>=0 ; i--)  {           /* for each RLink */
        pRLink = INDEX_TO_RLINK_POINTER(i) ;
        ulStopDay = DAYS(pRLink->TimeRange.Stop) ;  /* end of date index */
        ulDay = ulFenceDay ;                    /* get requested day */
        /*
         * now modify ulDay so it is within the valid date index time
         * range for this RLink.  this time range is:
         *
         *    ulStopDay-(INDEX_DAYS-1) ... ulStopDay
         */
        if (ulDay > ulStopDay)  {               /* future */
            ulDay = ulStopDay ;                 /* use latest entry */
        }
        else if (ulDay <= (ulStopDay-INDEX_DAYS))  {    /* too old! */
            ulDay = ulStopDay-(INDEX_DAYS-1) ;          /* use oldest */
        }
        iIndex = ulDay%INDEX_DAYS ;             /* get appropriate index */
        pDI = &pDateIndex(pRLink)[iIndex] ; /* -> appropriate dateidx entry */
        /*
         * if the selected date index entry is invalid, the ulSequence
         * member will be zero, and therefore no fence adjustment takes
         * place for this RLink.
         */
        if (pDI->ulSequence > FENCE(pRLink))  { /* moving forwards */
            pRLink->ulFence = pDI->ulSequence ; /* set fence state */
            pRLink->lFenceLoc = pDI->Position ; /*  and location */
            pRLink->ulFenceGoal = 0 ;           /* zero out goal */
        }
        CS_CLPRINTF("(%u:%u) #%u DI[%lu:%08lX] F[%lu:%08lX:%lu]\n",
            pRLink->Id.Source,pRLink->Id.Destination,
            iIndex,
            pDI->ulSequence,pDI->Position,
            FENCE(pRLink),pRLink->lFenceLoc,pRLink->ulFenceGoal
        ) ;
    }
    GbNeedCP = TRUE ;
    /*
     * now that the fences are bumped locally, propagate to
     * TFM1 systems if we are supposed to.
     */
    if (GbTfm1Gateway)  {
        rSendSyncAllTfm1(TFSC_FENCE) ;
    }
    else if (bForward)  {
        return(rMhTfmForwardFenceBump(pTime)) ;
    }
    return(CS_RETCODE_SUCCESS) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vMhTfmLinkStatusChange - Process link status change notification.
**************************************************************************
*
*-  Description:
*       Process a notification from a NetTalker that its link has come up
*       or gone down.  If the link is coming up, construct a sync message
*       for all RLinks which flow in from this link, and send it upstream
*       to the TFM on the remote machine.  If the link is going down, all
*       scans for either this NetTalker, or any DestId whose downstream
*       route is through this NetTalker, are aborted.
*
*-  Return Values:
**************************************************************************
#endif

static void
vMhTfmLinkStatusChange(
    DESTID      NetDest,                    /* I  - NetTalker DestID */
    BOOLEAN     bLinkUp                     /* I  - TRUE if link now up */
){
    /*
     *
     * 21-Jan-2000  S. Freyder
     *
     * if bLinkUp == 2, this is a special link status notification
     * generated by the local NetTalker in response to "getseq" being run
     * on the upstream node.  in this case, mark this as being a TFM2
     * system, otherwise mark it as unknown.
     */
    if (GbTfm1Gateway)  {
        rSetTfmVersion(NetDest,(UWORD)
            (bLinkUp == 2 ? TV_TFM2 : TV_UNKNOWN)) ;
    }
    if (bLinkUp)  {                         /* if link is up */
        /*
         * note that if there are no RLinks whose upstream route is through
         * this NetTalker, then the following call is a no-op.
         *
         * for TFM1 gateway mode, don't send this sync.  it would not actually
         * be transmitted because the system type is unknown, but it would be
         * cached, and cause the next sequence number gap to result in a
         * duplicate sync.
         *
         * 21-Jan-2000  S. Freyder
         *
         * send the SYNC when bLinkUp == 2 - means upstream system is TFM2.
         */
        if ((!GbTfm1Gateway) || (bLinkUp == 2))  {
            vMhTfmSendSync(NetDest,TFSC_SYNC,TRUE) ;    /* send sync upstream */
        }
        else  {
            vFlushSyncCacheForDestId(NetDest,TFSC_SYNC) ;
        }
    }
    else  {
        /* 
         * note that if there are no RLinks whose downstream route is through
         * this NetTalker, then the following call is a no-op.
         */
        vMhTfmScanAbortRoute(NetDest) ;     /* abort any scans */
    }
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vMhTfmSourceSync - Send sync message to source of current msg.
**************************************************************************
*
*-  Description:
*       Sends a sync message towards the source of the current message.
*       If the sync message matches the last one sent, it is not sent.
*
*-  Return Values:
**************************************************************************
#endif

static void
vMhTfmSourceSync(
    void
){
    RETCODE     rc = CS_RETCODE_SUCCESS ;
    DESTID      NetDest ;

    CS_CLPRINTF("Source sync ID %d",GpMhTfmRLink->Id.Source) ;
    if (CS_SUCCESS(rc=rMhTfmGetRouteDest(
        GpMhTfmRLink->Id.Source,&NetDest)))  {
        if (NetDest != GpMhTfmRLink->Id.Source)  {  /* if not a local task */
            /*
             * send a sync message upstream if we should.
             */
            vMhTfmSendSync(NetDest,TFSC_SYNC,FALSE) ;
        }
    }
}

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  vMhTfmSendAck - Send ACK for a message.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*
* Description:
*   Given a message and associated RLink pointer, generate an
*   ACKnowledgement that this message has been accepted.
*
*   The input message header is overwritten with the necessary return
*   header - source/dest swapped, time updated.
*
*   The sequence number must have been previously assigned and stored
*   appropriately in the message header.
*
***************************************************************************
#endif

static void
vMhTfmSendAck(
    MH_STATUS *pMsg,
    MH_RLINK_STATUS *pRLink
){
    // unused parameter
    (void)pRLink;
    
    size_t      ItemsWritten ;
    DESTID      Id ;
    MH_STATUS   HeaderSave = *pMsg ;    /* save current header */

    Id = pMsg->DestId ;
    pMsg->DestId = pMsg->SrcId ;  /* swap source and dest */
    pMsg->SrcId = Id ;

    pMsg->Priority = 255 ;

    time(&pMsg->TimeStamp.CalendarTime) ;
    pMsg->TimeStamp.DLSTTz = 0 ;

    pMsg->ucTFMType = MHTFM_MESSAGE_ACCEPTED ;

    rCsIoWrite(pMsg,1,sizeof *pMsg+pMsg->uwMsgSize,&ItemsWritten,STDMHOUT) ;

    *pMsg = HeaderSave ;        /* restore original header */
}

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  rMhTfmWriteTFHead - Write a message record at TF head location
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE 
*       rMhTfmWriteTFHead(
*                           void
*       );
*
*-
*       Macro call:
*               none
*
*-  Description:
*       A normal, expected, reliable transmission must be written
*       to the transaction file.  Ensure all conditions are met
*       and then write it.
*
*       
*
*-  Implicit Inputs:
*       Transaction file with configured name.
*       GpMhTfmCheckPoint
*
*-  Implicit Outputs:
*       Transaction file with configured name.
*       GpMhTfmCheckPoint
*
*-  Return Values:
*       All unhandled error RETCODEs
*       CS_STATUS_SEVERE:CS_REASON_UNSPECIFIED
*       CS_STATUS_SEVERE:MH_TFM_TRANSACTION_FILE_CORRUPTED
*       CS_STATUS_SUCCESS
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*        rFindNextRLinkMessage RLink,RLinkFenceLoc,RLinkFence
*       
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
***************************************************************************
#endif

static RETCODE 
rMhTfmWriteTFHead   (
            void
)   {
    char        sDebug[DEBUG_MSG_SIZE] ;    /*  debug buffer */
    RETCODE     rStatus ;                   /*  call status */
    UWORD       uwFirstWord ;
    MH_STATUS   MessageHeader ;             /*  local message header */
    MH_RLINK_STATUS *pRLink ;
    BOOLEAN     bAtEOTF ;
    size_t      ItemsWritten ;
    ULONGWORD   ulLastDay,ulThisDay ;       /*  Day comparison for dateindex.*/
    CS_TFM_ALARM_TX TfmAlarm ;
    int i ;
    BOOLEAN     bTooSmall, bFenceBeyondTail ;
    ULONGWORD   ulCpBlock ;
    UWORD       uwMsgSize ;

    bAtEOTF = TFTAIL<=TFHEAD ;
    /*
     * set the checkpoint blocking factor to the maximum of the configured
     * value and the size of this message.
     */
    uwMsgSize = sizeof(MH_STATUS)+GpMhTfmMessage->uwMsgSize+sizeof(UWORD) ;
    ulCpBlock = GulCheckPointBlockingFactor ;
    if (ulCpBlock < uwMsgSize)  {
        ulCpBlock = uwMsgSize ;
    }
    for (;;)  {
        /*
         * determine whether the message will fit between TFHEAD and
         * the checkpoint fence.
         */
        bTooSmall = (GpMhTfmCheckPoint->lFence - TFHEAD) < (LONGWORD)
            ((sizeof(MH_STATUS) + GpMhTfmMessage->uwMsgSize+sizeof(UWORD))); 
        /*
         * the reason for existence of the checkpoint fence is to determine
         * when space must be made available for writing transactions at
         * the head.  the space into which transactions are written must be
         * "free space" - meaning it is no longer assumed to hold a
         * valid transaction chain.  until TFHEAD wraps for the first time,
         * ALL of the space in the file is "free space".  however, once the
         * first wrap occurs, we must traverse the already-written chain
         * to advance the tail to a point beyond the checkpoint fence.
         */
        bFenceBeyondTail =
            MODULO_LESS_THAN(
                TFTAIL,
                GpMhTfmCheckPoint->lFence,
                GlTFSize
            ) ;
        /*
         * if there's room to write the transaction and we don't need to
         * advance the fence in order to do it, then bail out of the loop.
         */
        if (!bTooSmall && (!bFenceBeyondTail || bAtEOTF))  {
            break;
        }

        GbNeedCP = TRUE ;               /* schedule a checkpoint */

/*
 *          IF reason we're still looping is we don't have enough space
 *               to store the message yet THEN
 */
        if(bTooSmall)  {

/*              IF bumping CheckPointFence would allow writes beyond the
            end of the transaction file THEN */
            if( GpMhTfmCheckPoint->lFence+ulCpBlock > (ULONGWORD)GlTFSize ) {
                /*
                 * the fence would move beyond EOF, check if the transaction
                 * can fit between head and EOF.  if so, move the fence up to
                 * that position.  otherwise mark the end of file here, and wrap
                 * head and fence to beginning of file and keep on trucking.
                 */
                if ((ULONGWORD)TFHEAD+uwMsgSize <= (ULONGWORD)GlTFSize)  {
                    GpMhTfmCheckPoint->lFence = TFHEAD+uwMsgSize ;
                }
                else  {
                    IF_ERROR_TRACE_AND_RETURN(rMarkEndOfTransactionFile()) ;
                    TFHEAD = 0 ;
                    TFTAIL = 0 ;
                    GpMhTfmCheckPoint->lFence = 0 ;
                    bAtEOTF = FALSE ;
                }
                continue;
            }
/*
 *              Increment CheckPointFence by CheckPointBlocking Factor.
 */
            GpMhTfmCheckPoint->lFence += ulCpBlock ;
            continue;
        }

/*
 *          Otherwise, we need to advance TFTAIL to beyond the FENCE.
 */

/*          Read length of message at TFTAIL (message to be
        overwritten).    */
        IF_ERROR_TRACE_AND_RETURN( 
            rMhTfmReadMessageWord(TFTAIL,&uwFirstWord)
        );
    
/*          IF word at TFTail message is END_OF_TRANSACTION_FILE */
        if(uwFirstWord == END_OF_TRANSACTION_FILE){

            GpMhTfmRtMessage->uwMsgSize = END_OF_TRANSACTION_FILE;
            GpMhTfmRtMessage->SrcId = 0;
            GpMhTfmRtMessage->DestId = 0;
            IF_ERROR_TRACE_AND_RETURN(rMhTfmLocHelp(TFTAIL));
            /*              
             *  At TFHead, write END_OF_TRANSACTION_FILE mark.
             */
            IF_ERROR_TRACE_AND_RETURN( 
                        rMarkEndOfTransactionFile()
            );
            /*
             *      Set TFTail to start of file.
             */
            TFTAIL = 0 ;
            bAtEOTF = TRUE;     /* Indicate TFHEAD at EOTF */
            continue;           /* restart from top of loop */
        }
              
/*          Read header of message to be overwritten.*/
        IF_ERROR_TRACE_AND_RETURN(
            rMhTfmReadMessageHeader(TFTAIL,&MessageHeader)
        ) ;

/*          Find its RLinkStatus.    */
/*          IF found THEN    */
        if ((pRLink = pFindRLink(MessageHeader.SrcId,MessageHeader.DestId)) !=
            NULL && (pRLink->lStateLoc!=-1))  {
        /*            
         *  IF sequence # of message at TFTAIL >= RLinkFence THEN
         */
        if (MessageHeader.ulSequence >= FENCE(pRLink))  {
            /*
             *  IF its date is too recent (age less than 
             *  configured limit) THEN    
             */
            if((((ULONGWORD)CS_GET_UTC_TIME) -
                        ((ULONGWORD)CS_UTC_TIME(MessageHeader.TimeStamp))) <
            ((ULONGWORD)GlTFMAllowableWrapTime))  {

#if 1
            /*
             *  Log (but do not return)
             *  MH_TFM_UNALLOWABLE_OVERFLOW error.    
             */
            LOG_ERROR(
                "Unallowable Transaction File Overflow.\nAwaitingfree space.",
                RETURN_CODE(
                CS_STATUS_ERROR,
                MH_TFM_UNALLOWABLE_OVERFLOW
                )
            );

            /*
             *  Send message to lane controller notifying
             *  no further messages will be processed
             *  until room is made available in the TF.
             */

            /*
             *  Wait for room to become available in 
             *  the TF.
             */
            IF_ERROR_TRACE_AND_RETURN(
                rMhTfmWaitForTFFreeSpace(
                sizeof(MH_STATUS) + 
                GpMhTfmMessage->uwMsgSize+
                sizeof(UWORD)
                )
            ); 
#endif
            }
/*                  ELSE */
            else  {
/*                      Process an allowable overwrite. */
                /*
                 * if not already bumping to a point beyond this...
                 */
                if (pRLink->ulFenceGoal < (MessageHeader.ulSequence+1)) {
                    pRLink->ulFenceGoal = MessageHeader.ulSequence+1;
                    pRLink->lFenceLoc = TFTAIL;
                    pRLink->ulFence = MessageHeader.ulSequence;
                    if(pRLink->ulFenceGoal == pRLink->ulState){
                        vEmptyRLink(pRLink);    /* zap rlink but keep state */
                    }
                }
            }
        }
        }
        else if (pRLink == NULL)  {
            CS_LPRINTF("%08lX: TF corrupted @ TFTAIL, exiting.\n",
                TFTAIL) ;
            return(RETURN_CODE(CS_STATUS_FATAL,
                MH_TFM_TRANSACTION_FILE_CORRUPTED)) ;
        }
        *GpMhTfmRtMessage=MessageHeader;
        IF_ERROR_TRACE_AND_RETURN(rMhTfmLocHelp(TFTAIL));
        IF_ERROR_TRACE_AND_RETURN(rMhTfmAssertRLink(pRLink));

        if (pRLink!=NULL)  {

/*              IF there is an entry in the date index for this message's
                   date THEN */
            if (
                    (ulLastDay=DAYS(CS_UTC_TIME(MessageHeader.TimeStamp)))
                >
                   (ULONGWORD) (DAYS(pRLink->TimeRange.Stop)-INDEX_DAYS) ){
/*                  Nullify the entry in the date index. */
                NULLIFY_DATEIDX(pRLink,ulLastDay%INDEX_DAYS) ;

/*              ENDIF. */
            }

/*              Set the new RLink start time to this message's timestamp. */
            pRLink->TimeRange.Start=CS_UTC_TIME(MessageHeader.TimeStamp) ;
        }
/*
 *          Increment TFTAIL by length of TFTAIL record.    
 */
        TFTAIL += MessageHeader.uwMsgSize+sizeof(MH_STATUS);
/*      ENDWHILE    */
    }

    IF_ERROR_TRACE_AND_RETURN( 
        rCsIoControl (
        GTFHandle,              /* I  ARCS file number          */
        CSIOCTL_SEEK,           /* I  control operation         */
        TFHEAD,                 /* I  file position             */
        SEEK_SET                /* IO relative to start of file */
        )
    );
    /*
     * make sure TFM type and priority are fixed - to guarantee checks in
     * ScanContinue.
     */
    MessageHeader = *GpMhTfmMessage ;   /* save header across write call */
    GpMhTfmMessage->ucTFMType = MHTFM_RELIABLE ;
    GpMhTfmMessage->Priority = TFM_PRIORITY ;
    /*
     * append LEOF marker.
     */
    *(UWORD *)(GpMhTfmBody+GpMhTfmMessage->uwMsgSize) = 
        END_OF_TRANSACTION_FILE;

    rStatus = rCsIoWrite(
        GpMhTfmMessage,
        1,
        GpMhTfmMessage->uwMsgSize+sizeof(MH_STATUS)+sizeof(UWORD),
        (size_t *)&ItemsWritten,
        GTFHandle
    ) ;

    *GpMhTfmMessage = MessageHeader ;  /* restore original header */
    IF_ERROR_TRACE_AND_RETURN(rStatus) ;

/*      IF RLinkStateLoc is -1 THEN    */
    if (GpMhTfmRLink->lStateLoc == -1)  {

/*          Set Fence to TFHead.    */
        GpMhTfmRLink->lFenceLoc = TFHEAD ;
        GpMhTfmRLink->ulFence = GpMhTfmMessage->ulSequence;
        GpMhTfmRLink->ulFenceGoal = 0 ;
    } /* Is this duplicated in rMhTfmReliableTransmit? */

    GpMhTfmRLink->lStateLoc = TFHEAD ; /* This too? (new rlink alloc)*/
    GpMhTfmRLink->ulState = GpMhTfmMessage->ulSequence;

/*      IF we're crossing a day boundry THEN */
    if (
           (ulThisDay=DAYS(CS_UTC_TIME(GpMhTfmMessage->TimeStamp)))
       >
           (ulLastDay=DAYS(GpMhTfmRLink->TimeRange.Stop)) ) {

/*          Make sure we hit each DateIndex entry at most once. */
        if((ulThisDay-ulLastDay)>INDEX_DAYS){
            ulLastDay = ulThisDay-INDEX_DAYS;
        }

/*          Nullify indexes prior to today and after last day. */
        for(ulLastDay++;ulLastDay<ulThisDay;ulLastDay++){
            NULLIFY_DATEIDX(GpMhTfmRLink,ulLastDay%INDEX_DAYS) ;
        }

/*          Set the DateIndex entry for today. */
        pDateIndex(GpMhTfmRLink)[
            (UWORD)(ulThisDay%INDEX_DAYS)].Position = TFHEAD ;
        pDateIndex(GpMhTfmRLink)[
            (UWORD)(ulThisDay%INDEX_DAYS)].ulSequence =
            GpMhTfmRLink->ulState ;

/*      ENDIF. */
    }

    GpMhTfmRLink->TimeRange.Stop = CS_UTC_TIME(GpMhTfmMessage->TimeStamp);
    /*
     * advance the head, and abort any scans it crosses.
     */
    vMhTfmAdvanceHead(GpMhTfmMessage->uwMsgSize+sizeof (MH_STATUS)) ;

/*      Increment RLinkState for GpMhTfmMessage's RLink.    */
    GpMhTfmRLink->ulState++;

    CS_CLPRINTF("Wrote message to TF.");
    ShowRLink(GpMhTfmRLink);
    ShowCheckPoint();

    /* See if should issue a warning */
    if (GulWrapWarningSize>(ULONGWORD)TF_FREE_SPACE)  {
        if(!GbWrapWarn){
            i=GpMhTfmCheckPoint->wIndexOfMinimumRLinkFenceLoc;
            pRLink= INDEX_TO_RLINK_POINTER(i);
            GbWrapWarn = TRUE ;
            if (GTfmAlarmHandle!=0)  {
                TfmAlarm.uwTxId = TX_TFM_ALARM;
                TfmAlarm.uwAlarmType = TFM_TRANS_FILE_NEAR_OVERFLOW ;
                rCsIoWrite(
                    &TfmAlarm,
                    1,
                    sizeof(TfmAlarm),
                    &ItemsWritten,
                    GTfmAlarmHandle
                );
            }
        }
    }
    else if (GbWrapWarn)  {
        GbWrapWarn = FALSE ;
#if 0
        if (GTfmAlarmHandle!=0)  {
            TfmAlarm.uwTxId = TX_TFM_ALARM;
            TfmAlarm.uwAlarmType = TX_TFM_RETRACT_ABOUT_TO_WRAP ;
            rCsIoWrite(
                &TfmAlarm,
                1,
                sizeof(TfmAlarm),
                &ItemsWritten,
                GTfmAlarmHandle
            );
        }
#endif
    }
    if (GbAckAllMessages)  {
        vMhTfmSendAck(GpMhTfmMessage,GpMhTfmRLink) ;
    }
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED));
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmSyncDownstream - Sync with downstream entity.
**************************************************************************
*
*-  Description:
*       Generate a sync for all RLinks whose downstream route is
*       through the specified DESTID.  for each DESTID, if there is an
*       active scan, modify it so that it begins retransmitting for
*       this RLink at the current sequence number.  if there is no active
*       scan, create one on behalf of DESTID.  this scan includes all
*       RLinks whose downstream route is through DESTID - although only
*       GpMhTfmRLink is enabled for retransmission.  this scan can then be
*       used when future calls to this routine are made for the same
*       requestor.
*
*-  Implicit inputs:
*       GpMhTfmRLink - current RLink
*
*-  Return Values:
*
**************************************************************************
#endif

static RETCODE
rMhTfmSyncDownstream(
    DESTID  DestId
){
    RETCODE             rStatus ;
    MH_RLINK_STATUS     *pRLink = GpMhTfmRLink ;
    TF_SCAN_CONTROL     *pScan ;
    RETCODE             rc ;
    MH_RLINK_SYNC_INFO  *pSync ;
    RLINK_INDEX         RLinkIndex ;
        
    pScan = pMhTfmScanFindRequestor(DestId) ;
    if (pScan != NULL)  {               /* already a scan for this requestor */
        /*
         * if this RLink is part of a scan for this requestor, see if
         * the scan is at a position old enough to hit this transaction.
         * if so, then tweak the scan list entry to make sure the scan
         * retransmits the necessary transactions.  if the goal sequence
         * number is not below the current sequence number then something
         * is very wrong!!
         *
         * note also:  if we don't find this RLink in the scan, it is because
         * it is unknown to this TFM.  this means this function is going to
         * do nothing, and the next message on this RLink will probably cause
         * a sequence number gap in the ultimate receiver.  when
         * either 1) the receiver generates a sync, or 2) the current scan is
         * finished, the next scan we activate WILL include this RLink.
         */
        RLinkIndex = RLINK_POINTER_TO_INDEX(pRLink) ;
        if (RLinkIndex < pScan->RLSyncMsg.uwNumRLinks)  {   /* in the scan */
            pSync = &pScan->RLSyncMsg.RLScan[RLinkIndex] ;
            /*
             * if this scan isn't already enabled for retransmission on
             * this RLink, then enable it, and set the goal sequence
             * number as well.
             * if we were to simply enable it, it might retransmit
             * transactions that have already been successfully forwarded.
             * although not fatal, it is certainly wasteful.
             */
            if (pSync->ulSequence <= (pRLink->ulState-1))  {
                if (!pSync->Position)  {        /* not enabled for retran. */
                    pSync->Position = TRUE ;    /* enable it */
                    pRLink->uwActiveScans++ ;   /* count an active scan */
                    pScan->stActiveRLinks++ ;   /* another RLink active */
                    pSync->ulSequence = pRLink->ulState-1 ; /* set goal */
                    CS_DLPRINTF(
                        "ENR RD %u (%u:%u) @ %lu\n",
                        DestId,
                        pRLink->Id.Destination,pRLink->Id.Source,
                        pSync->ulSequence
                    ) ;
                }
            }
#if 0
            else  {
                IF_ERROR_TRACE_AND_RETURN(RETURN_CODE(CS_STATUS_FATAL,
                    CS_REASON_UNSPECIFIED)) ;
            }
#endif
        }
        return(CS_RETCODE_SUCCESS) ;
    }
    /*
     * first, put all RLinks into a scan list.  the entries have their current
     * state as the sequence number, and the retransmit flag set to FALSE.
     */
    rc = rMhTfmPrepareSearch(&DestId,0,NRLINKS,rMhTfmAddSyncFwdFail,
        GstTfmScanBufferSize,&pScan) ;
    if (!CS_SUCCESS(rc))  {
        IF_ERROR_TRACE_AND_RETURN(rc) ;
    }
    /*
     * now for the RLink that caused this overflow, set the sequence number
     * to current state -1, and turn on the retransmit flag.
     */
    RLinkIndex = RLINK_POINTER_TO_INDEX(pRLink) ;
    pScan->RLSyncMsg.RLScan[RLinkIndex].ulSequence = pRLink->ulState-1 ;
    pScan->RLSyncMsg.RLScan[RLinkIndex].Position = TRUE ;
    pScan->stActiveRLinks++ ;
    CS_DLPRINTF("OS RD %u (%u:%u) S=%lu\n",
        DestId,
        pRLink->Id.Destination,pRLink->Id.Source,
        pRLink->ulState-1
    ) ;
    /*
     * now set the start point to the location of the current transaction for
     * pRLink, and the stopping point to the moving TFHEAD.
     */
    pScan->RLSyncMsg.ReqDestId = DestId ;       /* set requestor dest id */
    pScan->ScanStart = pRLink->lStateLoc ;      /* start at this transaction */
    pScan->ScanStop = MHTFM_POSITION_UNKNOWN ;  /* stop at current TFHEAD */
    return(rMhTfmTfScan(pScan,rMhTfmScanRetransmit)) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmSendFailSync - Generate sync for failed send.
**************************************************************************
*
*-  Description:
*       Given a list of DESTIDs of tasks to which a send has failed, create
*       a sync for each failed destination.
*
*-  Return Values:
**************************************************************************
#endif

static RETCODE
rMhTfmSendFailSync(
    void
){
    RETCODE rc ;
    UWORD   uwNumDestFail ;
    int     i ;

    rCsIoControl(STDMHOUT,CSIOCTL_GET(CSIOCTL_SEND_FAIL),0,&uwNumDestFail) ;
    for (i=0 ; i<uwNumDestFail ; i++)  {
        rc = rMhTfmSyncDownstream(GpMhTfmFailDest[i]) ;
        if (!CS_SUCCESS(rc))  {
            break ;
        }
    }
    return(rc) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmUpstreamTFReset - Upstream-TF-has-been-reset processing.
**************************************************************************
*
*-  Description:
*       Given a source ID, make appropriate checkpoint/state changes to
*       reflect the fact that the TFM on the same (upstream) node as
*       "source ID" has been reset.
*
*-  Notes:
*       Currently, this simply consists of voiding the position information
*       for every RLink that flows in from the same NetTalker as the
*       specified source ID.
**************************************************************************
#endif

static RETCODE
rMhTfmUpstreamTFReset(
    MH_STATUS   *pMsg
){
    int         i ;
    MH_RLINK_STATUS *pRLink ;
    DESTID      NetDest ;                   /* NetTalker destination id */
    DESTID      RLDest ;                    /* upstream Nett dest id */
    RETCODE     rc ;
   
    rc = rMhTfmGetRouteDest(pMsg->SrcId,&NetDest) ; /* find nettalker */
    if (CS_SUCCESS(rc))  {                  /* found it */
        for (i=NRLINKS-1 ; i>=0 ; i--)  {   /* for each RLink */
            pRLink = INDEX_TO_RLINK_POINTER(i) ;
            rc = rMhTfmGetRouteDest(pRLink->Id.Source,&RLDest) ;
            if (CS_SUCCESS(rc))  {
                if (RLDest == NetDest)  {   /* same nettalker... */
                    pRLink->UpTFPosition = MHTFM_POSITION_UNKNOWN ;
                }
            }
        }
        GbNeedCP = TRUE ;
    }
    return(rc) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmProcessReceiveReady - Process a receive ready message.
**************************************************************************
*
*-  Description:
*       The task implied by the source ID in the specified message header
*       has indicated that it is ready to receive messages.  The logic here
*       is to locate a scan whose requestor ID matches this source ID, move
*       it to the head of the scan list, and then call ScanPropagate().
*
*-  Return Values:
*       Anything returned by ScanPropagate()
*       CS_RETCODE_SUCCESS if nothing was done.
**************************************************************************
#endif

static RETCODE
rMhTfmProcessReceiveReady(
    MH_STATUS   *pMsg
){
    TF_SCAN_CONTROL *pScan ;

    pScan = pMhTfmScanFindRequestor(pMsg->SrcId) ;
    if (pScan != NULL)  {
        if (pScan != Q_GET_NEXT(GpTfmScanList))  {  /* not first one */
            Q_REMOVE_FIFO_HEAD(Q_GET_PREV(pScan),&pScan) ;
            Q_INSERT_FIFO_HEAD(GpTfmScanList,pScan) ;
        }
        return(rMhTfmScanPropagate(FALSE)) ;
    }
    return(CS_RETCODE_SUCCESS) ;
}

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  rMhTfmReliableTransmit - Reliably transmit a message
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE 
*       rMhTfmReliableTransmit(
*           void
*       );
*
*-  Description:
*       A reliable transmission has just been forwarded to the transaction
*       file manager.  It must now be forwarded on to the destination
*       database and archived in the transaction file for possible future
*       retransmission.
*
*-  Algorithm:
*
*       Find RLink status for this GpMhTfmMessage''s reliable link.
*       IF not found THEN
*           IF GpRLinkStates is full THEN
*               CALL CsMemRealloc increasing by configured increment.
*           ENDIF.
*           Add RLink to GpRLinkStates.
*           Set RLinkState to the sequence number.
*           Set RLinkStateLoc to TFHead.
*           Initialize the RLinkFence and RLinkFenceLoc.
*       ELSE IF GpMhTfmMessage''s sequence number is 0 THEN
*           Set GpMhTfmMessage''s sequence number to RLinkState.
*       ENDIF.
*       IF RLinkTail is nonzero (retransmission in progress) THEN
*           IF this is the Source node
*               CALL rMhTfmWriteTFHead with GpMhTfmMessage
*           ENDIF.
*           Set MhTfmType to MHTFM_NONE.
*           Forward GpMhTfmMessage on STDMHOUT.
*       ELSE IF RLinkState is equal to incoming sequence number THEN
*           Forward GpMhTfmMessage on STDMHOUT.
*           CALL rMhTfmWriteTFHead with GpMhTfmMessage.
*       ELSE IF RLinkState is less than incoming sequence number THEN
*           Send MHTFM_RETRANSMIT of RLinkState back to source.
*       ELSE IF RLinkState is more than incoming sequence number THEN
*           Forward GpMhTfmMessage on STDMHOUT.
*       ENDIF.
*       RETURN CS_STATUS_SUCCESS.
*
*-  Implicit Inputs:
*       GpRLinkStates
*
*-  Implicit Outputs:
*       GpRLinkStates
*       STDMHOUT
*
*-  Return Values:
*       All unhandled error RETCODEs
*       CS_STATUS_SEVERE:CS_REASON_UNSPECIFIED
*       CS_STATUS_SUCCESS
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*        CsMemRealloc increasing by configured increment.
*        rMhTfmWriteTFHead with GpMhTfmMessage
*       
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
***************************************************************************
#endif

static RETCODE 
rMhTfmReliableTransmit(
    void
){
    RETCODE rStatus = RETURN_CODE(CS_STATUS_SUCCESS,
        CS_REASON_UNSPECIFIED) ;                /* call status */
    MH_MSG_TRAILER *pTrailer ;
    DESTID  DestId ;

    /*
     * see if the incoming message has a trailer.  if so, we need to adjust
     * uwMsgSize downwards and strip the trailer present flag.  this makes
     * the message appear as if a trailer were not present.
     */
    if (GpMhTfmMessage->ucTFMType & MH_MSG_TRAILER_PRESENT)  {
        GpMhTfmMessage->ucTFMType = TFM_TYPE(GpMhTfmMessage->ucTFMType) ;
        GpMhTfmMessage->uwMsgSize -= MH_MSG_TRAILER_GET_SIZE(GpMhTfmMessage,
            &GpMhTfmMessage[1]) ;
        pTrailer = (MH_MSG_TRAILER *)
            (((char *)&GpMhTfmMessage[1])+GpMhTfmMessage->uwMsgSize) ;
    }
    else  {
        pTrailer = NULL ;                   /* no trailer */
    }
    if (GbTfm1Gateway)  {
        vSetSourceTfmVersion(GpMhTfmMessage->SrcId,
            (UWORD)(pTrailer != NULL ? TV_TFM2 : TV_TFM1)) ;
    }
accept_and_store: ;
    if (GpMhTfmRLink==NULL || GpMhTfmRLink->lStateLoc == -1)  {
        /*
         * either we don't know this RLink, or all messages for this
         * RLink have been overwritten.
         */
        if (GpMhTfmRLink == NULL)  {        /* don't know this RLink */
            /*
             * we don't know this RLink.  use the fence sequence number in
             * the trailer to populate the initial sequence number.  that'll
             * potentially result in a sync being generated if the sequence
             * number isn't 1.  this way we repopulate from the fence of
             * the upstream TFM - instead of our fence being the first
             * sequence number we see on a new RLink.
             */
            IF_ERROR_TRACE_AND_RETURN(rMhTfmCreateRLink()) ;
            rMhTfmGetRouteDest(GpMhTfmMessage->SrcId,&DestId) ;
        }
        /*
         * if no sequence number yet assigned, then we are the originating
         * TFM, so assign the next sequence number.
         */
        if (GpMhTfmMessage->ulSequence == 0)  {
            GpMhTfmMessage->ulSequence = GpMhTfmRLink->ulState;
            GbNeedCP = TRUE ;
        }
#if 0
        /*
         * make the current message location be TFHEAD, and set the ack and
         * fence to the same location and sequence number.  remember that
         * the tail is implicitly reset - either as part of RLink creation
         * above, or when the only remaining message for the RLink was
         * overwritten (overtaken by TFHEAD).  also, update the oldest
         * timestamp information.
         */
        GpMhTfmRLink->lStateLoc = TFHEAD;
        GpMhTfmRLink->ulFence = GpMhTfmRLink->ulState;
        GpMhTfmRLink->lFenceLoc = TFHEAD;
#endif    
        GpMhTfmRLink->TimeRange.Start =  
            CS_UTC_TIME(GpMhTfmMessage->TimeStamp);
    }
    else if (GpMhTfmMessage->ulSequence == 0)  {
        /*
         * no sequence number yet assigned means we are the originating
         * TFM, so assign the next sequence number.
         *
         * 13-Nov-2001  S. Freyder   and also force a checkpoint
         */
        GbNeedCP = TRUE ;
        GpMhTfmMessage->ulSequence = GpMhTfmRLink->ulState ;
    }
    /*
     * if the message sequence number matches the next expected sequence
     * number (State) in the RLink, then write the message at the head and
     * forward it.  also, update the upstream TF position information.
     */
    if (GpMhTfmMessage->ulSequence == GpMhTfmRLink->ulState)  {
        if (pTrailer != NULL)  {            /* we had a trailer */
            GpMhTfmRLink->UpTFPosition = pTrailer->Position ;
        }
        /*
         * 2001/12/18   S. Freyder
         *
         * support in-band fence bump request.  bump fence to current
         * state transaction - seq#: ulState-1 @ loc: lStateLoc
         */
        if (GpMhTfmMessage->uwMsgSize == sizeof (UWORD) &&
            *((UWORD *)GpMhTfmBody) == CS_TXID_RLINK_BUMPFENCE)  {
            GpMhTfmRLink->ulFence = GpMhTfmRLink->ulState-1 ;
            GpMhTfmRLink->lFenceLoc = GpMhTfmRLink->lStateLoc ;
            GpMhTfmRLink->ulFenceGoal = 0 ;
            GbNeedCP = TRUE ;           /* force checkpoint */
            /*
             * this aborts scans for any downstream requestor for this
             * RLink, including NetTalker-based stall scans.
             *
             * the implication is that we are "cutting off" the stream
             * by bumping the fence, and we want to make sure that any
             * active retransmission is aborted so that the requestor
             * can "skip forward".
             */
            vMhTfmScanAbortRLink(GpMhTfmRLink) ;
        }
        IF_ERROR_TRACE_AND_RETURN(rMhTfmWriteTFHead()) ;  /* write to head */
        /*
         * append a trailer containing the TF_POSITION and fence sequence
         * number of this message.
         */
        pTrailer = (MH_MSG_TRAILER *)
            (((char *)&GpMhTfmMessage[1])+GpMhTfmMessage->uwMsgSize) ;
        pTrailer->ucNumDest = 0 ;       /* nothing in the list */
        pTrailer->Position = GpMhTfmRLink->lStateLoc ;  /* set location */
        pTrailer->ulFence = FENCE(GpMhTfmRLink) ;
        /*
         * if there are any active scans for this RLink, then append
         * a trailer exclusion list containing the DESTID of each requestor.
         */
        if (GpMhTfmRLink->uwActiveScans > 0)  { /* yes there are! */
            pTrailer->ucType = MH_TRAILER_DEST_EXCL ;   /* exclusion list */
            vMhTfmAddScansToTrailer(GpMhTfmRLink,pTrailer) ;
        }
        else  {
            pTrailer->ucType = MH_TRAILER_NORMAL ;
        }
        /*
         * update message size in header to include trailer, and
         * store the trailer size in the trailer.
         */
        GpMhTfmMessage->uwMsgSize +=
            MH_MSG_TRAILER_SET_SIZE(pTrailer) ;
        GpMhTfmMessage->ucTFMType |= MH_MSG_TRAILER_PRESENT ;
        /*
         * force message priority to appropriate forwarding priority.
         */
        GpMhTfmMessage->Priority = TFM_FORWARD_PRIORITY ;
        rStatus = rMhTfmSendRaw(GpMhTfmMessage) ;
        if (!CS_SUCCESS(rStatus))  {
            /*
             * failed to forward the message, see if it was because
             * we ran out of some transcient MH resource.  if so, generate
             * a sync request on behalf of all failed receiver DESTIDs.
             */
            if (MHTFM_TRANSCIENT_MH_ERROR(rStatus))  {
                rStatus = rMhTfmSendFailSync() ;    /* generate sync */
            }
            IF_ERROR_TRACE_AND_RETURN(rStatus) ;
        }
    }
    else if (GpMhTfmMessage->ulSequence > GpMhTfmRLink->ulState)  {
        /*
         * we have detected a missing message, so we need to generate a
         * sync message and send it towards the source of this message.
         * however, first check if the fence sequence number in the trailer
         * is above the one we expect - if so, we've lost messages in the
         * upstream TFM, and we're going to have to adjust our state and
         * fence to match.
         */
        if (pTrailer != NULL)  {        /* had a trailer */
            if (pTrailer->ulFence > GpMhTfmRLink->ulState)  {   /* lossage */
                CS_LPRINTF("(%u:%u) Lost message(s) %lu-%lu\n",
                    GpMhTfmRLink->Id.Destination,GpMhTfmRLink->Id.Source,
                    GpMhTfmRLink->ulState,pTrailer->ulFence-1
                ) ;
                GpMhTfmRLink->ulState = pTrailer->ulFence ;
                GpMhTfmRLink->ulFenceGoal = pTrailer->ulFence ;
                GpMhTfmRLink->ulFence = 0 ;
                GpMhTfmRLink->lStateLoc = MHTFM_POSITION_UNKNOWN ;

                if (GpMhTfmMessage->ulSequence == GpMhTfmRLink->ulState)  {
                    goto accept_and_store ;
                }
            }
        }
        vMhTfmSourceSync() ;
    }
#if 0
/*
 * 9-Oct-1997 S. Freyder
 *
 * I am disabling this code because it does not handle trailers and it
 * needs to.  the trailer should include the fence from the upstream TFM
 * and the sync logic would need to be modified to forward sync messages
 * upstream in order to retrieve the required messages.
 */
    else if (GpMhTfmMessage->ulSequence < FENCE(GpMhTfmRLink))  {
        /*
         * this message is older than the oldest message we have for this
         * RLink.  this is probably the result of a retransmit
         * request, so forward it.  note that we ignore any "queue full"
         * indication - meaning we could fail to actually send the message.
         * this is a problem, but there isn't much we can do about it - the
         * originating TFM will have to re-retransmit the message when the
         * receiving entity detects the missing message.
         */
        rStatus = rMhTfmSendRaw(GpMhTfmMessage) ;
        if (MHTFM_TRANSCIENT_MH_ERROR(rStatus))  {
            rStatus = RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED) ;
        }
        else  {
            IF_ERROR_TRACE_AND_RETURN(rStatus) ;
        }
    }
#endif
    return(rStatus);
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vTfmValidateScanStart - Validate scan start position.
**************************************************************************
*
*-  Description:
*       Given a proposed scan start position, validate that position by
*       checking sequence numbers and RLink info against that in an
*       associated RLink and scan entry.
**************************************************************************
#endif

static RETCODE
rTfmValidateScanStart(
    TF_SCAN_CONTROL *pScan,
    RLINK_SYNC_MSG *pMsg
){
    RETCODE rc = CS_RETCODE_SUCCESS ;
    MH_STATUS   Header ;
    MH_RLINK_SYNC_INFO *pSync ;
    TF_POSITION StartPosition = pScan->ScanStart ;
    ULONGWORD   ulSequence ;

    if (StartPosition != TFTAIL)  {         /* not a "known-good" position */
        pSync = pScan->pOldestRLinkSync ;   /* get sync msg entry */
        if (pSync == NULL)  {               /* whoa - never set one!? */
            CS_LPRINTF("No oldest RLink sync entry scan from req. id. %u\n",
                pMsg->ReqDestId) ;
            CS_LPRINTF("Initiating the scan @ %08lX anyway.\n",
                StartPosition) ;
            return(rc) ;                    /* allow scan to take place */
        }
        else if (!CS_SUCCESS(rc=rMhTfmReadMessageHeader(StartPosition,&Header)))  {
            CS_LPRINTF("Can't read msg @ %08lX source %u dest %u\n",
                pSync->Id.Source,pSync->Id.Destination) ;
            return(rc) ;
        }
        if (pScan->pDateIndexUsed != NULL)  {   /* used the date index */
            ulSequence = pScan->pDateIndexUsed->ulSequence ;
        }
        else  {
            ulSequence = pSync->ulSequence-1 ;
        }
        /*
         * test all fields in the header against the values we think they
         * should have.
         */
        if (Header.SrcId != pSync->Id.Source ||
            Header.DestId != pSync->Id.Destination ||
            Header.ulSequence != ulSequence ||
            Header.ucTFMType != MHTFM_RELIABLE ||
            Header.Priority != TFM_PRIORITY)  {
            CS_LPRINTF("Computed start position %08lX appears invalid.\n",
                pScan->ScanStart) ;
            CS_LPRINTF("Message header content:\n") ;
            CS_LPRINTF("   (%u:%u) L=%u Seq=%lu TT=%u P=%u\n",
                Header.SrcId,Header.DestId,Header.uwMsgSize,
                Header.ulSequence,Header.ucTFMType,Header.Priority) ;
            CS_LPRINTF("Related sync entry content:\n") ;
            CS_LPRINTF("   (%u:%u) Seq=%lu Pos=%08lX\n",
                pSync->Id.Source,pSync->Id.Destination,
                pSync->ulSequence,pSync->Position) ;
            /*
             * if we used a date index entry to compute the starting point for
             * the scan, then invalidate it.  otherwise zap the position
             * information in the sync message.
             */
            if (pScan->pDateIndexUsed != NULL)  {
                CS_LPRINTF("Date index content:\n") ;
                CS_LPRINTF("   Seq=%lu Pos=%08lX\n",
                    pScan->pDateIndexUsed->ulSequence,
                    pScan->pDateIndexUsed->Position) ;

                pScan->pDateIndexUsed->ulSequence = 0 ;
                pScan->pDateIndexUsed->Position = MHTFM_POSITION_UNKNOWN ;
                CS_LPRINTF("The date index entry was invalidated.\n") ;
            }
            else  {
                CS_LPRINTF("Sync position %08lX has been invalidated.\n",
                    pSync->Position) ;
                pSync->Position = MHTFM_POSITION_UNKNOWN ;
            }
        }
        else  {
            pScan->bValidated = TRUE ;
        }
    }
    else  {
        pScan->bValidated = TRUE ;      /* TFTAIL is always valid */
    }
    return(rc) ;
}

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  rMhTfmProcessSyncRequest - Synchronize states.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE 
*       rMhTfmProcessSyncRequest(
*           void
*       );
*
*-  Description:
*       A downstream entity (either a TFM-aware application or a TFM) is
*       requesting this TFM to synchronize it''s states for a list of RLinks.
*       This results in a potential search of the TF and retranmission of
*       messages as appropriate.
*
*-  Algorithm:
*-  Implicit Inputs:
*       GpMhTfmMessage
*       GpMhTfmCheckpoint
*
*-  Implicit Outputs:
*       GpMhTfmCheckpoint
*       STDMHOUT
*       Possible new entry added to scan list.
*
*-  Return Values:
*       All unhandled error RETCODEs
*       CS_STATUS_SUCCESS
*
*-  Messages Generated:
*+  External Calls Referenced:
*-  Screens Displayed:
*-  Database Tables Accessed:
*-  System Dependencies:
*-  Notes:
*+  Revision History:
***************************************************************************
#endif

static RETCODE
rMhTfmProcessSyncRequest(
    RLINK_SYNC_MSG *pMsg
){
    RETCODE rc ;
    TF_SCAN_CONTROL *pScan = NULL ;
    DESTID  RouteDest ;
    int     i ;

    /*
     * check if the length of the message is appropriate based on the request
     * header information.  there had better be enough bytes for the sync header
     * and then enough for what that header implies.
     */
    vMhTfmScanAbortRequestor(pMsg->ReqDestId,TFSC_SYNC) ; /* abort any active scan */
    /*
     * look up the route for the requestor's DestId.  if it is not a local
     * requestor, then the resulting retransmissions will be going through
     * a local NetTalker.  we need to abort any pending scan we have for
     * that NetTalker.
     */
    if (CS_SUCCESS(rMhTfmGetRouteDest(pMsg->ReqDestId,&RouteDest)))  {
        if (RouteDest != pMsg->ReqDestId)  {    /* intermediate route! */
            vMhTfmScanAbortRequestor(RouteDest,TFSC_SYNC) ; /* abort it's scans too */
        }
    }
    do  {
        if (pScan != NULL)  {
            vMhTfmScanFree(pScan) ;
            pScan = NULL ;
        }
        rc = rMhTfmPrepareSearch(pMsg,0,NRLINKS,rMhTfmAddSyncRLink,
            GstTfmScanBufferSize,&pScan) ;
        if (!CS_SUCCESS(rc))  {             /* bummer - probably outta memory */
            return(rc) ;
        }
        if (pScan->RLSyncMsg.uwNumRLinks == 0 ||
            pScan->BufPosition == pScan->ScanStart)  {
            break ;
        }
        if (!CS_SUCCESS(rc=rTfmValidateScanStart(pScan,pMsg)))  {
            for (i=0 ; i<pScan->RLSyncMsg.uwNumRLinks ; i++)  {
                CS_LPRINTF("%5u %5u %08lX\n",
                    pScan->RLSyncMsg.RLScan[i].Id.Source,
                    pScan->RLSyncMsg.RLScan[i].Id.Destination,
                    pScan->RLSyncMsg.RLScan[i].Position) ;
            }
            CS_LPRINTF("Invalid scan start position %08lX - scan ignored.\n",
                pScan->ScanStart) ;
            pScan->RLSyncMsg.uwNumRLinks = 0 ;  /* no-op the request */
            break ;
        }
    }  while (!pScan->bValidated) ;

    if (pScan->RLSyncMsg.uwNumRLinks != 0 &&    /* have some RLinks, and.. */
        pScan->BufPosition != pScan->ScanStart  /*  a good start point */
        )  {
        pScan->RLSyncMsg.ReqDestId = pMsg->ReqDestId ;  /* set requestor dest id */
        pScan->ScanStop = MHTFM_POSITION_UNKNOWN ;  /* stop at TFHEAD */
        return(rMhTfmTfScan(pScan,rMhTfmScanRetransmit)) ;
    }
    vMhTfmScanFree(pScan) ;             /* nothing to do! */
    return(CS_RETCODE_SUCCESS) ;
}

static void
vMhTfmQueryCheckpoint(
    RLINK_SYNC_MSG *pMsg
){
    int i ;
    MH_RLINK_STATUS *pRLink ;
    MH_MSG_TRAILER *pTrailer ;

    if (pMsg->uwNumRLinks != 0)  {      /* querying specific rlinks */
        if (pMsg->Header.uwMsgSize == RLINK_SYNC_MSG_SIZE(*pMsg))  {
            for (i=0 ; i<pMsg->uwNumRLinks ; i++)  {
                pRLink = pFindRLink(pMsg->RLScan[i].Id.Source,
                    pMsg->RLScan[i].Id.Destination) ;
                if (pRLink != NULL)  {
                    pMsg->RLScan[i].ulSequence = pRLink->ulState ;
                    pMsg->RLScan[i].Position = pRLink->ulFence ;
                }
                else  {
                    pMsg->RLScan[i].ulSequence = 0 ;
                    pMsg->RLScan[i].Position = 0 ;
                }
            }
        }
    }
    else  {
        /*
         * return information on all RLinks we know about.
         */
        for (i=0 ; i<NRLINKS ; i++)  {
            pRLink = INDEX_TO_RLINK_POINTER(i) ;
            pMsg->RLScan[i].ulSequence = pRLink->ulState ;
            pMsg->RLScan[i].Position = pRLink->ulFence ;
        }
        pMsg->uwNumRLinks = NRLINKS ;
        pMsg->Header.uwMsgSize = RLINK_SYNC_MSG_SIZE(*pMsg) ;
    }
    pTrailer = (MH_MSG_TRAILER *)
        (((char *)&pMsg[1])+pMsg->Header.uwMsgSize) ;
    pTrailer->Position = TFHEAD ;
    pTrailer->ulFence = TFTAIL ;
    pTrailer->ucType = MH_TRAILER_DEST_INCL ;   /* inclusion list */
    pTrailer->ucNumDest = 1 ;                   /* one destination in list */
    pTrailer->Dest[0] = pMsg->ReqDestId ;       /* set dest id */
    /*
     * update message size in header to include trailer, and
     * store the trailer size in the trailer.
     */
    pMsg->Header.uwMsgSize += MH_MSG_TRAILER_SET_SIZE(pTrailer) ;
    pMsg->Header.ucTFMType |= MH_MSG_TRAILER_PRESENT ;

    rMhTfmSendRaw(&pMsg->Header) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmOneMinuteTimer - One minute timer processing.
**************************************************************************
*
*-  Description:
*       Perform once-per-minute processing.  This includes fence bumping
*       around midnight, and TFM1 ACK generation.
**************************************************************************
#endif

static RETCODE
rMhTfmOneMinuteTimer(
    void
){
    static LONGWORD lMinutesSinceLastAck = 0 ;
    static LONGWORD lMinutesSinceLastFence = 0 ;
    BOOLEAN bSentTfm1Ack = FALSE ;
    CS_TIME_T FenceTime ;

    if (GbTfm1Gateway && (GlAckMinutes > 0))  { /* if ACK bumping is enabled */
        lMinutesSinceLastAck++ ;
        if (lMinutesSinceLastAck >= GlAckMinutes)  {    /* time to bump ACKs */
            lMinutesSinceLastAck = 0 ;
            rSendSyncAllTfm1(TFSC_ACK) ;
            bSentTfm1Ack = TRUE ;
        }
    }
    if (GlFenceMinutes > 0)  {          /* fence bump every N minutes */
        lMinutesSinceLastFence++ ;
        if (lMinutesSinceLastFence >= GlFenceMinutes)  {
            if (!bSentTfm1Ack)  {
                FenceTime.CalendarTime = CS_GET_UTC_TIME-
                    (GlFenceDays*86400L) ;
                rMhTfmBumpFences(&FenceTime,FALSE) ;
                lMinutesSinceLastFence = 0 ;
            }
            else  {
                lMinutesSinceLastAck = -1 ;     /* stall next ACK */
            }
        }
    }
            
    return(CS_RETCODE_SUCCESS) ;
}

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  rMhTfmDispatch - Read in & dispatch transaction file mgr traffic.
***************************************************************************
*   Copyright (C) 1994 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE 
*       rMhTfmDispatch(
*           void
*       ) ;
*
*-  Description:
*       Dispatch a message which is queued to the transaction file manager.
*
*-  Return Values:
*       Any return code from a message processing function, or
*       CS_RETCODE_SUCCESS if no such function was called.
*
*-  Messages Generated:
*       None
*
*+  Revision History:
***************************************************************************
#endif

static RETCODE 
rMhTfmDispatch(
    void
){
    RETCODE rStatus = CS_RETCODE_SUCCESS ;

    /*
     * if there is a message trailer present, get a pointer to it, but do
     * not strip it from the message.  if this is a reliable message, then
     * it will be stripped in rMhTfmReliableTransmit().
     */
    if (GpMhTfmMessage->ucTFMType & MH_MSG_TRAILER_PRESENT)  {
        GpMhTfmMessageTrailer = (MH_MSG_TRAILER *)
            (((char *)GpMhTfmMessage)+
            sizeof (MH_STATUS)+
            GpMhTfmMessage->uwMsgSize-
            MH_MSG_TRAILER_GET_SIZE(GpMhTfmMessage,&GpMhTfmMessage[1])) ;
    }
    else  {
        GpMhTfmMessageTrailer = NULL ;
    }
    /*
     * look up the RLink associated with this message.  the way we look up
     * the RLink differs depending on whether this is an upstream or a
     * downstream message.  upstream vs. downstream is determined solely
     * on TFMtype - so dispatch based on that.
     */
    switch (TFM_TYPE(GpMhTfmMessage->ucTFMType))  { 
        case MHTFM_DO_CHECKPOINT:           /* checkpoint request */
        case MHTFM_TF_IS_RESET:             /* upstream TF has been reset */
        case MHTFM_RECEIVE_READY:           /* receive ready message */
        case MHTFM_QUERY_CHECKPOINT:        /* checkpoint query */
        case MHTFM_SYNC:  {                 /* sync message - no RLink Id */
            GpMhTfmRLink = NULL ;
            break ;
        }
        /*
         * downstream messages.
         */
        case MHTFM_RELIABLE:  {
            GpMhTfmRLink = pFindRLink(GpMhTfmMessage->SrcId,
                GpMhTfmMessage->DestId) ;
            break ;
        }
        /*
         * upstream messages.  note that we don't list the messages explicitly
         * here.
         */
        default:  {
            GpMhTfmRLink = pFindRLink(GpMhTfmMessage->DestId,
                GpMhTfmMessage->SrcId) ;
            break ;
        }
    }
    /*
     * if we have a non-null RLink pointer, then show the RLink info.
     */
    if (GpMhTfmRLink != NULL)  {
        ShowRLink(GpMhTfmRLink);
    }
    /*
     * show the message header.
     */
    ShowHeader(GpMhTfmMessage);

    switch (TFM_TYPE(GpMhTfmMessage->ucTFMType))  { 
        case MHTFM_BUMP_FENCE:  {
            IF_ERROR_TRACE_AND_RETURN(
                rMhTfmBumpFences(&GpMhTfmMessage->TimeStamp,FALSE)) ;
            break ;
        }
        case MHTFM_BUMP_FENCE_FWD:  {
            IF_ERROR_TRACE_AND_RETURN(
                rMhTfmBumpFences(&GpMhTfmMessage->TimeStamp,TRUE)) ;
            break ;
        }
        case MHTFM_SYNC:  {
            IF_ERROR_TRACE_AND_RETURN(rMhTfmProcessSyncRequest(
                (RLINK_SYNC_MSG *)GpMhTfmMessage)) ;
            break ;
        }
        case MHTFM_QUERY_CHECKPOINT:  {
            vMhTfmQueryCheckpoint((RLINK_SYNC_MSG *)GpMhTfmMessage) ;
            break ;
        }
        case MHTFM_DO_CHECKPOINT:  {        /* do a checkpoint */
            IF_ERROR_TRACE_AND_RETURN(rCheckPoint()) ;
            if (GpMhTfmMessage->uwMsgSize >= 4 &&
                GpMhTfmMessage->SrcId != 0 &&   /* non-anonymous requestor */
                GpMhTfmMessage->SrcId != GMyDestId &&   /* not loopback */
                ((UWORD *)&GpMhTfmMessage[1])[0] == 2 &&    /* TFM 2 */
                ((UWORD *)&GpMhTfmMessage[1])[1] == 0xffff)  {
                /*
                 * set up source/dest appropriate for a reply.  we use our
                 * local DestId in case this was to a distribution list.
                 */
                GpMhTfmMessage->DestId = GpMhTfmMessage->SrcId ;
                GpMhTfmMessage->SrcId = GMyDestId ;
                /*
                 * update the timestamp to current time.
                 */
                CS_UTC_TIME(GpMhTfmMessage->TimeStamp) = CS_GET_UTC_TIME ;
                /*
                 * include the checkpoint version of the last-written
                 * checkpoint file in the reply.
                 */
                GpMhTfmMessage->uwMsgSize = sizeof (ULONGWORD) ;
                ((ULONGWORD *)&GpMhTfmMessage[1])[0] =
                    GpMhTfmCheckPoint->ulSequence-1 ;
                rMhTfmSendRaw(GpMhTfmMessage) ; /* reply */
            }
            break ;
        }
        case MHTFM_TF_IS_RESET:  {          /* upstream TF was reset */
            rMhTfmUpstreamTFReset(GpMhTfmMessage) ; /* handle it */
            break ;
        }
        case MHTFM_RECEIVE_READY:  {
            rMhTfmProcessReceiveReady(GpMhTfmMessage) ;
            break ;
        }
        case MHTFM_RELIABLE:  {
            IF_ERROR_TRACE_AND_RETURN(rMhTfmReliableTransmit()) ;
            break ;
        }
        case MHTFM_NONE:  {                 /* generic control message */
            /*
             * dispatch on the canonical TxId which is the first UWORD of
             * the transaction.
             */
            switch(*((UWORD *)GpMhTfmBody))  {
                case CS_TXID_PING:  {
                    rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_RAW_DATA_MODE),FALSE,0) ;
                    rCsSendPingResponse();
                    rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_RAW_DATA_MODE),TRUE,0) ;
                    break;
                }
                case CS_TX_SHUTDOWN:  {
                    GwMhTfmTerminate = TRUE;
                    IF_ERROR_TRACE_AND_RETURN(rCheckPoint()) ;
                    CS_LPRINTF("Shutting down.") ;
                    break ;
                }
                case CS_TXID_LINK_STATUS:  {    /* NetTalker link status */
                    CS_TX_LINK_STATUS *pLinkStat = (void *)GpMhTfmBody ;

                    vMhTfmLinkStatusChange(GpMhTfmMessage->SrcId,
                        CS_LINK_UP(*pLinkStat)) ;
                    break ;
                }
                default:  {
                    CS_LPRINTF("Unknown TXID %04X - ignored.",
                        *((UWORD *)GpMhTfmBody)) ;
                    break;
                }
            }
            break ;
        }
        default:  {                         /* bogus TFM type */
            CS_LPRINTF("Unknown TFM type %02X",GpMhTfmMessage->ucTFMType) ;
            break ;
        }
    }
    return(CS_RETCODE_SUCCESS);
}


#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  rMhTfmLoop - Main Loop for Transaction File Manager
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE 
*       rMhTfmLoop(
*                 void
*       );
*
*-  Description:
*       Retransmit, checkpoint GpMhTfmCheckPoint and loop on incoming messages 
*       to transaction file manager.
*
*-  Algorithm:
*
*       Set GwMhTfmTerminate = FALSE.
*       Post first read on STDMHIN.
*       WHILE NOT GwMhTfmTerminate DO.
*           IF Message on STDMHIN THEN
*               Read it in.
*               CALL MhTfmDispatch
*               Set NeedCP = TRUE.
*               Post new read on STDMHIN.
*           ENDIF.
*           CALL rMhTfmRetransmit to process any retransmissions.
*           IF retransmitting on some RLink THEN
*               NeedCP = TRUE.
*           ENDIF.
*           IF checkpoint timeout THEN
*               Write GpMhTfmCheckPoint to checkpoint file.
*               Set NeedCP = FALSE.
*               Set CPSet = FALSE.
*           ELSE IF NeedCP and not CPSet THEN
*               Set checkpoint timer.
*               Set CPSet = TRUE.
*           ENDIF.
*           IF NOT not retransmitting on any RLink THEN
*               Wait for checkpoint timeout or message in STDMHIN queue.
*           ENDIF.
*       ENDWHILE.
*       RETURN CS_STATUS_SUCCESS.
*
*-  Implicit Inputs:
*       GwMhTfmTerminate
*       GpMhTfmCheckPoint
*       Transaction file with configured name.
*       STDMHIN
*
*-  Implicit Outputs:
*       GpMhTfmCheckPoint
*
*-  Return Values:
*       All unhandled error RETCODEs
*       CS_STATUS_SEVERE:CS_REASON_UNSPECIFIED
*       CS_STATUS_SUCCESS
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       rMhTfmRetransmit to process any retransmissions.
*       rMhTfmDispatch.
*       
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
***************************************************************************
#endif

RETCODE 
rMhTfmLoop  (
        void
){
    RETCODE rStatus ;
    char    sDebug[DEBUG_MSG_SIZE] ;        /* debug buffer */
    UWORD   l ;
    size_t  ItemsRead ;                     /* number of items read */

    /*
     * allocate storage used to hold the current TFM request message and
     * initialize a handy pointer to it.
     */
    GpMhTfmMessage = CS_CALLOC(sizeof(MH_STATUS)+MH_MAX_MSG_SIZE);
    if (GpMhTfmMessage == NULL)  {          /* if failed then */
        rStatus = RETURN_CODE(CS_STATUS_ERROR,MH_TFM_INSUFFICIENT_MEMORY) ;
        LOG_ERROR("CS_ALLOC()", rStatus) ;  /* log this error */
        return(rStatus) ;                   /* return w/status */
    }
    /*
     * post priming read on STDMHIN.
     */
    if (!GbMhReadPending)  {
        IF_ERROR_TRACE_AND_RETURN(
            rCsIoRead(
                GpMhTfmMessage,
                sizeof (char), 
                sizeof(MH_STATUS)+MH_MAX_MSG_SIZE,
                &ItemsRead,
                STDMHIN
            ) 
        )
        GbMhReadPending = TRUE ;
    }
    GpMhTfmBody=(UCHAR *)(GpMhTfmMessage+1) ;
    /*
     * allocate storage used to hold the currently-being-retransmitted
     * message, and initialize a handy pointer to it.
     */
    GpMhTfmRtMessage = CS_CALLOC(sizeof(MH_STATUS)+MH_MAX_MSG_SIZE);
    if (GpMhTfmRtMessage == NULL)  {        /* if failed then */
        rStatus=RETURN_CODE(CS_STATUS_ERROR, MH_TFM_INSUFFICIENT_MEMORY);
        LOG_ERROR("CS_ALLOC()", rStatus) ;  /* log this error */
        return(rStatus) ;                   /* return w/status */
    }
    GpMhTfmRtBody=(UCHAR *)(GpMhTfmRtMessage+1) ;
    while (!GwMhTfmTerminate)  {
        IF_ERROR_TRACE_AND_RETURN(rCsClearEvent(GuwMhEvent)) ;
        if (REASON(rStatus) == CS_REASON_EVENT_WAS_SET)  {
            GbMhReadPending = FALSE ;
            /*
             * we have a new message to process.  check the status and make
             * sure it was a complete message.
             */
            rCsIoControl(STDMHIN,CSIOCTL_GET(CSIOCTL_STATUS),0,&rStatus) ;
            if (rStatus == RETURN_CODE(CS_STATUS_ERROR,MH_BFR_OFLOW))  {
                /*
                 * buffer overflow.  for informational purposes, find out
                 * how many bytes we actually got, and make a log entry.
                 * we're going to die because of the error check just below.
                 */
                rCsIoControl(STDMHIN,CSIOCTL_GET(CSIOCTL_TRANSFER_COUNT),
                    0,&l) ;
                CS_LPRINTF(
                    "TFM: Read buffer overflow %d bytes.",l
                );
            }
            IF_ERROR_TRACE_AND_RETURN(rStatus) ;

            rStatus = rMhTfmDispatch() ;    /* process the message */

            if (GwMhTfmTerminate)  {
                /*
                 * we either got a shutdown message, or something else bad
                 * happened - in either case we're going to bail out. 
                 */
                break ;
            }

            if (rStatus != RETURN_CODE(CS_STATUS_WARNING,
                                       MH_TFM_UNALLOWABLE_OVERFLOW))  {
                IF_ERROR_TRACE_AND_RETURN(rStatus);
            }
            /*
             * post an MH read for the next message, and bail out on any
             * error.
             */
            IF_ERROR_TRACE_AND_RETURN(
                rCsIoRead(
                    GpMhTfmMessage,
                    sizeof (char),
                    sizeof(MH_STATUS)+MH_MAX_MSG_SIZE,
                    &ItemsRead,
                    STDMHIN
                ) 
            )
            GbMhReadPending = TRUE ;
        }
        /*
         * S. Freyder 4-Mar-2001    If we need to checkpoint, do it now!
         */
        if (GbNeedCP)  {                /* we need to checkpoint */
            IF_ERROR_TRACE_AND_RETURN(rCheckPoint()) ;    /* clears NeedCP */
        }
        /*
         * see if time to do "once per minute" processing.
         */
        IF_ERROR_TRACE_AND_RETURN(rCsClearEvent(GuwMinuteEvent)) ;
        if (REASON(rStatus) == CS_REASON_EVENT_WAS_SET)  {
            IF_ERROR_TRACE_AND_RETURN(rCsSetTimer(GuwMinuteEvent,CS_TPS*60,
                GuwMinuteEvent)) ;
            IF_ERROR_TRACE_AND_RETURN(rMhTfmOneMinuteTimer()) ;
        }

        /*
         * modified 29-Sep-1997 S. Freyder so that the retransmit timer is
         * always checked - even when there might be a message pending in
         * the input queue.  this gives the retransmit logic time to run
         * even when the system is hot on input.
         */
        /*
         * check if the retransmit timer has expired.  if so, propagate
         * all pending scans.  the timer is restarted whenever
         * ScanContinue is called.
         */

        IF_ERROR_TRACE_AND_RETURN(rCsClearEvent(GuwBreakEvent)) ;
        if (REASON(rStatus) == CS_REASON_EVENT_WAS_SET)  { 
            GbBreakTimerSet = FALSE ;
            IF_ERROR_TRACE_AND_RETURN(rMhTfmScanPropagate(TRUE)) ;
        }
        /*
         * wait for the next event.
         */
        IF_ERROR_TRACE_AND_RETURN(
            rCsWaitEvents(
                GuwMhEvent,
/*                GuwTFMCPEvent, */
                GuwBreakEvent,
                GuwMinuteEvent,
                CS_NULLEVENT
            )
        );
    }
    return(rStatus);
}
      
#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name:  rMhTfmOpen -- Open all files needed by the TFM.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE 
*       rMhTfmOpen(
*           OPEN_MODE eOpenMode  /* File open mode to use on TFM files.*/
*       );
*
*-
*       Macro call:
*               none
*
*-  Description:
*       Retransmit, checkpoint GpMhTfmCheckPoint and loop on incoming messages 
*       to transaction file manager.
*
*-  Algorithm:
*
*       RETURN CS_STATUS_SUCCESS.
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*       GpMhTfmCheckPoint
*
*-  Return Values:
*       All unhandled error RETCODEs
*       CS_STATUS_SEVERE:CS_REASON_UNSPECIFIED
*       CS_STATUS_SUCCESS
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       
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
***************************************************************************
#endif

RETCODE rMhTfmOpen(
    OPEN_MODE eOpenMode
){
    int     i ;
    MH_RLINK_STATUS *pRLink ;
    RETCODE rStatus = 
        RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED); /* call status */
    MH_CP_BUFFER *pCheckPoint;              /* preserve global set by CpfOpen*/
    MH_RLINK_STATUS *pRLinkStates;          /* ditto */
    CHAR *sFile;
    UWORD uwType;

    GTFHandle = CsIoOpen(TRANSACTION_FILESPEC, eOpenMode, 0);
    if (GTFHandle == 0)  {      /* if transaction file open failed */
        CS_CLPRINTF("Open Transaction File Error") ;
        rCsTranslateFileName(TRANSACTION_FILESPEC,&sFile,&uwType);
        rCsMsgPut(MH_TFM_TF_OPEN_FAILURE,"%s",sFile);
        rStatus = RETURN_CODE(CS_STATUS_ERROR, MH_TFM_TF_OPEN_FAILURE);
        return(rStatus) ;
              /* return w/status */
    }

/* Obtain transaction file size for seek wrapping. */
    IF_ERROR_TRACE_AND_RETURN(
        rCsIoControl(
            GTFHandle,
            CSIOCTL_SIZE,
            0L,
            &GlTFSize
        )
    );

    IF_ERROR_TRACE_AND_RETURN(rMhTfmCpfOpen(CHECKPOINT_FILESPEC1,eOpenMode));
    GCPHandle1=GCPHandle;
    pCheckPoint = GpMhTfmCheckPoint;
    pRLinkStates = GpRLinkStates;
    IF_ERROR_TRACE_AND_RETURN(rMhTfmCpfOpen(CHECKPOINT_FILESPEC2,eOpenMode));
    GCPHandle2=GCPHandle;

/*
 *  IF both checkpoint files are corrupt THEN
 */
    if(GpMhTfmCheckPoint->ulSequence==0
       &&
       pCheckPoint->ulSequence==0
    ){

/*     Put message to log and return error. */
       rCsMsgPut(MH_TFM_TRANSACTION_FILE_CORRUPTED,"");
       return(RETURN_CODE(CS_STATUS_ERROR,MH_TFM_TRANSACTION_FILE_CORRUPTED));
    }

/*
 *  Determine which checkpoint file is more up to date.
 */
    if(GpMhTfmCheckPoint->ulSequence<pCheckPoint->ulSequence){

/*      CPF 1 is more up to date. */
        GCPHandle = GCPHandle2;/* Write to 2 next. */
        CS_FREE(GpMhTfmCheckPoint);
        GpMhTfmCheckPoint=pCheckPoint;
        GpRLinkStates = pRLinkStates;
    }
    else {

/*      CPF 2 is more up to date. */
        GCPHandle = GCPHandle1;/* Write to 1 next. */
        CS_FREE(pCheckPoint);
    }
    GpMhTfmCheckPoint->ulSequence++;       /* Constructing new version */
    for (i=0 ; i<NRLINKS ; i++)  {          /* for each RLink */
        pRLink = INDEX_TO_RLINK_POINTER(i) ;
        pRLink->uwActiveScans = 0 ;         /* zero out scan count */
    }
    return(rMhTfmBuildRLinkIndex()) ;
}


#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name:  rMhTfmClose -- Close all files needed by the TFM.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE 
*       rMhTfmClose(
*           OPEN_MODE eCloseMode  /* File open mode to use on TFM files.*/
*       );
*
*-
*       Macro call:
*               none
*
*-  Description:
*       Retransmit, checkpoint GpMhTfmCheckPoint and loop on incoming messages 
*       to transaction file manager.
*
*-  Algorithm:
*
*       RETURN CS_STATUS_SUCCESS.
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*       GpMhTfmCheckPoint
*
*-  Return Values:
*       All unhandled error RETCODEs
*       CS_STATUS_SEVERE:CS_REASON_UNSPECIFIED
*       CS_STATUS_SUCCESS
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       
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
***************************************************************************
#endif

RETCODE
rMhTfmClose(
    void
){
    RETCODE rStatus = 
        RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED); /* call status */

    IF_ERROR_TRACE_AND_RETURN(rCheckPoint()) ;
    IF_ERROR_TRACE_AND_RETURN(rCsIoClose(GTFHandle)) ;
    GTFHandle = 0 ;
    IF_ERROR_TRACE_AND_RETURN(rCsIoClose(GCPHandle1)) ;
    GCPHandle1 = 0 ;
    IF_ERROR_TRACE_AND_RETURN(rCsIoClose(GCPHandle2)) ;
    GCPHandle2 = 0 ;
    return rStatus;
}

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  rMhTfmMainProc - Start up Transaction File Manager Main Loop
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE rMhTfmMainProc(
*                         void
*       );
*-
*       Macro call:
*               none
*
*-  Description:
*       Initialize transaction file manager and begin processing requests.
*
*-  Algorithm:
*       CALL rCsInit.
*       IF this is the TFM THEN
*           Read in TFM config parameters.   
*           Determine which checkpoint file is most recent and valid.
*           Read it in to GpMhTfmCheckPoint.
*           CALL rMhTfmLoop.
*       ENDIF.
*       RETURN CS_STATUS_SUCCESS.
*
*-  Implicit Inputs:
*       Transaction file with configured name.
*       Checkpoint file with configured name.
*       Configuration file.
*
*-  Implicit Outputs:
*       Transaction file with configured name.
*       Checkpoint file with configured name.
*
*-  Return Values:
*       All unhandled error RETCODEs
*       CS_STATUS_SEVERE:CS_REASON_UNSPECIFIED
*       CS_STATUS_SUCCESS
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*        rCsInit.
*        CsMemAlloc with current size of checkpoint file and assign
*            GpMhTfmCheckPoint
*        rMhTfmRLinksInitialize.
*        rMhTfmLoop.
*       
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
***************************************************************************
#endif

RETCODE 
rMhTfmMainProc(
      void
){
    char    sDebug[DEBUG_MSG_SIZE] ;            /* debug buffer */
    RETCODE rStatus = 
    RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED); /* call status */
    PARSED_STRING  ParsedString ;              /* our config. information */

    rStatus = rCsInit() ;                   /* initialize CS */
    if (!CS_SUCCESS(rStatus))  {            /* if failure */
        LOG_ERROR("rCsInit()", rStatus) ;   /* log the error */
        return(rStatus) ;                   /* return w/status */
    }
    /*
     * initialize TFM listhead.
     */
    PTR_Q_ENTRY(GpTfmList,TfmList) ;    /* get proper pointer */
    QUEUE_INIT(GpTfmList) ;             /* make it an empty list */
    /*
     * initialize scan listhead.
     */
    PTR_Q_ENTRY(GpTfmScanList,TfmScanList) ;    /* get proper pointer */
    QUEUE_INIT(GpTfmScanList) ;             /* make it an empty list */
    /*
     * initialize sync message listhead.
     */
    PTR_Q_ENTRY(GpTfmSyncMsgList,TfmSyncMsgList) ;    /* get proper pointer */
    QUEUE_INIT(GpTfmSyncMsgList) ;             /* make it an empty list */
    /*
     * get our own DESTID - which is the source ID of STDMHOUT.
     */
    rCsIoControl(STDMHOUT,CSIOCTL_GET(CSIOCTL_SOURCE),0,&GTfmDest) ;

    pCsCvt->csflags1.uIsTFM = TRUE;         /* indicate this is TFM task */

    GTfmAlarmHandle = CsIoOpen(MH_TFM_ALARM,Write,CSIO_MH);

    if (GTfmAlarmHandle != 0)  {
        rCsIoControl(GTfmAlarmHandle,
            CSIOCTL_SET(CSIOCTL_FLOW_CONTROL),TRUE,NULL) ;
        rCsIoControl(GTfmAlarmHandle,
            CSIOCTL_SET(CSIOCTL_PRIORITY),255,NULL) ;
    }

    rStatus = rCsConfigFindKey(             /* get config. information */
        MH_TFM_CONFIG_KEY,                  /* the key to search on */
        &ParsedString                       /* buffer to place string */
    ) ;
    if (!(CS_SUCCESS(rStatus)))  {          /* if error */
        LOG_ERROR("rCSConfigFindKey()", rStatus) ;    /* log the error */
        return(rStatus) ;                   /* return w/status */
    }

    if (ParsedString.wNumTokens < 4)  {     /* if insuf. parameters */
        CS_LPRINTF("Insuficent number of TFM parameters") ;
        return(RETURN_CODE(CS_STATUS_ERROR,
            MH_TFM_INSUFFICIENT_PARAMETERS)) ;
    }
    /*
     * set raw data mode for both STDMHIN and STDMHOUT.
     */
    rCsIoControl(STDMHIN,CSIOCTL_SET(CSIOCTL_RAW_DATA_MODE),TRUE,0) ;
    rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_RAW_DATA_MODE),TRUE,0) ;

/*  Realloc increment of rlink array. */
    GuwIncrementRLinkSize = 1;

/*  Configured realloc increment of rlink array. */
    GuwBreakDelay = 
        (UWORD)atoi(ParsedString.sToken[BREAK_DELAY]) ;

/*  Configured number of days allowed before TF wrap around. */
    GlTFMAllowableWrapTime = 
        (LONGWORD)atol(ParsedString.sToken[ALLOWABLE_WRAP]) ;
    
/*  Configured number of bytes to write before checkpoint required. */
    GulCheckPointBlockingFactor = 
        (ULONGWORD)atol(ParsedString.sToken[CP_BLOCKING_FACTOR]) ;

/*  Configured number of bytes that must be available or warning is issued.*/
    GulWrapWarningSize = 
        (ULONGWORD)atol(ParsedString.sToken[WRAP_WARNING_SIZE]) ;

    rStatus = rCsConfigFindKey(
        "TFM_PARAMS2",                  /* the key to search on */
        &ParsedString                   /* buffer to place string */
    ) ;
    if (CS_SUCCESS(rStatus))  {         /* found it */
        GlFenceDays = atol(ParsedString.sToken[1]) ;
        GlFenceMinutes = atol(ParsedString.sToken[2]) ;
        GbTfm1Gateway = (BOOLEAN)(atoi(ParsedString.sToken[3]) != 0) ;
        GlAckMinutes = atol(ParsedString.sToken[4]) ;
    }

    if (CS_SUCCESS(rCsConfigFindKey("TFM_SYNC_CACHE_TTL",&ParsedString)) &&
        ParsedString.wNumTokens >= 1)  {
        GulSyncCacheTTL = atol(ParsedString.sToken[1]) ;
    }
    CS_LPRINTF("Sync cache TTL is %ld seconds\n",GulSyncCacheTTL) ;

    if (CS_SUCCESS(rCsConfigFindKey("TFM_SCAN_BUFFER_SIZE",&ParsedString)) &&
        ParsedString.wNumTokens >= 1)  {
        GstTfmScanBufferSize = atol(ParsedString.sToken[1]) ;
    }
    CS_LPRINTF("Scan buffer size is %lu bytes\n",
        (ULONGWORD)GstTfmScanBufferSize) ;

    /*
     * get a retransmit timer event.
     */
    rStatus = rCsGetEventNumber(&GuwBreakEvent) ;
    if (!(CS_SUCCESS(rStatus)))  {          /* if failed then */
        LOG_ERROR("rCsGetEventNumber()", rStatus) ; /* log this error */
        return(rStatus) ;                   /* return w/status */
    }
    GbBreakTimerSet = FALSE ;               /* mark timer not running */
    /*
     * get an event which will always be set for doing non-blocking tests
     * on pending MH messages with rCsWaitEvents().
     */
    IF_ERROR_TRACE_AND_RETURN(rCsGetEventNumber(&GuwAlwaysSet)) ;
    rCsSetEvent(GuwAlwaysSet) ;             /* stays set forever */
    /*
     * get a checkpoint timer event.
     */
    rStatus = rCsGetEventNumber(&GuwTFMCPEvent) ;
    if (!(CS_SUCCESS(rStatus)))  {          /* if failed then */
        LOG_ERROR("rCsGetEventNumber()", rStatus) ; /* log this error */
        return(rStatus) ;                   /* return w/status */
    }
    /*
     * get the one minute timer event.
     */
    rStatus = rCsGetEventNumber(&GuwMinuteEvent) ;
    if (!(CS_SUCCESS(rStatus)))  {          /* if failed then */
        LOG_ERROR("rCsGetEventNumber()", rStatus) ; /* log this error */
        return(rStatus) ;                   /* return w/status */
    }
    rCsSetEvent(GuwMinuteEvent) ;           /* fire minute timer immediately */
    /*
     * get MH read completion event.
     */
    IF_ERROR_TRACE_AND_RETURN(rCsGetEventNumber(&GuwMhEvent)) ;
    /*
     * set event number which will be used to signal MH read completion.
     */
    rStatus = rCsIoControl(STDMHIN,CSIOCTL_SET(CSIOCTL_EVENT_NUMBER),
        GuwMhEvent, 0) ;
    if (!(CS_SUCCESS(rStatus)))  {          /* if failed then */
        LOG_ERROR("rCsIoControl()", rStatus) ;    /* log this error */
        return(rStatus) ;                   /* return w/status */
    }
    /*
     * set STDMHIN non-blocking.
     */
    rStatus = rCsIoControl(STDMHIN,CSIOCTL_SET(CSIOCTL_BLOCKING),FALSE, 0) ;
    if (!(CS_SUCCESS(rStatus)))  {          /* if failed then */
        LOG_ERROR("rCsIoControl()", rStatus) ;  /* log this error */
        return(rStatus) ;                   /* return w/status */
    }
    /*
     * set up for failed DESTID logging on STDMHOUT.
     */
    rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_SEND_FAIL),
        TFM_NUM_FAIL_DEST,GpMhTfmFailDest) ;

    GbMhReadPending = FALSE ;
    GwMhTfmTerminate = FALSE;
    GbCPSet = FALSE;
    GbNeedCP = FALSE;

    rStatus = rCsConfigFindKey("TFM_ACKALL",&ParsedString) ;
    if (CS_SUCCESS(rStatus))  {
        GbAckAllMessages = atoi(ParsedString.sToken[1]) ;
    }

/* Open files and readbuffers */
    IF_ERROR_TRACE_AND_RETURN(rMhTfmOpen(ReadWrite)); 

    IF_ERROR_TRACE_AND_RETURN(rMhTfmLoop());


    if (CS_SUCCESS(rStatus))  {
        IF_ERROR_TRACE_AND_RETURN(rMhTfmClose());
    }
    return (rStatus);
}

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  rMhTfmMain - Start up Transaction File Manager
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE rMhTfmMain(
*                         void
*       );
*-
*       Macro call:
*               none
*
*-  Description:
*       Initialize transaction file manager and begin processing requests.
*
*-  Algorithm:
*       CALL rMhTfmMainLoop.
*       RETURN CS_STATUS_SUCCESS.
*
*-  Implicit Inputs:
*-  Implicit Outputs:
*
*-  Return Values:
*       All unhandled error RETCODEs
*       CS_STATUS_SEVERE:CS_REASON_UNSPECIFIED
*       CS_STATUS_SUCCESS
*
*-  Messages Generated:
*       None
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
***************************************************************************
#endif

RETCODE 
rMhTfmMain(
      void
){
    RETCODE rStatus = CS_RETCODE_SUCCESS ;

    rStatus  = rMhTfmMainProc( );

    /*
     * if it was an abnormal termination and we have an alarm
     * channel configured, send an alarm.
     */
    if (GbMhTfmAbnormalTermination)  {
        if (GTfmAlarmHandle != 0)  {
            CS_TFM_ALARM_TX TfmAlarm ;
            size_t stLen ;

            TfmAlarm.uwTxId = TX_TFM_ALARM ;
            TfmAlarm.uwAlarmType = TFM_TFM_ABNORMAL_TERMINATION ;

            rCsIoWrite(
                       &TfmAlarm,
                       1,
                       sizeof(TfmAlarm),
                       &stLen,
                       GTfmAlarmHandle
            ) ;
        }
    }
    return (rStatus);
}
