#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_groupinterface.c - MPI6000 Group Interface functions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains functions which are common to all of the Command
*   Groups.
*
*+  Revision History:
*       20-Jan-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_ITransport.h"

#include "mpi6000_msgs.h"
#include "mpi6000_interface.h"
#include "mpi6000_groupinterface.h"
#include "mpi6000_systeminterface.h"
#include "mpi6000_modecommand.h"
#include "mpi6000_rftransceiver.h"
#include "mpi6000_digitalio.h"
#include "mpi6000_tagconfiguration.h"
#include "mpi6000_diagnosticinterface.h"

#include "mpi6000_events.h"

#define MPI6000_WRITE_QUEUE_FULL_SIZE       10 

CHAR *
sCommandCode(
    CommandInterface        *pCI,
    CommandGroupId          eCommandGroupId,
    UWORD                   uwCommand
) {
    switch ( eCommandGroupId ) {
        case CGI_SystemInterface : {
            return( sSystemInterfaceCommand( pCI->pMemory, (SystemInterfaceCommand) uwCommand ) ) ;
        }
        case CGI_ModeCommand : {
            return( sModeCommandCommand( pCI->pMemory, (ModeCommandCommand) uwCommand ) ) ;
        }
        case CGI_RfTransceiver : {
            return( sRfTransceiverCommand( pCI->pMemory, (RfTransceiverCommand) uwCommand ) ) ;
        }
        case CGI_TagTransactionConfiguration : {
            return ( sTagTransactionConfigurationCommand( pCI, (TagTransactionConfigurationCommand) uwCommand ) ) ;
        }
        case CGI_DigitalIo : {
            return ( sDigitalIoCommand( pCI->pMemory, (DigitalIoCommand) uwCommand ) ) ;
        }
        case CGI_Diagnostic : {
            return ( sDiagnosticInterfaceCommand( pCI->pMemory, (DiagnosticInterfaceCommand) uwCommand ) ) ;   
        }
        default : {
            CHAR *sDisplay = pcAllocateTemporaryMemory( pCI->pMemory, 16 ) ;
            sprintf( sDisplay, "0x%04x", uwCommand ) ;
            return( sDisplay ) ;
        }
    }
} 

CHAR *
sResponseCode(
    CommandInterface        *pCI,
    CommandGroupId          eCommandGroupId,
    UWORD                   uwResponse
) {
    switch ( eCommandGroupId ) {
        case CGI_SystemInterface : {
            return( sSystemInterfaceResponse( pCI->pMemory, (SystemInterfaceResponse) uwResponse ) ) ;
        }
        case CGI_ModeCommand : {
            return( sModeCommandResponse( pCI->pMemory, (ModeCommandResponse) uwResponse ) ) ;
        }
        case CGI_RfTransceiver : {
            return( sRfTransceiverResponse( pCI->pMemory, (RfTransceiverResponse) uwResponse ) ) ;
        }
        case CGI_TagTransactionConfiguration : {
            return ( sTagTransactionConfigurationResponse( pCI->pMemory, (TagTransactionConfigurationResponse) uwResponse ) ) ;
        }
        case CGI_DigitalIo : {
            return ( sDigitalIoResponse( pCI->pMemory, (DigitalIoResponse) uwResponse ) ) ;
        }
        case CGI_Diagnostic : {
            return( sDiagnosticInterfaceResponse( pCI->pMemory, (DiagnosticInterfaceResponse) uwResponse ) ) ;
        }
        default : {
            CHAR *sDisplay = pcAllocateTemporaryMemory( pCI->pMemory, 16 ) ;
            sprintf( sDisplay, "0x%04x", uwResponse ) ;
            return( sDisplay ) ;
        }
    }
} 

void
vLogCommandResponse(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    UWORD                   uwResponseCode,
    UWORD                   uwCommandCode
) {
    if ( pCI->bLogMPI6000MessageActivity ) {
        CS_LPRINTF( "%s: Received %s response for %s.\n",
            pCGI->sName, 
            sResponseCode( pCI, pCGI->eCommandGroupId, uwResponseCode ),
            sCommandCode( pCI, pCGI->eCommandGroupId, uwCommandCode ) ) ;
    }
}

void
vLogNoCommandResponseHandler(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    UWORD                   uwResponseCode,
    UWORD                   uwCommandCode
) {
    if ( pCI->bLogMPI6000MessageActivity ) {
        CS_LPRINTF( "%s: No handler for %s response for %s.\n",
            pCGI->sName, 
            sResponseCode( pCI, pCGI->eCommandGroupId, uwResponseCode ),
            sCommandCode( pCI, pCGI->eCommandGroupId, uwCommandCode ) ) ;
    }
}

