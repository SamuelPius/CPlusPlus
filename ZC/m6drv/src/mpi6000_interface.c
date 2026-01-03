#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_CommandInterface.c - MPI6000 message transport layer functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains functions which comprise a Command Interface
*   abstraction for the MPI6000.   The Command Interface layer provides
*   a message transport.
*
*+  Revision History:
*       12-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_interface.h"
#include "mpi6000_host.h"

#include "mpi6000_udptransport.h"
#include "mpi6000_serialtransport.h"

#include "mpi6000_groupinterface.h"

#include "mpi6000_events.h"
#include "mpi6000_console.h"
#include "mpi6000_firmwaredownload.h"


#define MPI6000_MAX_TIMERS                  30
#define TEMPORARY_MEMORY_SIZE               500


PRIVATE UCHAR
ucAbs(
    int num
) {
    if ( num < 0 ) {
        num = -num ;
    }
    return( (UCHAR) num ) ;
}

PRIVATE void
vSendDatagram(
    CommandInterface    *pCI,
    ByteString          *pbsDatagram
) {
    if ( pCI->bLogMPI6000MessageActivity ) {
        CS_LPRINTF( "Sending message:\n" ) ;
        vLogMessage( pCI, pbsDatagram, TRUE ) ;
    }
    else if ( pCI->bLogActivity ) {
        vLogMessageType( pCI, pbsDatagram, TRUE ) ;
    }
    pCI->pITransport->pvfSendMessage( pCI->pITransport, pbsDatagram ) ;
    pCI->ulTotalMsgsSent ++ ;
}


void
vSendMessage(
    CommandInterface    *pCI,
    ByteString          *pbsMsg
) {
    vBsClear( pCI->pbsOutputMsg ) ;
    vBsAppendByteString( pCI->pbsOutputMsg, pbsMsg ) ;
    /*
     * Write message to MPI6000
     */
    vSendDatagram( pCI, pCI->pbsOutputMsg ) ;
}


void
vSendDataAcknowledgeMsg(
    CommandInterface        *pCI,
    CommandMessageHeader    *pHdr
) {
    UCHAR ucCommandGroup ;
    UCHAR ucCommandType ;
    /*
     * Serialize message into a write buffer
     */
    ucCommandGroup = (UCHAR) ( pHdr->eCommandGroupId ) ;
    ucCommandType = (UCHAR) ( ( pHdr->eCommandType | SCT_DataAcknowledge) & ( ~( SCT_SoftwareFlowControl | SCT_UnsolicitedStatus ) ) ) ;
    vBsClear( pCI->pbsCommandBuilder ) ;
    vBsAppendByte( pCI->pbsCommandBuilder, pCI->ucOutMsgSeqNum ) ;
    vBsAppendByte( pCI->pbsCommandBuilder, ucCommandGroup ) ;
    vBsAppendByte( pCI->pbsCommandBuilder, ucCommandType ) ;
    vBsAppendByte( pCI->pbsCommandBuilder, pHdr->ucCmdSeqNum ) ;
    vBsAppendInt16( pCI->pbsCommandBuilder, GIR_SynchronousControlDataAcknowledge ) ;
    vBsAppendByte( pCI->pbsCommandBuilder, pHdr->ucMsgSeqNum ) ;
    /*
     * Send acknowledgement message to MPI6000 without queueing.
     */
    vSendMessage( pCI, pCI->pbsCommandBuilder ) ;
}


void
vSendNextQueuedMessage(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI
) {
    if ( !bQueueEmpty( pCGI->pWriteQueue ) ) {
        vSendMessage( pCI, pbsGetActiveIoBuffer( pCGI ) ) ;
    }        
}


PRIVATE UCHAR
ucPreviousSequenceNumber(
    UCHAR   ucSequenceNumber
) {
    if ( ucSequenceNumber == 0 ) {
        return( 255 ) ;
    }
    return( (UCHAR) ( ucSequenceNumber - 1 ) ) ;
}


