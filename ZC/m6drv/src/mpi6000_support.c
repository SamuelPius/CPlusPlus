#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_Support.c - MPI6000 support functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains auxiliary function shared by many modules.
*
*+  Revision History:
*       12-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_groupinterface.h"


CHAR *
sFormatConstant(
    TemporaryMemory     *pMemory,
    CS_VALUE_MAP        *pMapTable,
    ULONGWORD           ulValue
) {
    // Display  "<name> (0x0000)" or "0x0000"
    CHAR *sMappedName = sMapValueToString( pMapTable, ulValue ) ;
    CHAR *sDisplay = pcAllocateTemporaryMemory( pMemory, 64 ) ;
    if ( sMappedName != NULL ) {
        sprintf( sDisplay, "%s (0x%04lx)", sMappedName, ulValue ) ;
    }
    else {
        sprintf( sDisplay, "0x%04lx", ulValue ) ;
    }
    return( sDisplay ) ;
}


CHAR *
sFormatResponseCode(
    TemporaryMemory     *pMemory,
    CS_VALUE_MAP        *pMapTable,
    ULONGWORD           ulValue
) {
    CHAR *sDisplay = pcAllocateTemporaryMemory( pMemory, 64 ) ;
    CHAR *sMappedName = sMapValueToString( pMapTable, ulValue ) ;
    if ( sMappedName == NULL ) {
        sMappedName = sGenericResponse( (GenericInterfaceResponse) ulValue ) ;
    }
    if ( sMappedName != NULL ) {
        sprintf( sDisplay, "%s (0x%04lx)", sMappedName, ulValue ) ;
    }
    else {
        sprintf( sDisplay, "0x%04lx", ulValue ) ;    
    }
    return( sDisplay ) ;
}

void
vLogMessage(
    CommandInterface    *pCI,
    ByteString          *pbsMsg,
    BOOLEAN             bOutgoing
) {
    SystemCommandType eCommandType ;
    CommandGroupId eCommandGroupId ;
    UCHAR ucMsgSeqNum ;
    UCHAR ucCmdSeqNum ;
    UWORD uwResponseCode = 0 ;
    UWORD uwCommandCode = 0 ;
    BOOLEAN bHasCommandCode ;
    BOOLEAN bHasResponseCode ;

    BOOLEAN             bCommandAck ;

    vBsReset( pbsMsg ) ;
    vBsSetBigEndian( pbsMsg ) ;
    ucMsgSeqNum = ucBsGetNextByte( pbsMsg ) ;
    vDeserialize_CommandWord( pbsMsg, &eCommandType, &eCommandGroupId ) ;
    
    if ( bOutgoing ) {
        bHasCommandCode = (BOOLEAN) ( eCommandType == 0 ) ;
        bHasResponseCode = (BOOLEAN) ( ( eCommandType & SCT_DataAcknowledge ) != 0 ) ;
    }
    else {
        bHasCommandCode = FALSE ;
        bHasResponseCode = TRUE ;
    }
        
    ucCmdSeqNum = ucBsGetNextByte( pbsMsg ) ;
    if ( bHasCommandCode ) {
        if ( eCommandGroupId != CGI_RfTransceiver ) {
            uwCommandCode = uwBsGetNextInt16( pbsMsg ) ;
        }
        else {
            uwCommandCode = ucBsGetNextByte( pbsMsg ) ; 
        }
    }
    if ( bHasResponseCode ) {
        uwResponseCode = uwBsGetNextInt16( pbsMsg ) ;
    }
    /*
     * "Responses" from the M6 with ACK attributes are labeled as command ACKs
     */
    if ( !bOutgoing ) {
        bCommandAck = (BOOLEAN) ( ( eCommandType & SCT_DataAcknowledge ) != 0 ) ;
    }
    else {
        bCommandAck = (BOOLEAN) ( ( eCommandType & SCT_DataAcknowledge ) == 0 ) ;
    }
    
    vDeserialize_Data( pbsMsg, pCI->pbsLogTemp ) ;  

    CS_LPRINTF( "    Message Sequence : %u\n", ucMsgSeqNum ) ;
    CS_LPRINTF( "    Message Type     : %s\n", sSystemCommandType( pCI->pMemory, eCommandType, bCommandAck ) ) ;
    CS_LPRINTF( "    Command Group    : %s\n", sCommandGroupId( pCI->pMemory, eCommandGroupId ) ) ;
    CS_LPRINTF( "    Command Sequence : %u\n", ucCmdSeqNum ) ;
    if ( bHasCommandCode ) {
        CS_LPRINTF( "    Command Code     : %s\n", sCommandCode( pCI, eCommandGroupId, uwCommandCode ) ) ;
    }
    if ( bHasResponseCode ) {
        CS_LPRINTF( "    Response Code    : %s\n", sResponseCode( pCI, eCommandGroupId, uwResponseCode ) ) ;    
    }
    if ( ulBsLength( pCI->pbsLogTemp ) > 0 ) {
        CS_LPRINTF( "    Payload Data:\n" ) ; 
        vBsAnnotate( pCI->pbsLogTemp ) ;
    }
    else {
        CS_LPRINTF( "    No payload.\n" ) ; 
    }
}