/**************************************************************************************************
 *
 * Message Sequence Resync Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pMessageSequenceResyncCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamMessageSequenceResyncCommand, 1 )
        BS_BITFIELD( MessageSequenceResyncCommand,  "Next Expected Message Sequence Number",  ucNewMessageSequenceNumber,        0,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamMessageSequenceResyncCommand ) ;
}

/**************************************************************************************************
 *
 * Message Sequence Error Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pMessageSequenceErrorResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamMessageSequenceErrorResponse, 2 )
        BS_BITFIELD( MessageSequenceErrorResponse,      "Expected Message Sequence Number",  ucExpectedMessageSequenceNumber,        0,  -8 ),
        BS_BITFIELD( MessageSequenceErrorResponse,      "Received Message Sequence Number",  ucReceivedMessageSequenceNumber,        8,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamMessageSequenceErrorResponse ) ;
}

/**************************************************************************************************
 *
 * Message Length Error Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pMessageLengthErrorResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamMessageLengthErrorResponse, 4 )
        BS_BITFIELD( MessageLengthErrorResponse,        "Expected Message Length",          uwExpectedMessageLength,                 0,  -16 ),
        BS_BITFIELD( MessageLengthErrorResponse,        "Received Message Length",          uwReceivedMessageLength,                16,  -16 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamMessageLengthErrorResponse ) ;
}

/**************************************************************************************************
 *
 * Command Sequence Error Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pCommandSequenceErrorResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamCommandSequenceErrorResponse, 2 )
        BS_BITFIELD( CommandSequenceErrorResponse,      "Expected Command Sequence Number",  ucExpectedCommandSequenceNumber,        0,  -8 ),
        BS_BITFIELD( CommandSequenceErrorResponse,      "Received Command Sequence Number",  ucReceivedCommandSequenceNumber,        8,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamCommandSequenceErrorResponse ) ;
}

/**************************************************************************************************
 *
 * Sub-Command Error Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSubCommandErrorResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSubCommandErrorResponse, 2 )
        BS_BITFIELD( SubCommandErrorResponse,           "Sub-Command",                      uwSubCommand,                            0,  -16 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSubCommandErrorResponse ) ;
}

UWORD
uwHandleCommonResponses(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    UWORD                   uwResponseCode,
    ByteString              *pbsMsg
) {
    UWORD uwResponseFlags = 0 ;
    switch ( uwResponseCode ) {                
        case GIR_SynchronousMessageLengthError : {
            MessageLengthErrorResponse response ;
            if ( bUnpackGroupMessageBitStream( pCI, pMessageLengthErrorResponse(), pbsMsg, &response, sizeof response ) ) {
                
                CS_LPRINTF( "%s: Reader reports message length error,  expected %u bytes received %u bytes.\n", 
                    pCGI->sName,
                    response.uwExpectedMessageLength, response.uwReceivedMessageLength ) ;
            }
            break ;
        }
        case GIR_SynchronousMessageSequenceError : {
            MessageSequenceErrorResponse response ;
            if ( bUnpackGroupMessageBitStream( pCI, pMessageSequenceErrorResponse(), pbsMsg, &response, sizeof response ) ) {
                /*
                 * MPI6000 has already set its next expected incoming message sequence number based on the
                 * number that it just received.  No need to change the outgoing message sequence number.
                 *
                 * The current command is still executing....
                 */
                CS_LPRINTF( "%s: Reader reports message sequence number error, expected %u, received %u.\n", pCGI->sName,
                    response.ucExpectedMessageSequenceNumber, response.ucReceivedMessageSequenceNumber ) ;
            }
            break ;
        }
        case GIR_SynchronousMessageQueueFullError : {
            /*
             * All current versions of the reader do not support queued commands.
             *
             * This event should never occur.
             */
            break ;
        }
        case GIR_SynchronousCommandGroupError : {
            /*
             * Bad message format from reader.  Do NOT acknowledge the message.
             */
            uwResponseFlags = 1 ;
            break ;
        }
        case GIR_SynchronousCommandTimeoutError : {
            break ;
        }
        case GIR_SynchronousCommandNACKError : {
            break ;
        }
        case GIR_SynchronousCommandFailedError :
        case GIR_AsynchronousCommandFailedError : {
            SubCommandErrorResponse response ;
            if ( bUnpackGroupMessageBitStream( pCI, pSubCommandErrorResponse(), pbsMsg, &response, sizeof response ) ) {
                CS_LPRINTF( "Reader reports %s command failure.\n", sCommandCode( pCI, pCGI->eCommandGroupId, response.uwSubCommand ) ) ;
                vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
            }
            break ;
        }
        case GIR_SynchronousSubCommandError :
        case GIR_AsynchronousSubCommandError : {
            SubCommandErrorResponse response ;
            if ( bUnpackGroupMessageBitStream( pCI, pSubCommandErrorResponse(), pbsMsg, &response, sizeof response ) ) {
                CS_LPRINTF( "%s: Reader reports Sub-Command %s error.\n", pCGI->sName, 
                    sCommandCode( pCI, pCGI->eCommandGroupId, ( response.uwSubCommand ) >> 8 ) ) ;
            }
            else {
                CS_LPRINTF( "%s: Reader reports unknown Sub-Command error.\n", pCGI->sName ) ; 
            }
            break ;
        }
        case GIR_AsynchronousCommandSequenceError : {
            CommandSequenceErrorResponse response ;
            if ( bUnpackGroupMessageBitStream( pCI, pCommandSequenceErrorResponse(), pbsMsg, &response, sizeof response ) ) {                
                CS_LPRINTF( "%s: Reader reports Command Sequence Number error,  Expected %u, received %u.\n", pCGI->sName,
                    response.ucExpectedCommandSequenceNumber, 
                    response.ucReceivedCommandSequenceNumber ) ;
            }
            break ;
        }
        case GIR_QueuedMsgRateLowSetPointWarning : {
            /*
             * All current versions of the reader do not support queued commands.
             *
             * This event should never occur.
             */
            break ;
        }
        case GIR_QueuedMsgRateHighSetPointWarning : {
            /*
             * All current versions of the reader do not support queued commands.
             *
             * This event should never occur.
             */
            CS_LPRINTF( "%s: Command queue high set point reached.\n", pCGI->sName ) ;
            break ;
        }   
        case GIR_AsynchronousDataAcknowledgeTimeoutError : {
            /*
             * Reader is complaining that it did not receive and ACK in time.
             *
             * Do NOT ACK this message, as no response is expected by the reader.
             */
            uwResponseFlags = 1 ;
            /*
             * On readers that support transaction buffering, the reader may have entered
             * buffered mode.
             */
            vReportBufferedTransactionMode( pCI, 1 ) ;
            break ;
        }
        case GIR_SynchronousControlSoftwareFlowControlOff : {
            vDeclareCommandEvent( pCI, pCGI, CommandEvent_Xoff ) ;
            break ;
        }
        case GIR_SynchronousControlSoftwareFlowControlOn : {
            vDeclareCommandEvent( pCI, pCGI, CommandEvent_Xon ) ;
            break ;
        }
        case GIR_SynchronousSystemCommandError : {
            break ;
        }
        default : {
            CS_LPRINTF( "%s: No handler for response %s.", pCGI->sName,
                sResponseCode( pCI, pCGI->eCommandGroupId, uwResponseCode ) ) ;
            break ;            
        }
    }
    return( uwResponseFlags ) ;
}

