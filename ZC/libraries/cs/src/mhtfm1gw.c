/* MHTFM1GW.C - TFM1 gateway extensions for NetTalker. */

#include <string.h>
#include <time.h>
#include "cs.h"
#include "tptxdef.h"
#include "csintrnl.h"
#include "mhintrnl.h"
#include "mhtfmint.h"
#include "mhtfsrch.h"
#include "mhtfm1gw.h"

#define MAX_SYNC_RLINKS 500

#define TFM_FORWARD_PRIORITY 1  /* priority to forward message @ head */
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

#define CompId MH

static DESTID GTfm1DestId = 0 ;     /* default to "not a tfm1 downstream" */
static BOOLEAN GbGateway = FALSE ;  /*  and not in gateway mode */
static RLINK_SYNC_MSG *GpSync ;     /* -> sync message */

#if 0
#define CS_SYNCLOG_DO CS_COMMENT_DO
#define CS_SLPRINTF CS_CLPRINTF
#else
#define CS_SYNCLOG_DO 1
#define CS_SLPRINTF CS_LPRINTF
#endif

BOOLEAN
bTfm1GwInit(
    PARSED_STRING *pStr
){
    RETCODE rc ;

    rc = rCsConfigFindKey(
        "DOWNSTREAM_TFM1_DESTID",   /* the key to search on */
        pStr
    ) ;
    if (CS_SUCCESS(rc))  {          /* found it */
        GTfm1DestId = atoi(pStr->sToken[1]) ;
        if (GTfm1DestId != 0)  {
            GbGateway = TRUE ;
            GpSync = CS_CALLOC(RLINK_SYNC_MSG_SIZE_NRLINKS(MAX_SYNC_RLINKS)) ;
            if (GpSync == NULL)  {
                return(FALSE) ;
            }
        }
        CS_LPRINTF("TFM1 gateway mode enabled.\n") ;
        GpSync->ReqDestId = GTfm1DestId ;   /* set requestor ID */
        GpSync->Header.ucTFMType = MHTFM_SYNC ;
        GpSync->Header.Priority = 255 ;
    }
    return(TRUE) ;
}

void
vSendSyncMsg(
    void
){
    RETCODE rc ;
    size_t stLen ;

    if (GpSync->uwNumRLinks != 0)  {
        GpSync->Header.uwMsgSize = RLINK_SYNC_MSG_SIZE(*GpSync) ;
        GpSync->Header.DestId = GpSync->RLScan[0].Id.Destination ;
        GpSync->Header.SrcId = GpSync->RLScan[0].Id.Source ;
        if (CS_SYNCLOG_DO)  {
            UWORD i ;

            CS_SLPRINTF("Sync message:\n") ;
            for (i=0 ; i<GpSync->uwNumRLinks ; i++)  {
                CS_SLPRINTF("%5d %5d %10lu\n",
                    GpSync->RLScan[i].Id.Destination,
                    GpSync->RLScan[i].Id.Source,
                    GpSync->RLScan[i].ulSequence
                ) ;
            }
        }
        rc = rCsIoWrite(GpSync,1,
            sizeof (MH_STATUS)+GpSync->Header.uwMsgSize,
            &stLen,
            STDMHOUT) ;
        if (!CS_SUCCESS(rc))  {
            CS_LPRINTF("SendSync status %u reason %u\n",STATUS(rc),REASON(rc)) ;
        }
    }
    else  {
        CS_LPRINTF("No RLinks in sync message!\n") ;
    }
}