void
vLogMessageType(
    CommandInterface    *pCI,
    ByteString          *pbsMsg,
    BOOLEAN             bOutgoing
) {
    SystemCommandType eCommandType ;
    CommandGroupId eCommandGroupId ;
    UWORD uwResponseCode = 0 ;
    UWORD uwCommandCode = 0 ;
    BOOLEAN bHasCommandCode ;
    BOOLEAN bHasResponseCode ;

    vBsReset( pbsMsg ) ;
    ucBsGetNextByte( pbsMsg ) ;
    vDeserialize_CommandWord( pbsMsg, &eCommandType, &eCommandGroupId ) ;
    
    if ( eCommandType & SCT_DataAcknowledge ) {
        /*
         * Do not log ACKs in abbreviated mode.
         */
        return ;
    }
    
    if ( bOutgoing ) {
        bHasCommandCode = (BOOLEAN) ( eCommandType == 0 ) ;
        bHasResponseCode = (BOOLEAN) ( ( eCommandType & SCT_DataAcknowledge ) != 0 ) ;
    }
    else {
        bHasCommandCode = FALSE ;
        bHasResponseCode = TRUE ;
    }
        
    ucBsGetNextByte( pbsMsg ) ;
    if ( bHasCommandCode ) {
        if ( eCommandGroupId != CGI_RfTransceiver ) {
            uwCommandCode = uwBsGetNextInt16( pbsMsg ) ;
        }
        else {
            uwCommandCode = ucBsGetNextByte( pbsMsg ) ; 
        }
    }
    if ( bHasResponseCode ) {
        uwResponseCode = uwBsGetNextInt16( pbsMsg ) ;
        if ( ( uwResponseCode == GIR_AsynchronousCommandComplete ) ||
            ( uwResponseCode == GIR_AsynchronousCommandInProgress ) ) {
            bHasCommandCode = TRUE ;
            if ( eCommandGroupId != CGI_RfTransceiver ) {
                uwCommandCode = uwBsGetNextInt16( pbsMsg ) ;
            }
            else {
                uwCommandCode = ucBsGetNextByte( pbsMsg ) ; 
            }
        }
    }
    
    if ( bOutgoing ) {
        CS_LPRINTF( "Sending %s command.\n", sCommandCode( pCI, eCommandGroupId, uwCommandCode ) ) ;
    }
    else {
        if ( bHasCommandCode ) {
            CS_LPRINTF( "Received %s response for %s command.\n", 
                sResponseCode( pCI, eCommandGroupId, uwResponseCode ), 
                sCommandCode( pCI, eCommandGroupId, uwCommandCode ) ) ;
        }
        else {
            CS_LPRINTF( "Received %s response.\n", 
                sResponseCode( pCI, eCommandGroupId, uwResponseCode ) ) ;
        }
    }
    vBsReset( pbsMsg ) ;
}

 
CHAR *
sCommandState(
    TemporaryMemory     *pMemory,
    CommandState        eCommandState
) {
    CS_VALUE_MAP_BEGIN( mapCommandState )
        CS_VALUE_MAP( "Idle",                           CommandState_Idle ),
        CS_VALUE_MAP( "WaitingForTransmit",             CommandState_WaitingForTransmit ),
        CS_VALUE_MAP( "WaitingForAck",                  CommandState_WaitingForAck ),
        CS_VALUE_MAP( "WaitingForCompletion",           CommandState_WaitingForCompletion ),
        CS_VALUE_MAP( "Completed",                      CommandState_Completed ),
        CS_VALUE_MAP( "Timeout",                        CommandState_Timeout ),
    CS_VALUE_MAP_END

    return( sFormatMappedValue( mapCommandState, (ULONGWORD) eCommandState, pMemory ) ) ;
}