void
vHandleCommonUnsolicitedResponses(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    UWORD                   uwResponseCode,
    ByteString              *pbsMsg
) {
    pbsMsg = pbsMsg ;
    switch ( uwResponseCode ) {                
        default : {
            CS_LPRINTF( "%s: No handler for unsolicited response %s.", pCGI->sName,
                sResponseCode( pCI, pCGI->eCommandGroupId, uwResponseCode ) ) ;
            break ;            
        }
    }
}


void
vInitializeCommandRequestQueue(
    CommandInterface        *pCI
) {
    INT16 i ;
    /*
     * Create write queue
     */
    pCI->pBufferPool = pCreateObjectQueue( pCI->pCfg->ucAllocatedIoBuffers ) ; 
    /*
     * Allocate queue entries
     */
    for ( i = 0 ; i < pCI->pCfg->ucAllocatedIoBuffers ; i++ ) {
        CommandQueueEntry *pCQE = pvCsAllocateOrDie( sizeof *pCQE ) ;        
        pCQE->pCommandMessage = pBsCreateByteString( MPI6000_MAX_MSG_SIZE ) ;
        if ( !bEnqueueObject( pCI->pBufferPool, pCQE ) ) {
            CS_LPRINTF( "Unable to initialize command request queue, free queue full.\n" ) ;
            return ;
        }
    }
    /*
     * Current reader firmware does not support asynchronous command execution,
     * provide serialization until it does.
     */
    pCI->pSerializationQueue = pCreateObjectQueue( pCI->pCfg->ucAllocatedIoBuffers ) ;
}


ByteString *
pbsGetActiveIoBuffer(
    CommandGroupInterface   *pCGI
) {
    return( ((CommandQueueEntry*) pvQueueHead( pCGI->pWriteQueue ))->pCommandMessage ) ;
}


CommandGroupInterface *
pFindCommandGroupInterface(
    CommandInterface        *pCI,
    CommandGroupId          eId
) {
    CommandGroupInterface *pCGI ;
    vResetListIterator( pCI->pCommandGroupList ) ;
    while ( bIterateList( pCI->pCommandGroupList, (void**) &pCGI ) ) {
        if ( pCGI->eCommandGroupId == eId ) {
            return( pCGI ) ;
        }
    }
    return( NULL ) ;
}

PRIVATE void
vQueueOutgoingMsg(
    CommandInterface    *pCI,
    CommandGroupId      eCommandGroupId,
    CommandQueueEntry   *pCQE
) {
    CommandGroupInterface *pCGI = pFindCommandGroupInterface( pCI, eCommandGroupId ) ;
    if ( pCGI != NULL ) {        
        if ( !bEnqueueObject( pCGI->pWriteQueue, pCQE ) ) {
            if ( !pCI->pCfg->bSuppressErrorLogging ) {
                CS_LPRINTF( "%s: Unable to queue write request, write queue is full.\n", pCGI->sName ) ;
            }
            vReleaseCommandQueueEntry( pCGI, pCQE ) ;
            return ;
        }
        vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandQueued ) ;
    }
    else {
        CS_LPRINTF( "Unable to queue outgoing message, CommandGroupId is invalid = %u.\n", eCommandGroupId ) ;
    }
}