void
vProcessMpi6000Msg(
    void                *pvCI,
    ByteString          *pMsgBuf
) {
    CommandInterface        *pCI = pvCI ;
    CommandGroupInterface   *pCGI = NULL ;
    UCHAR                   ucExpectedMsgSeqNum ;
    UWORD                   uwResponseCode ;
    CommandMessageHeader    InputHdr ;

    pCI->ulTotalMsgsReceived ++ ;
    /*
     * Log the message
     */
    if ( pCI->bLogMPI6000MessageActivity ) {
        CS_LPRINTF( "Received message:\n" ) ;
        vLogMessage( pCI, pMsgBuf, FALSE ) ;
    }
    else if ( pCI->bLogActivity ) {
        vLogMessageType( pCI, pMsgBuf, FALSE ) ;
    }
    if ( pCI->bDeafMode ) {
        CS_LPRINTF( "Message not processed due to Deaf mode.\n" ) ;
        return ;
    }
    /*
     * Discard incoming messages if the datalink is off
     */
    if ( ( pCI->eOpState == OpState_Initializing ) || ( pCI->eOpState == OpState_Purging ) ) {
        if ( pCI->bLogMPI6000MessageActivity ) {
            CS_LPRINTF( "Discarding buffered incoming message while datalink is initializing.\n" ) ;
        }
        /*
        * Acknowledge non-acknowledge message
        */
        vBsReset( pMsgBuf ) ;
        vDeserialize_CommandMessageHeader( pMsgBuf, &InputHdr ) ;
        if ( ( InputHdr.eCommandType & SCT_DataAcknowledge ) == 0 ) {
            vSendDataAcknowledgeMsg( pCI, &InputHdr ) ;
        }
        vDeclareOperationalEvent( pCI, OpEvent_DataPurged ) ;
        return ;
    }
    ucExpectedMsgSeqNum = pCI->ucInMsgSeqNum ;
    /*
     * msgSeq Type GroupId cmdSeq response [data]
     */
    vBsReset( pMsgBuf ) ;
    vDeserialize_CommandMessageHeader( pMsgBuf, &InputHdr ) ;
    /*
     * search through list of CommandGroupInterfaces and call appropriate handler
     */     
    pCGI = pFindCommandGroupInterface( pCI, InputHdr.eCommandGroupId ) ;
    if ( pCGI == NULL ) {
        /*
         * Group not found, do not reply.
         */
        CS_LPRINTF( "Invalid Comand Group ID, %u.\n", InputHdr.eCommandGroupId ) ;
        return ;
    }
    pCGI->Stats.ulTotalReceivedMessages ++ ;
    /*
     * Check for Acknowledge
     */
    if ( InputHdr.eCommandType & SCT_DataAcknowledge ) {
        uwResponseCode = uwBsGetNextInt16( pMsgBuf ) ;
        if ( uwResponseCode == GIR_SynchronousControlDataAcknowledge ) {
            if ( !bQueueEmpty( pCGI->pWriteQueue ) ) {
                /*
                 * Make sure command sequence number matches.
                 */
                ByteString *pbsPendingMsg = pbsGetActiveIoBuffer( pCGI ) ; 
                UCHAR ucExpectedSequenceNumber = ucBsGetByteAt( pbsPendingMsg, 0 ) ;
                UCHAR ucAckedSequenceNumber = ucBsGetNextByte( pMsgBuf ) ;
                if ( ucAckedSequenceNumber != ucExpectedSequenceNumber ) {
                    CS_LPRINTF( "%s: Message sequence number mismatch in ACK, expected %u, got %u.\n",
                        pCGI->sName, ucExpectedSequenceNumber, ucAckedSequenceNumber ) ;
                    CS_LPRINTF( "%s: Discarding ACK message with incorrect message sequence number.\n", pCGI->sName ) ;
                }
                else {
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_AckReceived ) ;
                }
            }
            else {
                CS_LPRINTF( "Discarding ACK message because write queue is empty.\n" ) ;
            }
        }
        else if ( uwResponseCode == GIR_SynchronousSystemCommandError ) {
            vSendDataAcknowledgeMsg( pCI, &InputHdr ) ;
            vIncrementIncomingMessageSequenceNumber( pCI ) ;
        }
        else {
            CS_LPRINTF( "Unexpected response code %s received with Acknowledge attribute, ignored.\n", 
                sResponseCode( pCI, pCGI->eCommandGroupId, uwResponseCode ) ) ;
        }
        return ;
    }
    /*
     * Provide a feature to test the retransmit logic within the reader.
     *
     * Ignore the reception of a message for a configurable number of times
     * to simulate a lost packet.
     */
    if ( pCI->ucMessageIgnoreCount < pCI->pCfg->ucMessageIgnoreCount ) {
        CS_LPRINTF( "Received message ignored (%u/%u).\n", 
            pCI->ucMessageIgnoreCount, pCI->pCfg->ucMessageIgnoreCount ) ;
        pCI->ucMessageIgnoreCount ++ ;
        return ;
    }
    pCI->ucMessageIgnoreCount = 0 ;
    /*
     * Configurably suppress ACK responses 
     */
    if ( pCI->ucAckSuppressCount < pCI->pCfg->ucAckSuppressCount ) {
        CS_LPRINTF( "ACK response suppressed (%u/%u).\n",
            pCI->ucAckSuppressCount, pCI->pCfg->ucAckSuppressCount ) ;
        pCI->ucAckSuppressCount ++ ;
    }
    else {
        /*
         * Acknowledge non-acknowledge message
         */
        vSendDataAcknowledgeMsg( pCI, &InputHdr ) ;
        pCI->ucAckSuppressCount = 0 ;
    }
    /*
     * Process Message
     */
    if ( InputHdr.ucMsgSeqNum != ucExpectedMsgSeqNum ) {
        /*
         * Message sequence numbers do not match, see if Resync attribute is set 
         * for this message.
         *
         * If Resync attribute is present, then the other side knows that the sequence
         * numbers are wrong and is in the process of resynchronizing.
         */
        if ( ( InputHdr.eCommandType & SCT_MessageSequenceNumberResync ) == 0 ) {

            CS_LPRINTF( "Message sequence number error, expected %u, got %d, delta is %u.\n",
                ucExpectedMsgSeqNum, InputHdr.ucMsgSeqNum, ucAbs( ucExpectedMsgSeqNum - InputHdr.ucMsgSeqNum ) ) ;
            /*
             * The most likely cause of a sequence number error is a retransmitted message
             * from the reader because it did not receive an ACK from us quickly enough.
             */
            if ( InputHdr.ucMsgSeqNum == ucPreviousSequenceNumber( ucExpectedMsgSeqNum ) ) {
                CS_LPRINTF( "Received message with previous sequence number (%u). Ignoring probable retransmitted message.\n",
                    ucPreviousSequenceNumber( ucExpectedMsgSeqNum ) ) ;
                /*
                 * Keep track of total number of retransmits for tuning purposes.
                 */
                pCGI->Stats.uwTotalRetransmits ++ ;
                /*
                 * The message must not be processed again.
                 */            
                return ;
            }
            else {
                /*
                 * Start message sequence number resynchronization process
                 */
                if ( pCI->eSyncState == InSync ) {
                    vSetSyncState( pCI, OutOfSync ) ;
                    vSetIncomingMessageSequenceNumber( pCI, (UCHAR) ( InputHdr.ucMsgSeqNum + 1 ) ) ;
                    vSetSyncState( pCI, InSync ) ;
                }
            }
        }
    }
    else {
        vIncrementIncomingMessageSequenceNumber( pCI ) ;
    }
    if ( InputHdr.eCommandType & SCT_UnsolicitedStatus ) {
        pCGI->Stats.ulTotalUnsolicitedResponses ++ ;
    }
    /*
     * Process message, unless it has acknowledge attribute
     */
    if ( ( InputHdr.eCommandType & SCT_DataAcknowledge ) == 0 ) {
        pCGI->pHandler( pCGI, &InputHdr, pMsgBuf ) ;
    }
}