CHAR *
sCommandEvent(
    TemporaryMemory     *pMemory,
    CommandEvent        eCommandEvent
) {
    CS_VALUE_MAP_BEGIN( mapCommandEvent )
        CS_VALUE_MAP( "Idle",                           CommandEvent_Idle ),
        CS_VALUE_MAP( "CommandQueued",                  CommandEvent_CommandQueued ),
        CS_VALUE_MAP( "CommandReadyToSend",             CommandEvent_CommandReadyToSend ),
        CS_VALUE_MAP( "ReadyToStartCommand",            CommandEvent_ReadyToStartCommand ),
        CS_VALUE_MAP( "ReadyToRestartCommand",          CommandEvent_ReadyToRestartCommand ),
        CS_VALUE_MAP( "ReadyToSendCommand",             CommandEvent_ReadyToSendCommand ),
        CS_VALUE_MAP( "AckReceived",                    CommandEvent_AckReceived ),
        CS_VALUE_MAP( "CommandCompleted",               CommandEvent_CommandCompleted ),
        CS_VALUE_MAP( "CommandAborted",                 CommandEvent_CommandAborted ),
        CS_VALUE_MAP( "CommandError",                   CommandEvent_CommandError ),
        CS_VALUE_MAP( "ReadyToDequeueCommand",          CommandEvent_ReadyToDequeueCommand ),
        CS_VALUE_MAP( "AckTimeout",                     CommandEvent_AckTimeout ),
        CS_VALUE_MAP( "CommandTimeout",                 CommandEvent_CommandTimeout ),
        CS_VALUE_MAP( "XOFF",                           CommandEvent_Xoff ),
        CS_VALUE_MAP( "XON",                            CommandEvent_Xon ),
        CS_VALUE_MAP( "PauseCompleted",                 CommandEvent_PauseCompleted ),
    CS_VALUE_MAP_END

    return( sFormatMappedValue( mapCommandEvent, (ULONGWORD) eCommandEvent, pMemory ) ) ;
}


CHAR *
sSyncState(
    TemporaryMemory     *pMemory,
    SyncState           eSyncState
) {
    CS_VALUE_MAP_BEGIN( mapSyncState )
        CS_VALUE_MAP( "SyncOff",                        SyncOff ),
        CS_VALUE_MAP( "OutOfSync",                      OutOfSync ),
        CS_VALUE_MAP( "ResyncRequested",                ResyncRequested ),
        CS_VALUE_MAP( "InSync",                         InSync ),
    CS_VALUE_MAP_END

    return( sFormatMappedValue( mapSyncState, (ULONGWORD) eSyncState, pMemory ) ) ;
}

void 
vSetSyncState(
    CommandInterface    *pCI,
    SyncState           newSyncState
) {
    if ( pCI->eSyncState != newSyncState ) {
        if ( pCI->bLogSequenceNumberActivity ) {
            CS_LPRINTF( "Message synchronization state changing from %s to %s.\n",
                sSyncState( pCI->pMemory, pCI->eSyncState ),
                sSyncState( pCI->pMemory, newSyncState ) ) ;
        }
        pCI->eSyncState = newSyncState ;
        if ( newSyncState == InSync ) {
            pCI->uwTotalMsgSeqNumberResyncs ++ ;
        }
    }
}