void
vSetTransmitSequenceNumber(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI
) {
    if ( !bQueueEmpty( pCGI->pWriteQueue ) ) {
        ByteString *pMsg = pbsGetActiveIoBuffer( pCGI ) ;
        vBsSetByteAt( pMsg, 0, pCI->ucOutMsgSeqNum ) ;      /* Set outgoing message sequence number */
        vBsSetByteAt( pMsg, 3, pCGI->ucOutCmdSeqNum ) ;     /* Set Command Sequence Number */
    }        
}

void 
vSetCommandSyncState(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    SyncState               newSyncState
) {
    if ( pCGI->eSyncState != newSyncState ) {
        if ( pCI->bLogSequenceNumberActivity ) {
            CS_LPRINTF( "%s: Command synchronization state changing from %s to %s.\n",
                pCGI->sName, 
                sSyncState( pCI->pMemory, pCGI->eSyncState ),
                sSyncState( pCI->pMemory, newSyncState ) ) ;
        }
        pCGI->eSyncState = newSyncState ;
        if ( newSyncState == InSync ) {
            pCGI->Stats.uwTotalCommandSequenceNumberResyncs ++ ;
        }
    }
}

void
vSetCommandState(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    CommandState            eNewCommandState
) {
    if ( pCGI->eCommandState != eNewCommandState ) {
        if ( pCI->bLogCommandEventActivity ) {
            CS_LPRINTF( "%s: CommandState changing from %s to %s.\n", 
                pCGI->sName,
                sCommandState( pCI->pMemory, pCGI->eCommandState ), 
                sCommandState( pCI->pMemory, eNewCommandState ) ) ;
        }
        pCGI->eCommandState = eNewCommandState ;
    }
}

CommandQueueEntry *
pQueueCommandRequestMsg(
    CommandInterface        *pCI,
    CommandGroupId          eCommandGroupId,
    SystemCommandType       eCommandType,
    UWORD                   uwCommandCode,
    ByteString              *pbsData
) {
    /*
     * Queue Command Request message
     */
    if ( !bQueueEmpty( pCI->pBufferPool ) ) {
        CommandQueueEntry *pCQE ;
        ByteString *pbsMsg ;
        /*
         * allocate a write buffer
         */
        pCQE = (CommandQueueEntry*) pvDequeueObject( pCI->pBufferPool ) ;
        memset( &pCQE->Info, 0, sizeof pCQE->Info ) ;
        
        pbsMsg = pCQE->pCommandMessage ;
        /*
         * format message into write buffer
         */
        vBsClear( pbsMsg ) ;
        vBsSetBigEndian( pbsMsg ) ;
        vBsAppendByte( pbsMsg, 0 ) ;    // Message Sequence number, set later
        vSerialize_CommandWord( pbsMsg, eCommandType, eCommandGroupId ) ;
        vBsAppendByte( pbsMsg, 0 ) ;    // Command Sequence Number, set later
        /*
         * Append Command Code
         *
         * Command Code size varies by command group.
         */
        if ( eCommandGroupId != CGI_RfTransceiver ) {
            vBsAppendInt16( pbsMsg, uwCommandCode ) ;
        }
        else {
            vBsAppendByte( pbsMsg, (UCHAR) uwCommandCode ) ;
        }
        
        if ( pbsData != NULL ) {
            vBsReset( pbsData ) ;
            vSerialize_Data( pbsData, pbsMsg ) ;
        }
        /* 
         * queue message for transmission
         */
        vQueueOutgoingMsg( pCI, eCommandGroupId, pCQE ) ;
        return( pCQE ) ;
    }
    else {
        if ( !pCI->pCfg->bSuppressErrorLogging ) {
            CS_LPRINTF( "Unable to queue write request, buffer pool empty.\n" ) ;
        }
        return( NULL ) ;
    }
}

void
vQueueCommandRequest(
    CommandInterface        *pCI,
    CommandGroupId          eCommandGroupId,
    UWORD                   uwCommandCode,
    ByteString              *pbsData
) {
    CommandGroupInterface *pCGI = pFindCommandGroupInterface( pCI, eCommandGroupId ) ;
    if ( pCGI == NULL ) {
        CS_LPRINTF( "Invalid eCommandGroupId in vQueueCommandRequestMsg.\n" ) ;
        return ;
    }
    pQueueCommandRequestMsg( pCI, eCommandGroupId, SCT_CommandRequest, uwCommandCode, pbsData ) ;
}

BOOLEAN
bUnpackGroupMessageBitStream(
    CommandInterface        *pCI,
    BS_BITSTREAM_INFO       *pBitStreamInfo,
    ByteString              *pbsBitStreamData,
    void                    *pvStruct,
    size_t                  stStructSize
) {
    INT16 iResult ;
    ULONGWORD ulStartingIndex = ulBsIndex( pbsBitStreamData ) ;
    if ( pCI->bLogMPI6000MessageActivity ) {
        CHAR* sName = pBitStreamInfo[0].sName;
        if ( strncmp( sName, "bitstream", 9 ) == 0 ) {
            sName += 9;
        }
        CS_LPRINTF( "Unpacking %s.\n", sName ) ;
    }
    iResult = iUnpackBitStream( pBitStreamInfo, pbsBitStreamData, pvStruct, stStructSize ) ;
    if ( iResult == BITSTREAM_NO_ERROR ) {
        if ( pCI->bLogMPI6000MessageDetail ) {
            CS_LPRINTF( "  Received reader message detail:\n" ) ;
            vDisplayStructure( pBitStreamInfo, pvStruct ) ;
        }
    }
    else {
        CS_LPRINTF( "  BitStream display of %s follows for debugging:\n", pBitStreamInfo->sName ) ;
        vBsSetIndex( pbsBitStreamData, ulStartingIndex ) ;
        vDisplayBitStream( pBitStreamInfo, pbsBitStreamData ) ;
        return( FALSE ) ;
    }
    return( TRUE ) ;
}