void
vPopulateSyncMsg(
    MH_STATUS *pMsg
){
/*
 * update the sequence number associated with the RLink implied by the
 * specified message header to the sequence number contained in the
 * specified message header.  add new RLinks to the sync message as
 * required.
 */

#if defined(DOCUMENTATION)
typedef struct  {
    MH_STATUS   Header PACKED ;         /* sync message header */
    UWORD       uwTxId ;                /* transaction ID */
    DESTID      ReqDestId PACKED ;      /* requestor DESTID */
    UWORD       uwNumRLinks PACKED ;    /* # of entries in RLScan */
    MH_RLINK_SYNC_INFO RLScan[1] PACKED ;  /* per-RLink sync info */
} RLINK_SYNC_MSG ;
#endif

    UWORD   i ;
    MH_RLINK_SYNC_INFO *pInfo ;

    pInfo = GpSync->RLScan ;
    /*
     * note that the RLink source and dest values are reversed between
     * a TFM1 retransmit and a TFM2 sync message.
     */
    for (i=0 ; i<GpSync->uwNumRLinks ; i++,pInfo++)  {
        if (pInfo->Id.Source == pMsg->DestId &&
            pInfo->Id.Destination == pMsg->SrcId)  {   /* found it */
            break ;
        }
    }
    if (i >= GpSync->uwNumRLinks)  {    /* didn't find it */
        if (GpSync->uwNumRLinks < MAX_SYNC_RLINKS)  {   /* room to grow */
            GpSync->uwNumRLinks++ ;
        }
        else  {
            CS_LPRINTF("Too many RLinks in sync msg!") ;
            pInfo-- ;                   /* overwrite last entry */
        }
        pInfo->Id.Source = pMsg->DestId ;
        pInfo->Id.Destination = pMsg->SrcId ;
        pInfo->Position = MHTFM_POSITION_UNKNOWN ;
    }
    pInfo->ulSequence = pMsg->ulSequence ;
}

BOOLEAN
bTfm1GwOutgoingMessage(
    MH_STATUS *pMsg
){
/*
 * called when a message has been received from the local MH and is about to
 * be sent to the ''net.  strips trailers when in gateway mode and ignores
 * all control messages.
 */
    if (GbGateway)  {
        if (pMsg->ucTFMType & MH_MSG_TRAILER_PRESENT)  {
            pMsg->ucTFMType = TFM_TYPE(pMsg->ucTFMType) ;
            pMsg->uwMsgSize -= MH_MSG_TRAILER_GET_SIZE(pMsg,
                &pMsg[1]) ;
        }
        if (pMsg->ucTFMType != MHTFM_NONE &&
            pMsg->ucTFMType != MHTFM_RELIABLE)  {
            CS_LPRINTF("Outgoing TFM control message type %02X ignored\n",
                pMsg->ucTFMType) ;
            return(FALSE) ;
        }
    }
    return(TRUE) ;
}

BOOLEAN
bTfm1GwIncomingMessage(
    MH_STATUS *pMsg
){
/*
 * called when a message has been received from the 'net and is about to be
 * injected into the local MH.  returns T/F indication of whether or not
 * the message should be sent.
 */
    if (!GbGateway)  {              /* not in gateway mode */
        return(TRUE) ;              /* pass all */
    }
    switch (pMsg->ucTFMType)  {
        case MHTFM1_NONE:  {
            return(TRUE) ;          /* pass non-guaranteed */
        }
        case MHTFM1_BUMP_ACK:  {
            vPopulateSyncMsg(pMsg) ;
            break ;
        }
        case MHTFM1_RETRANSMIT:  {  /* same as MHTFM_SYNC */
            /* 
             * the test below looks strange - as if the first test could
             * be omitted.  the first test checks to make sure that the
             * message is long enough to include the uwNumRLinks field in the
             * secondary header.  if not, then it is "uninitialized" data
             * so we don't look at it.  also, based on these checks, a SYNC
             * message can never be accepted as valid unless it contains at
             * least one RLink.  a quick check of the TFM2 code will show that
             * zero-RLink SYNC messages are considered "empty", and are never
             * sent.
             */
            if (pMsg->uwMsgSize >= RLINK_SYNC_MSG_SIZE_NRLINKS(1) &&
                pMsg->uwMsgSize ==
                RLINK_SYNC_MSG_SIZE((*(RLINK_SYNC_MSG *)pMsg)))  {
                /*
                 * this is a TFM2 sync message - disable gateway mode
                 * and send it through.
                 */
                GbGateway = FALSE ; /* disable gateway mode */
                CS_LPRINTF(
                    "Detected downstream TFM2 system, gateway disabled.\n") ;
                return(TRUE) ;      /* send it through */
            }
            else  {
                vPopulateSyncMsg(pMsg) ;
                vSendSyncMsg() ;
            }
            break ;
        }
    }
    return(FALSE) ;                 /* don't send */
}

void
vTfm1GwLinkStatusChange(
    BOOLEAN bLinkUp
){
    // unused parameter
    (void)bLinkUp;
    
    bLinkUp = 0 ;
    GbGateway = (GTfm1DestId != 0) ;
}