void
vProcessMpi6000Bytes(
    void        *pvCI,
    UCHAR       *pucBytes,
    UCHAR       ucLength
) {
    CommandInterface *pCI = pvCI ;
    ByteString bsBytes ;
    /*
     * provide a ByteString view of the incoming data to the transport layer
     */
    vBsAttachToByteArray( &bsBytes, pucBytes, ucLength, ucLength ) ;
    pCI->pITransport->pvfProcessBytes( pCI->pITransport, &bsBytes ) ;
}


void
vProcessDiagPortLine(
    void                *pvCI,
    ByteString          *pbsData
) {
    pvCI = pvCI ;
    /*
     * Just log any output from the diag port.
     */
    CS_LPRINTF( "Diag: \"%s\"\n", (char*) pucBsGetByteArray( pbsData ) ) ;
}


void
vSendDiagPortCommand(
    CommandInterface        *pCI,
    CHAR                    *sCommand
) {
    size_t len = strlen( sCommand ) ;
    if ( len > 0 ) {
        if ( pCI->bLogActivity ) {
            CS_LPRINTF( "Sending \"%s\" to diag port.\n", sCommand ) ;
        }
        vSendDiagPortBytes( pCI->pvHostContext, (void*) sCommand, (UWORD) len ) ;
    }
}