void
vPackAndSendCommand(
    CommandInterface    *pCI,
    CommandGroupId      eGroupId,
    UWORD               uwCommandCode,
    void                *pvStruct,
    BS_BITSTREAM_INFO   *pBitStreamDefinition
) {
    if ( pCI->bLogMPI6000MessageActivity ) {
        CS_LPRINTF( "Queueing %s command.\n", sCommandCode( pCI, eGroupId, uwCommandCode ) ) ;
    }
    vBsClear( pCI->pbsCommandBuilder ) ;
    if ( pBitStreamDefinition != NULL ) {
        vPackBitStream( pBitStreamDefinition, pCI->pbsCommandBuilder, pvStruct ) ;
        if ( pCI->bLogMPI6000MessageDetail ) {
            CS_LPRINTF( "  Queued reader message detail:\n" ) ;
            vDisplayStructure( pBitStreamDefinition, pvStruct ) ;
        }
    }
    vQueueCommandRequest( pCI, eGroupId, uwCommandCode, pCI->pbsCommandBuilder ) ;
}

void
vReleaseCommandQueueEntry(
    CommandGroupInterface   *pCGI,
    CommandQueueEntry       *pCQE
) {
    CommandInterface *pCI = pCGI->pvCommandInterface ;
    if ( !bEnqueueObject( pCI->pBufferPool, pCQE ) ) {
        CS_LPRINTF( "%s: Unable to return write buffer to the free list.\n", pCGI->sName ) ;
    }
}

void
vReleaseIoBuffers(
    CommandGroupInterface *pCGI
) {
    CommandInterface *pCI = pCGI->pvCommandInterface ;
    /*
     * Release all write buffers currently in the write queue for this group.
     */
    bEnqueueQueue( pCI->pBufferPool, pCGI->pWriteQueue ) ;
}

void
vResetCommandGroupStatistics(
    CommandGroupInterface   *pCGI
) {
    pCGI->ucAckTimeouts = 0 ;

    pCGI->Stats.ulTotalReceivedMessages = 0 ;
    pCGI->Stats.ulTotalTransmittedMessages = 0 ;

    pCGI->Stats.ulTotalExecutedCommands = 0 ;
    pCGI->Stats.ulTotalUnsolicitedResponses = 0 ;
    
    pCGI->Stats.uwTotalAckTimeouts = 0 ;
    pCGI->Stats.uwTotalCommandTimeouts = 0 ;
    pCGI->Stats.uwTotalCommandFailures = 0 ;
    pCGI->Stats.uwTotalCommandSequenceNumberResyncs = 0 ;
    pCGI->Stats.uwTotalRetransmits = 0 ;
}


void
vUnexpectedCommandEvent(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    CommandEvent            eCommandEvent
) {
    if ( ( pCI->bLogActivity ) || ( pCI->bLogCommandEventActivity ) ) {
        CS_LPRINTF( "%s: Unexpected %s CommandEvent while in %s state.\n", 
            pCGI->sName, sCommandEvent( pCI->pMemory, eCommandEvent ), 
            sCommandState( pCI->pMemory, pCGI->eCommandState ) ) ;
    }
}

void
vDequeueMessage(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI
) {
    /*
     * Dequeue completed message.
     */                
    if ( !bQueueEmpty( pCGI->pWriteQueue ) ) {
        /*
         * Remove the request from the appropriate write queue
         */
        if ( ! bEnqueueObject( pCI->pBufferPool, pvDequeueObject( pCGI->pWriteQueue ) ) ) {
            CS_LPRINTF( "%s: Unable to return write buffer to free pool.\n", pCGI->sName ) ;
        }
        if ( pCI->bLogCommandEventActivity ) {
            CS_LPRINTF( "%s: Message dequeued, queue size = %u, free pool size = %u.\n",
                pCGI->sName, ucObjectQueueCount( pCGI->pWriteQueue ), 
                ucObjectQueueCount( pCI->pBufferPool ) ) ;
        }    
    }
    else {
        CS_LPRINTF( "%s: Unexpected empty write queue during dequeue event.\n",
            pCGI->sName ) ;
    }
}