void
vSetIncomingMessageSequenceNumber(
    CommandInterface    *pCI,
    UCHAR               ucNewSequenceNumber
) {
    UCHAR oldValue = pCI->ucInMsgSeqNum ;
    pCI->ucInMsgSeqNum = ucNewSequenceNumber ;
    if ( pCI->bLogSequenceNumberActivity ) {
        CS_LPRINTF( "Changing incoming message sequence number from %u to %u.\n", oldValue, pCI->ucInMsgSeqNum ) ;
    }
}

void
vIncrementIncomingMessageSequenceNumber(
    CommandInterface    *pCI
) {
    UCHAR oldValue = pCI->ucInMsgSeqNum ;
    pCI->ucInMsgSeqNum ++ ;
    if ( pCI->bLogSequenceNumberActivity ) {
        CS_LPRINTF( "Incrementing incoming message sequence number from %u to %u.\n", oldValue, pCI->ucInMsgSeqNum ) ;
    }
}

void
vSetOutgoingMessageSequenceNumber(
    CommandInterface    *pCI,
    UCHAR               ucNewSequenceNumber
) {
    UCHAR oldValue = pCI->ucOutMsgSeqNum ;
    pCI->ucOutMsgSeqNum = ucNewSequenceNumber ;
    if ( pCI->bLogSequenceNumberActivity ) {
        CS_LPRINTF( "Changing outgoing message sequence number from %u to %u.\n", oldValue, pCI->ucOutMsgSeqNum ) ;
    }
}

void
vIncrementOutgoingMessageSequenceNumber(
    CommandInterface    *pCI
) {
    UCHAR oldValue = pCI->ucOutMsgSeqNum ;
    pCI->ucOutMsgSeqNum ++ ;
    if ( pCI->bLogSequenceNumberActivity ) {
        CS_LPRINTF( "Incrementing outgoing message sequence number from %u to %u.\n", oldValue, pCI->ucOutMsgSeqNum ) ;
    }
}


void
vSetIncomingCommandSequenceNumber(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    UCHAR                   ucNewSequenceNumber
) {
    UCHAR oldValue = pCGI->ucInCmdSeqNum ;
    pCGI->ucInCmdSeqNum = ucNewSequenceNumber ;
    if ( pCI->bLogSequenceNumberActivity ) {
        CS_LPRINTF( "%s: Changing incoming command sequence number from %u to %u.\n", 
            pCGI->sName, oldValue, pCGI->ucInCmdSeqNum ) ;
    }
}

void
vIncrementIncomingCommandSequenceNumber(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI
) {
    UCHAR oldValue = pCGI->ucInCmdSeqNum ;
    pCGI->ucInCmdSeqNum ++ ;
    if ( pCI->bLogSequenceNumberActivity ) {
        CS_LPRINTF( "%s: Incrementing incoming command sequence number from %u to %u.\n", 
            pCGI->sName, oldValue, pCGI->ucInCmdSeqNum ) ;
    }
}

void
vSetOutgoingCommandSequenceNumber(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    UCHAR                   ucNewSequenceNumber
) {
    UCHAR oldValue = pCGI->ucOutCmdSeqNum ;
    pCGI->ucOutCmdSeqNum = ucNewSequenceNumber ;
    if ( pCI->bLogSequenceNumberActivity ) {
        CS_LPRINTF( "%s: Changing outgoing command sequence number from %u to %u.\n", 
            pCGI->sName, oldValue, pCGI->ucOutCmdSeqNum ) ;
    }
}

void
vIncrementOutgoingCommandSequenceNumber(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI
) {
    UCHAR oldValue = pCGI->ucOutCmdSeqNum ;
    pCGI->ucOutCmdSeqNum ++ ;
    if ( pCI->bLogSequenceNumberActivity ) {
        CS_LPRINTF( "%s: Incrementing outgoing command sequence number from %u to %u.\n", 
            pCGI->sName, oldValue, pCGI->ucOutCmdSeqNum ) ;
    }
}