void
vSendReaderDiagnosticRequest(
    CommandInterface        *pCI
) {
    if ( pCI->pCfg->sDiagnosticRequest == NULL ) {
        return ;
    }
    if ( pCI->pCfg->sDiagnosticRequest[ 0 ] == 0 ) {
        return ;
    }
    if ( pCI->bLogActivity ) {
        CS_LPRINTF( "Requesting reader diagnostic.\n" ) ;
    }
    vSendDiagPortCommand( pCI, pCI->pCfg->sDiagnosticRequest ) ;
}


void
vSendModeChangeDiagnostic(
    CommandInterface        *pCI
) {
    if ( pCI->pCfg->sModeChangeDiagnostic == NULL ) {
        return ;
    }
    if ( pCI->pCfg->sModeChangeDiagnostic[ 0 ] == 0 ) {
        return ;
    }
    vSendDiagPortCommand( pCI, pCI->pCfg->sModeChangeDiagnostic ) ;
}


void
vMpi6000PeriodicTimer(
    void    *pContext
) {
    CommandInterface *pCI = (CommandInterface*) pContext ;
    vTickTimers( pCI->pMultiTimer ) ;
}


PRIVATE void
vSendMpi6000ByteString(
    void        *pvCI,
    ByteString  *pbsBytes
) {
    CommandInterface *pCI = pvCI ;
    if ( !pCI->bMuteMode ) {
        vSendMpi6000Bytes( pCI->pvHostContext,
            pucBsGetByteArray( pbsBytes ), (UCHAR) ulBsLength( pbsBytes ) ) ;
    }
    else {
        CS_LPRINTF( "Message not sent due to Mute mode.\n" ) ;
    }
}

PRIVATE void
vProcessTraceDebugData(
    void        *pvCI,
    ByteString  *pbsBytes
) {
    CommandInterface *pCI = pvCI ;
    /*
     * Forward the message to the client if the interface
     * has been enabled.
     */
    if ( pCI->bTraceDebugChannelEnabled ) {
        vProcessOutOfBandMessage( pCI, pbsBytes ) ;
    }
}

void
vPackReaderResetHardCommand(
    CommandInterface        *pCI,
    ByteString              *pbsMsg,
    CHAR                    *sPattern
) {
    pCI = pCI ;
    vBsClear( pbsMsg ) ;
    vBsAppendHexString( pbsMsg, sPattern ) ;
    vBsSetLength( pbsMsg,  8 ) ;
    vBsSetLength( pbsMsg, 64 ) ; 
}

void
vSendReaderResetHardCommand(
    CommandInterface        *pCI
) {
    vPackReaderResetHardCommand( pCI, pCI->pbsCommandBuilder, "FFFFFFFFFFFFFFFF" ) ;
    pCI->pITransport->pvfSendBytes( pCI->pITransport, pCI->pbsCommandBuilder ) ;

    vPackReaderResetHardCommand( pCI, pCI->pbsCommandBuilder, "0000000000000000" ) ;
    pCI->pITransport->pvfSendBytes( pCI->pITransport, pCI->pbsCommandBuilder ) ;

    vPackReaderResetHardCommand( pCI, pCI->pbsCommandBuilder, "B0B5DEADBEEFCAFE" ) ;
    pCI->pITransport->pvfSendBytes( pCI->pITransport, pCI->pbsCommandBuilder ) ;
}


void
vResetDriver(
    CommandInterface        *pCI
) {
    vMpi6000DatalinkReset( pCI ) ;
    vDeclareOperationalEvent( pCI, OpEvent_CommunicationFailure ) ;
}