void
vDeclareCommandEvent(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    CommandEvent            eCommandEvent
) {
    if ( pCI->bLogCommandEventActivity ) {
        CS_LPRINTF( "%s: %s Command Event.\n", pCGI->sName, sCommandEvent( pCI->pMemory, eCommandEvent ) ) ;
    }
    switch( eCommandEvent ) {
        case CommandEvent_Idle : {
            vSetCommandState( pCI, pCGI, CommandState_Idle ) ;
            
            if ( ucObjectQueueCount( pCI->pSerializationQueue ) > 0 ) {
                pCGI = (CommandGroupInterface*) pvQueueHead( pCI->pSerializationQueue ) ;
                if ( !bQueueEmpty( pCGI->pWriteQueue ) ) {
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_ReadyToStartCommand ) ;
                }
            }            
            break ;
        }
        case CommandEvent_CommandQueued : {
            if ( pCI->bLogCommandEventActivity ) {
                CS_LPRINTF( "%s: Message queued, queue size = %u, free pool size = %u.\n",
                    pCGI->sName, ucObjectQueueCount( pCGI->pWriteQueue ), 
                    ucObjectQueueCount( pCI->pBufferPool ) ) ;
            }
            vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandReadyToSend ) ;
            break ;
        }
        case CommandEvent_CommandReadyToSend : {
            
            if ( pCGI->eCommandState == CommandState_Idle ) {
                if ( ( !pCGI->bFlowControlEnabled ) && ( !pCGI->bCommandPauseInProgress ) ) {                    
                    
                    if ( bEnqueueObject( pCI->pSerializationQueue, pCGI ) ) {
                        vSetCommandState( pCI, pCGI, CommandState_WaitingForTransmit ) ;
                        
                        if ( ucObjectQueueCount( pCI->pSerializationQueue ) == 1 ) {
                            vDeclareCommandEvent( pCI, pCGI, CommandEvent_ReadyToStartCommand ) ;
                        }
                        else {
                            if ( pCI->bLogCommandEventActivity ) {
                                CS_LPRINTF( "%s: Message transmit deferred due to busy state.\n", pCGI->sName ) ;
                            }
                        }
                    }
                    else {
                        CS_LPRINTF( "%s: Unable to enqueue object to serialization queue.\n", pCGI->sName ) ;
                    }
                }
                else {
                    if ( pCGI->bFlowControlEnabled ) {
                        if ( pCI->bLogCommandEventActivity ) {
                            CS_LPRINTF( "%s: Command Start deferred due to XOFF.\n", pCGI->sName ) ;
                        }
                    }
                    else {
                        if ( pCI->bLogCommandEventActivity ) {
                            CS_LPRINTF( "%s: Command Start deferred due to command pause.\n", pCGI->sName ) ;
                        }
                    }
                }
            }
            break ;
        }
        case CommandEvent_ReadyToStartCommand : {
            pCGI->ucAckTimeouts = 0 ;
            pCGI->ucCommandTimeouts = 0 ;
            vSetTransmitSequenceNumber( pCI, pCGI ) ;
            vDeclareCommandEvent( pCI, pCGI, CommandEvent_ReadyToSendCommand ) ;
            break ;
        }
        case CommandEvent_ReadyToRestartCommand : {
            pCGI->ucAckTimeouts = 0 ;
            vIncrementOutgoingMessageSequenceNumber( pCI ) ;
            vSetTransmitSequenceNumber( pCI, pCGI ) ;
            vDeclareCommandEvent( pCI, pCGI, CommandEvent_ReadyToSendCommand ) ;
            break ;
        }
        case CommandEvent_ReadyToSendCommand : {
            vSendNextQueuedMessage( pCI, pCGI ) ;
            if ( pCI->eOpState != OpState_Purging ) {
                /*
                 * The value of the ACK timeout is subject to change so load
                 * the current value each time.
                 */
                vAdjustTimer( pCGI->pAckTimer, pCI->pCfg->uwAckTimeout ) ;
                vStartTimer( pCGI->pAckTimer ) ;
                vSetCommandState( pCI, pCGI, CommandState_WaitingForAck ) ;
            }
            break ;
        }
        case CommandEvent_AckReceived : {
            if ( pCGI->eCommandState == CommandState_WaitingForAck ) {
                /*
                 * Cancel ACK timeout
                 */
                vCancelTimer( pCGI->pAckTimer ) ;
                pCGI->ucAckTimeouts = 0 ;
                /*
                 * Reader is responding to commands, clear any communications faults
                 */
                if ( !bGetFaultState( pCI->pDeviceCommunications ) ) {
                    /*
                     * Communications was faulted, and is now on the mend.
                     */
                    vClearFault( pCI->pDeviceCommunications ) ;
                }
            
                if ( pvQueueHead( pCI->pSerializationQueue ) != pCGI ) {
                    /*
                     * Ack received is not for the group whose message we are waiting for an ACK for
                     */
                    CS_LPRINTF( "Out of order ACK" ) ;
                    break ;
                }
                /*
                 * Start Command Completion timeout
                 */
                vStartTimer( pCGI->pCommandCompletionTimer ) ;
                vSetCommandState( pCI, pCGI, CommandState_WaitingForCompletion ) ;
                
                /*
                 * Auto-complete this command if we should not wait for completion.
                 */
                {
                    CommandQueueEntry *pCQE = (CommandQueueEntry*) pvQueueHead( pCGI->pWriteQueue ) ;
                    if ( pCQE->Info.bDoNotWaitForCompletion ) {
                        vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    }
                }

            }
            else {
                vUnexpectedCommandEvent( pCI, pCGI, eCommandEvent ) ;
            }
            break ;
        }
        case CommandEvent_CommandCompleted : {
            if ( pCGI->eCommandState == CommandState_WaitingForCompletion ) {
                vCancelTimer( pCGI->pCommandCompletionTimer ) ;
                
                pCGI->Stats.ulTotalExecutedCommands ++ ;

                vDeclareCommandEvent( pCI, pCGI, CommandEvent_ReadyToDequeueCommand ) ;
            }
            else {
                vUnexpectedCommandEvent( pCI, pCGI, eCommandEvent ) ;
            }
            break ;
        }
        case CommandEvent_AckTimeout : {
            if ( pCGI->eCommandState == CommandState_WaitingForAck ) {
                
                pCGI->Stats.uwTotalAckTimeouts ++ ;
                pCGI->ucAckTimeouts = (UCHAR) ( pCGI->ucAckTimeouts + 1 ) ;
                
                if ( pCGI->ucAckTimeouts <= pCI->pCfg->ucMaxAckTimeouts ) {
                    if ( pCI->bLogActivity ) {
                        CS_LPRINTF( "%s: Message ACK timeout (%u/%u).\n", 
                            pCGI->sName, pCGI->ucAckTimeouts, pCI->pCfg->ucMaxAckTimeouts ) ;
                    }
                }

                /*
                 * There is no limit to the number of message retransmits during firmware download.
                 */
                if ( pCI->bFirmwareDownloadInProgress ) {
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_ReadyToSendCommand ) ;
                    break ;
                }

                /*
                 * Issue the configurable reader diagnostic command in the hope
                 * that it will explain why this timeout occurred.
                 */
                vSendReaderDiagnosticRequest( pCI ) ;   // TODO: Make this configurable

                /*
                 * Retransmit the command if the timeout limit has not been reached.
                 */
                if ( pCGI->ucAckTimeouts < pCI->pCfg->ucMaxAckTimeouts ) {
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_ReadyToSendCommand ) ;
                }
                             
                if ( pCGI->ucAckTimeouts == pCI->pCfg->ucMaxAckTimeouts ) {
                    vIncrementOutgoingMessageSequenceNumber( pCI ) ;
                    if ( bGetFaultState( pCI->pDeviceCommunications ) ) {
                        vDeclareOperationalEvent( pCI, OpEvent_CommunicationFailure ) ;
                    }
                }
                
            }
            else {
                vUnexpectedCommandEvent( pCI, pCGI, eCommandEvent ) ;
            }
            break ;
        }
        case CommandEvent_CommandTimeout : {
            if ( pCGI->eCommandState == CommandState_WaitingForCompletion ) {

                pCGI->ucCommandTimeouts = (UCHAR) ( pCGI->ucCommandTimeouts + 1 ) ;
                pCGI->Stats.uwTotalCommandTimeouts ++ ;
                
                CS_LPRINTF( "%s: Command Completion timeout (%u/%u).\n", 
                    pCGI->sName, pCGI->ucCommandTimeouts, pCI->pCfg->ucMaxCommandTimeouts ) ;
                
                /*
                 * Issue the configurable reader diagnostic command in the hope
                 * that it will explain why this timeout occurred.
                 */
                vSendReaderDiagnosticRequest( pCI ) ;
                
                /*
                 * If the retry limit has not been reached, retry
                 */
                if ( pCGI->ucCommandTimeouts < pCI->pCfg->ucMaxCommandTimeouts ) {
                    /*
                    * Resend the same message with an incremented command sequence number.
                    */
                    vIncrementOutgoingCommandSequenceNumber( pCI, pCGI ) ;
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_ReadyToRestartCommand ) ;
                }
                else {
                    CS_LPRINTF( "Command Failed after retries.\n" ) ;
                    pCGI->Stats.uwTotalCommandFailures ++ ;

                    /*
                     * Skip this command
                     */
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_ReadyToDequeueCommand ) ;
                }
            }
            else {
                vUnexpectedCommandEvent( pCI, pCGI, eCommandEvent ) ;
            }
            break ;
        }
        case CommandEvent_ReadyToDequeueCommand : {
            vDequeueMessage( pCI, pCGI ) ;
            pvDequeueObject( pCI->pSerializationQueue ) ;

            if ( pCI->pCfg->uwCommandPauseInterval > 0 ) {
                pCGI->bCommandPauseInProgress = TRUE ;
                if ( pCI->bLogCommandEventActivity ) {
                    CS_LPRINTF( "%s: Starting command pause timer.\n", pCGI->sName ) ;
                }
                vStartTimer( pCGI->pCommandPauseTimer ) ;
            }
            /*
             * The current response has been processed, increment command sequence number
             */
            /*
             * Next message will have a different message sequence number
             */
            vIncrementOutgoingMessageSequenceNumber( pCI ) ;
            vIncrementOutgoingCommandSequenceNumber( pCI, pCGI ) ;
            pCGI->Stats.ulTotalTransmittedMessages ++ ;
            /*
             * Go see an any other message (from other groups) are waiting to be
             * transmitted.
             */
            vDeclareCommandEvent( pCI, pCGI, CommandEvent_Idle ) ;
            /*
             * By declaring the IDLE event before checking the current virtual
             * circuit for an eligible outgoing message, the serialization queue
             * essentially implements a round-robin algorith for selecting which
             * group gets to transmit next.
             */
            if ( !bQueueEmpty( pCGI->pWriteQueue ) ) {                    
                vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandReadyToSend ) ;
            }            
            break ;
        }
        case CommandEvent_Xon : {
            pCGI->bFlowControlEnabled = FALSE ;
            if ( !bQueueEmpty( pCGI->pWriteQueue ) ) {                    
                vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandReadyToSend ) ;
            }
            break ;
        }
        case CommandEvent_Xoff : {
            pCGI->bFlowControlEnabled = TRUE ;
            break ;
        }
        case CommandEvent_PauseCompleted : {
            if ( pCI->bLogCommandEventActivity ) {
                CS_LPRINTF( "%s: Command pause timer expired.\n", pCGI->sName ) ;
            }
            pCGI->bCommandPauseInProgress = FALSE ;
            if ( !bQueueEmpty( pCGI->pWriteQueue ) ) {                    
                vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandReadyToSend ) ;
            }
            break ;            
        }
        default : {
            vUnexpectedCommandEvent( pCI, pCGI, eCommandEvent ) ;
            break ;
        }
    }
}

void
vCommandCompletionTimeoutHandler(
    void        *pvCGI,
    UWORD       uwTimerId 
) {
    CommandGroupInterface *pCGI = pvCGI ;
    CommandInterface *pCI = pCGI->pvCommandInterface ;
    uwTimerId = uwTimerId ;
    
    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandTimeout ) ;    
}

void
vMessageAckTimeoutHandler(
    void        *pvCGI,
    UWORD       uwTimerId 
) {
    CommandGroupInterface *pCGI = pvCGI ;
    CommandInterface *pCI = pCGI->pvCommandInterface ;
    uwTimerId = uwTimerId ;
    
    vDeclareCommandEvent( pCI, pCGI, CommandEvent_AckTimeout ) ;    
}

void
vCommandPauseTimeoutHandler(
    void        *pvCGI,
    UWORD       uwTimerId 
) {
    CommandGroupInterface *pCGI = pvCGI ;
    CommandInterface *pCI = pCGI->pvCommandInterface ;
    uwTimerId = uwTimerId ;
    
    vDeclareCommandEvent( pCI, pCGI, CommandEvent_PauseCompleted ) ;    
}

void
vResetCommandGroupInterface(
    CommandGroupInterface   *pCGI
) {
    CommandInterface        *pCI = (CommandInterface*) pCGI->pvCommandInterface ;
    /* 
     * Cancel any outstanding ACK timeouts
     */
    vCancelTimer( pCGI->pAckTimer ) ;
    vCancelTimer( pCGI->pCommandCompletionTimer ) ;
    
    vReleaseIoBuffers( pCGI ) ;
    
    vSetIncomingCommandSequenceNumber( pCI, pCGI, 0 ) ;
    vSetOutgoingCommandSequenceNumber( pCI, pCGI, 0 ) ;
    vSetCommandSyncState( pCI, pCGI, InSync ) ;

    vSetCommandState( pCI, pCGI, CommandState_Idle ) ;
}