void 
vMpi6000DatalinkReset(
    CommandInterface        *pCI
) {
    CommandGroupInterface   *pCGI ;
    
    pCI->eErrorLogFetchState = ErrorLogFetch_Idle ;
    
    pCI->bModeChangeInProgress = FALSE ;
    if ( pCI->bFirmwareDownloadInProgress ) {
        vStopFirmwareDownload( pCI ) ;
    }
    /*
     * The outgoing message sequence number is allowed to increment across data
     * link resets to avoid a situation where the reader rejects a message because
     * it has the same sequence number as the last message it processed.
     */
    vSetIncomingMessageSequenceNumber( pCI, 0 ) ; 
    vSetSyncState( pCI, InSync ) ;

    vCancelTimer( pCI->pStatusTimer ) ;
    /*
     * Propagate reset to command groups
     */
    vResetListIterator( pCI->pCommandGroupList ) ;
    while ( bIterateList( pCI->pCommandGroupList, (void**) &pCGI ) ) {
        vResetCommandGroupInterface( pCGI ) ;
    }
    vClearQueue( pCI->pSerializationQueue ) ;
}


ULONGWORD 
ulGetCurrentTime(
    void
) {
    return( ulGetHostTime() ) ;
}


void
vStartupTimerHandler( 
    void                    *pvContext,
    UWORD                   uwTimerId
) {
    CommandInterface        *pCI = (CommandInterface*) pvContext ;
    pCI = pCI ;
    uwTimerId = uwTimerId ;
}

PRIVATE CommandInterface *
pCreateCommandInterface(
    void                    *pvHostContext,
    MPI6000_CFG             *pCfg
) {
    CommandInterface    *pCI = pvCsAllocateOrDie( sizeof *pCI ) ;       /* zeroes memory */

    pCI->pvHostContext = pvHostContext ;                                /* Save host context pointer for later event deliveries */
    pCI->pCfg = pCfg ;                                                  /* Save reference to external configuration block */
    pCI->pMemory = pInitializeTemporaryMemory( TEMPORARY_MEMORY_SIZE ) ;/* Allocate temporary memory pool */
    /*
     * Copy startup configuration options from the config file
     */
    vSetLoggingOptionsToConfiguredSettings( pCI ) ;
    vZeroStatistics( pCI ) ;
    /*
     * Create timer multiplexor
     */
    pCI->pMultiTimer = pCreateMultiTimer( MPI6000_MAX_TIMERS, pCfg->uwBasicTimerInterval ) ;
    /*
     * create transport layer according to configuration
     */
    if ( pCI->pCfg->ucProtocol == 0 ) {
        pCI->pITransport = pCreateUdpTransport( pCI,
            vSendMpi6000ByteString, vProcessMpi6000Msg, vSendDialogAuditRecord, vProcessTraceDebugData ) ;
    }
    else {
        pCI->pITransport = pCreateSerialTransport( pCI,
            vSendMpi6000ByteString, vProcessMpi6000Msg, vSendDialogAuditRecord, vProcessTraceDebugData ) ;
    }
    
    vInitializeCommandRequestQueue( pCI ) ;
    
    pCI->bDeafMode = FALSE ;
    pCI->bMuteMode = FALSE ;
    pCI->ucMessageIgnoreCount = 0 ;

    pCI->pbsOutputMsg = pBsCreateByteString( MPI6000_MAX_MSG_SIZE ) ;
    vBsSetBigEndian( pCI->pbsOutputMsg ) ;
    
    pCI->pbsLogTemp = pBsCreateByteString( MPI6000_MAX_MSG_SIZE ) ;
    vBsSetBigEndian( pCI->pbsLogTemp ) ;
    
    pCI->pbsCommandBuilder = pBsCreateByteString( MPI6000_MAX_MSG_SIZE ) ;
    vBsSetBigEndian( pCI->pbsCommandBuilder ) ;    
    /*
     * Initialize driver
     */
    vInitializeDriver( pCI ) ;
    /*
     * Start communication process
     */
    vResetDriver( pCI ) ;
    return( pCI ) ;
}


void *
pvCreateMpi6000Interface(
    void        *pvHostContext,
    MPI6000_CFG *pCfg
) {
    return( (void*) pCreateCommandInterface( pvHostContext, pCfg ) ) ;
}