CommandGroupInterface *
pCreateCommandGroupInterface(
    CommandInterface        *pCI,
    CHAR                    *sName,
    CommandGroupId          eId,
    CommandGroupInitializer puwfInitializer 
) {
    CommandGroupInterface   *pCGI = pvCsAllocateOrDie( sizeof *pCGI ) ;
    /*
     * Save identifying information
     */
    pCGI->pvCommandInterface = pCI ;
    pCGI->sName = sName ;
    pCGI->eCommandGroupId = eId ;
    /*
     * Create Write Queue such that no group can use all of the available buffers.
     */
    pCGI->pWriteQueue = pCreateObjectQueue( (UCHAR) ( pCI->pCfg->ucAllocatedIoBuffers - 5 ) ) ;
    pCGI->bFlowControlEnabled = FALSE ;
    pCGI->bCommandPauseInProgress = FALSE ;
    /*
     * ACK timeout timer
     */
    pCGI->pAckTimer = pAllocateTimer( pCI->pMultiTimer, 0, pCI->pCfg->uwAckTimeout, vMessageAckTimeoutHandler, pCGI ) ;
    pCGI->pCommandCompletionTimer = pAllocateTimer( pCI->pMultiTimer, 0, pCI->pCfg->uwCommandTimeout, vCommandCompletionTimeoutHandler, pCGI ) ;
    pCGI->pCommandPauseTimer = pAllocateTimer( pCI->pMultiTimer, 0, pCI->pCfg->uwCommandPauseInterval, vCommandPauseTimeoutHandler, pCGI ) ;    
    puwfInitializer( pCGI ) ;

    pCGI->bLogSequenceNumberActivity = TRUE ;   /* COMMAND sequence numbers here rather than message sequence numbers */
    vResetCommandGroupInterface( pCGI ) ;
    vResetCommandGroupStatistics( pCGI ) ;
    return( pCGI ) ;
}
