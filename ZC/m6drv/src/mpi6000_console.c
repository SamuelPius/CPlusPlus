#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_console.c - MPI6000 driver console functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*   This file contain functions which implement a messaging interface to
*   an external user interface application.
*
*+  Revision History:
*       16-Mar-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"
#include "mpi6000_bytestrings.h"
#include "mpi6000_lists.h"

#include "mpi6000_host.h"
#include "mpi6000_interface.h"
#include "mpi6000_groupinterface.h"
#include "mpi6000_systeminterface.h"
#include "mpi6000_modecommand.h"
#include "mpi6000_rftransceiver.h"
#include "mpi6000_tagconfiguration.h"
#include "mpi6000_diagnosticinterface.h"

#include "mpi6000_console.h"
#include "mpi6000_client.h"

PRIVATE CHAR *
sConsoleCommand(
    TemporaryMemory *pMemory,
    UWORD uwCommand
) {
    CS_VALUE_MAP_BEGIN( mapConsoleCommands )
        CS_VALUE_MAP( "SystemIdentify",                             M6Console_SI_SystemIdentify ),
        CS_VALUE_MAP( "SetTimeAndDate",                             M6Console_SI_SetTimeAndDate ),
        CS_VALUE_MAP( "GetTimeAndDate",                             M6Console_SI_GetTimeAndDate ),
        CS_VALUE_MAP( "ResetReader",                                M6Console_SI_ResetReader ),
        CS_VALUE_MAP( "GetStoredTagResponseMessage",                M6Console_SI_GetStoredTagResponseMessage ),
        CS_VALUE_MAP( "GetNumberOfStoredTagResponseMessages",       M6Console_SI_GetNumberOfStoredTagResponseMessages ),
        CS_VALUE_MAP( "DeleteStoredTagResponseMessages",            M6Console_SI_DeleteStoredTagResponseMessages ),
        CS_VALUE_MAP( "GetSystemStartupStatus",                     M6Console_SI_GetSystemStartupStatus ),
        CS_VALUE_MAP( "GetLaneControllerInterfaceStatus",           M6Console_SI_GetLaneControllerInterfaceStatus ),
        CS_VALUE_MAP( "GetSystemInterfaceStatus",                   M6Console_SI_GetSystemInterfaceStatus ),
        CS_VALUE_MAP( "GetDigBrdHdwrRemoteInventory",               M6Console_SI_GetDigBrdHdwrRemoteInventory ),
        CS_VALUE_MAP( "GetDigBrdCpuBootFmwrRemoteInventory",        M6Console_SI_GetDigBrdCpuBootFmwrRemoteInventory ),
        CS_VALUE_MAP( "GetDigBrdCpuApplFmwrRemoteInventory",        M6Console_SI_GetDigBrdCpuApplFmwrRemoteInventory ),
        CS_VALUE_MAP( "GetDigBrdFpgaUdpIpCoreFmwrRemoteInventory",  M6Console_SI_GetDigBrdFpgaUdpIpCoreFmwrRemoteInventory ),
        CS_VALUE_MAP( "SetIPAddressAndPortNumber",                  M6Console_SI_SetIPAddressAndPortNumber ),
        CS_VALUE_MAP( "GetIPAddressAndPortNumber",                  M6Console_SI_GetIPAddressAndPortNumber ),
        CS_VALUE_MAP( "SetIPAddress",                               M6Console_SI_SetIPAddress ),
        CS_VALUE_MAP( "GetIPAddress",                               M6Console_SI_GetIPAddress ),
        CS_VALUE_MAP( "GetUdpPortNumber",                           M6Console_SI_GetUdpPortNumber ),
        CS_VALUE_MAP( "SetBufferedTagTransactionMode",              M6Console_SI_SetBufferedTagTransactionMode ),
        CS_VALUE_MAP( "GetBufferedTagTransactionMode",              M6Console_SI_GetBufferedTagTransactionMode ),
        CS_VALUE_MAP( "SetDataAcknowledgeTimeoutPeriod",            M6Console_SI_SetDataAcknowledgeTimeoutPeriod ),
        CS_VALUE_MAP( "GetDataAcknowledgeTimeoutPeriod",            M6Console_SI_GetDataAcknowledgeTimeoutPeriod ),
        CS_VALUE_MAP( "GetFirmwareVersionNumbers",                  M6Console_SI_GetFirmwareVersionNumbers ),
        CS_VALUE_MAP( "SetSwitchBufferedTransactionMode",           M6Console_SI_SetSwitchBufferedTransactionMode ),
        
        CS_VALUE_MAP( "SetMode",                                    M6Console_MC_SetMode ),
        CS_VALUE_MAP( "GetMode",                                    M6Console_MC_GetMode ),

        CS_VALUE_MAP( "SetTdmParameters",                           M6Console_TC_SetTdmParameters ),
        CS_VALUE_MAP( "GetTdmParameters",                           M6Console_TC_GetTdmParameters ),
        CS_VALUE_MAP( "SetAsynchronousResponseAppendData",          M6Console_TC_SetAsynchronousResponseAppendData ),
        CS_VALUE_MAP( "GetAsynchronousResponseAppendData",          M6Console_TC_GetAsynchronousResponseAppendData ),
        CS_VALUE_MAP( "SetTransactionConfiguration",                M6Console_TC_SetTransactionConfiguration ),
        CS_VALUE_MAP( "GetTransactionConfiguration",                M6Console_TC_GetTransactionConfiguration ),
        CS_VALUE_MAP( "SetTransactionStateMachine",                 M6Console_TC_SetTransactionStateMachine ),
        CS_VALUE_MAP( "GetTransactionStateMachine",                 M6Console_TC_GetTransactionStateMachine ),
        CS_VALUE_MAP( "GetTxBuffer",                                M6Console_TC_GetTxBuffer ),
        CS_VALUE_MAP( "SetEnDecCommandMode",                        M6Console_TC_SetEnDecCommandMode ),
        CS_VALUE_MAP( "GetEnDecCommandMode",                        M6Console_TC_GetEnDecCommandMode ),
        CS_VALUE_MAP( "GetTagInterfaceStatus",                      M6Console_TC_GetTagInterfaceStatus ),
        CS_VALUE_MAP( "SetDutyCycle",                               M6Console_TC_SetDutyCycle ),
        
        CS_VALUE_MAP( "SetRetryCount",                              M6Console_TS_SetRetryCount ),
        CS_VALUE_MAP( "GetRetryCount",                              M6Console_TS_GetRetryCount ),
        CS_VALUE_MAP( "SetSeenCount",                               M6Console_TS_SetSeenCount ),
        CS_VALUE_MAP( "GetSeenCount",                               M6Console_TS_GetSeenCount ),
        CS_VALUE_MAP( "SetSeGoWriteData",                           M6Console_TS_SetSeGoWriteData ),
        CS_VALUE_MAP( "GetSeGoWriteData",                           M6Console_TS_GetSeGoWriteData ),
        CS_VALUE_MAP( "AllegroWritePage10wGenAck",                  M6Console_TS_AllegroWritePage10wGenAck ),
        
        CS_VALUE_MAP( "SetTransmitAttenuation",                     M6Console_RF_SetTransmitAttenuation ),
        CS_VALUE_MAP( "GetTransmitAttenuation",                     M6Console_RF_GetTransmitAttenuation ),
        CS_VALUE_MAP( "SetReceiveAttenuation",                      M6Console_RF_SetReceiveAttenuation ),
        CS_VALUE_MAP( "GetReceiveAttenuation",                      M6Console_RF_GetReceiveAttenuation ),
        CS_VALUE_MAP( "SetRangeAdjust",                             M6Console_RF_SetRangeAdjust ),
        CS_VALUE_MAP( "GetRangeAdjust",                             M6Console_RF_GetRangeAdjust ),
        CS_VALUE_MAP( "SetProtocolParameters",                      M6Console_RF_SetProtocolParameters ),
        CS_VALUE_MAP( "GetProtocolParameters",                      M6Console_RF_GetProtocolParameters ),
        CS_VALUE_MAP( "SetFrequency",                               M6Console_RF_SetFrequency ),
        CS_VALUE_MAP( "GetFrequency",                               M6Console_RF_GetFrequency ),
        CS_VALUE_MAP( "GetFirmwareId",                              M6Console_RF_GetFirmwareId ),
        CS_VALUE_MAP( "GetRfTransceiverStatus",                     M6Console_RF_GetRfTransceiverStatus  ),
        CS_VALUE_MAP( "ThirteenMHzControl",                         M6Console_RF_ThirteenMHzControl ),
        CS_VALUE_MAP( "ReferenceSynchronization",                   M6Console_RF_ReferenceSynchronization ),
        CS_VALUE_MAP( "RfTransceiverReset",                         M6Console_RF_RfTransceiverReset ),

        CS_VALUE_MAP( "SetRfAttenuation",                           M6Console_RF_SetRfAttenuation ),
        CS_VALUE_MAP( "GetRfAttenuation",                           M6Console_RF_GetRfAttenuation ),
        CS_VALUE_MAP( "SetDataDetect",                              M6Console_RF_SetDataDetect ),
        CS_VALUE_MAP( "GetDataDetect",                              M6Console_RF_GetDataDetect ),
        CS_VALUE_MAP( "SetLineLoss",                                M6Console_RF_SetLineLoss ),
        CS_VALUE_MAP( "GetLineLoss",                                M6Console_RF_GetLineLoss ),
        CS_VALUE_MAP( "SetUplinkSourceControl",                     M6Console_RF_SetUplinkSourceControl ),
        CS_VALUE_MAP( "GetUplinkSourceControl",                     M6Console_RF_GetUplinkSourceControl ),

        CS_VALUE_MAP( "GetDiagnosticStatus",                        M6Console_DI_GetDiagnosticStatus ),
        CS_VALUE_MAP( "GetDiagnosticInterfaceStatus",               M6Console_DI_GetDiagnosticInterfaceStatus ),
        CS_VALUE_MAP( "GetErrorLog",                                M6Console_DI_GetErrorLog ),
        CS_VALUE_MAP( "GetNumberOfErrorLogs",                       M6Console_DI_GetNumberOfErrorLogs ),
        CS_VALUE_MAP( "ClearErrorLogs",                             M6Console_DI_ClearErrorLogs ),
        CS_VALUE_MAP( "GetLCICommunicationStatistics",              M6Console_DI_GetLCICommunicationStatistics ),
        CS_VALUE_MAP( "GetUdpIpCoreCommunicationStatistics",        M6Console_DI_GetUdpIpCoreCommunicationStatistics ),        

        CS_VALUE_MAP( "ResetDatalink",                              M6Console_ResetDatalink ),
        CS_VALUE_MAP( "VerifyConnection",                           M6Console_VerifyConnection ),
        CS_VALUE_MAP( "GetDebuggingOptions",                        M6Console_GetDebuggingOptions ),
        CS_VALUE_MAP( "SetDebuggingOptions",                        M6Console_SetDebuggingOptions ),
        CS_VALUE_MAP( "ClientRequest",                              M6Console_ClientRequest ),
        CS_VALUE_MAP( "SetDebugOptionsToDefault",                   M6Console_SetDebugOptionsToDefault ),
        CS_VALUE_MAP( "EditConfigurationItem",                      M6Console_EditConfigurationItem ),
        
        CS_VALUE_MAP( "DisplayHardwareState",                       M6Console_DisplayHardwareState ),
        CS_VALUE_MAP( "GenericTest",                                M6Console_GenericTest ),
        CS_VALUE_MAP( "RequestDriverState",                         M6Console_RequestDriverState ),
        CS_VALUE_MAP( "RequestDeviceStatus",                        M6Console_RequestDeviceStatus ),
        CS_VALUE_MAP( "SendGenericGroupCommand",                    M6Console_SendGenericGroupCommand ),
        CS_VALUE_MAP( "EnableListenOnlyMode",                       M6Console_EnableListenOnlyMode ),
        CS_VALUE_MAP( "DisableListenOnlyMode",                      M6Console_DisableListenOnlyMode ),
        CS_VALUE_MAP( "ClientResponse",                             M6Console_ClientResponse ),
        CS_VALUE_MAP( "EnableClientMessageMonitor",                 M6Console_EnableClientMessageMonitor ),
        CS_VALUE_MAP( "DisableClientMessageMonitor",                M6Console_DisableClientMessageMonitor ),
        CS_VALUE_MAP( "GetDebuggingOptionsUnlessFirst",             M6Console_GetDebuggingOptionsUnlessFirst ),
        CS_VALUE_MAP( "EnableIoAudit",                              M6Console_EnableIoAudit ),
        CS_VALUE_MAP( "DisableIoAudit",                             M6Console_DisableIoAudit ),
        CS_VALUE_MAP( "ResetStatistics",                            M6Console_ResetStatistics ),
        CS_VALUE_MAP( "EnableClientAudit",                          M6Console_EnableClientAudit ),
        CS_VALUE_MAP( "DisableClientAudit",                         M6Console_DisableClientAudit ),
        CS_VALUE_MAP( "SystemCommand",                              M6Console_SystemCommand ),
        CS_VALUE_MAP( "EnableMuteMode",                             M6Console_EnableMuteMode ),
        CS_VALUE_MAP( "DisableMuteMode",                            M6Console_DisableMuteMode ),
        CS_VALUE_MAP( "EnableDeafMode",                             M6Console_EnableDeafMode ),
        CS_VALUE_MAP( "DisableDeafMode",                            M6Console_DisableDeafMode ),
        CS_VALUE_MAP( "DiagnosticPortCommand",                      M6Console_DiagnosticPortCommand ),
    CS_VALUE_MAP_END

    return( sFormatMappedValue( mapConsoleCommands, (ULONGWORD) uwCommand, pMemory ) ) ;
}

PRIVATE CHAR *
sConsoleResponse(
    TemporaryMemory *pMemory,
    UWORD uwResponse
) {
    CS_VALUE_MAP_BEGIN( mapConsoleResponses )
        CS_VALUE_MAP( "VerifyConnectionResponse",                   M6Console_VerifyConnectionResponse ),
        CS_VALUE_MAP( "Debugging Options",                          M6Console_DebuggingOptions ),
        CS_VALUE_MAP( "MonitorClientRequest",                       M6Console_MonitorClientRequest ),
        CS_VALUE_MAP( "MonitorClientResponse",                      M6Console_MonitorClientResponse ),
        CS_VALUE_MAP( "MonitorIoResponse",                          M6Console_MonitorIoResponse ),
        CS_VALUE_MAP( "DriverStateResponse",                        M6Console_DriverStateResponse ),
        CS_VALUE_MAP( "ConfigurationStream",                        M6Console_ConfigurationStream ),
        CS_VALUE_MAP( "DeviceStatusStream",                         M6Console_DeviceStatusStream ),
        CS_VALUE_MAP( "ClientAuditStream",                          M6Console_ClientAuditStream ),
        CS_VALUE_MAP( "DeviceAuditStream",                          M6Console_DeviceAuditStream ),
   CS_VALUE_MAP_END

    return( sFormatMappedValue( mapConsoleResponses, (ULONGWORD) uwResponse, pMemory ) ) ;
}

void
vSendConsoleMessage(
    CommandInterface    *pCI,
    Console_SB          *pConsoleSB,
    UWORD               uwTxId,
    void                *pvData,
    size_t              stLength,
    BS_BITSTREAM_INFO   *pBitStreamInfo
) {
    if ( pCI->bLogConsoleMessageActivity ) {
        CS_LPRINTF( "Sending %s Console message.\n", sConsoleResponse( pCI->pMemory, uwTxId ) ) ;
        if ( pCI->bLogConsoleMessageDetail ) {
            if ( pBitStreamInfo != NULL ) {
                CS_LPRINTF( "  Console message detail:\n" ) ;
                vDisplayStructure( pBitStreamInfo, pvData ) ;
            }
        }
        if ( pCI->bLogConsoleMessageBinary ) {
            ByteString bsTemp ;
            vBsAttachToByteArray( &bsTemp, (UCHAR*)pvData, stLength, stLength ) ;
            CS_LPRINTF( "Sending %ld bytes to Console:\n", ulBsLength( &bsTemp ) ) ;
            vBsAnnotate( &bsTemp ) ;
        }
    }
    vSendConsoleBytes( pCI->pvHostContext, pConsoleSB->csoConsole, pvData, (UWORD) stLength ) ;
}

void
vSendConsoleResponse(
    CommandInterface    *pCI,
    UWORD               uwTxId,
    void                *pvData,
    size_t              stLength,
    BS_BITSTREAM_INFO   *pBitStreamInfo
) {
    vSendConsoleMessage( pCI, pCI->pActiveConsole, uwTxId, pvData, stLength, pBitStreamInfo ) ;
}

void
vMonitorClientMessage(
    CommandInterface    *pCI,
    BOOLEAN             bCommand,
    ByteString          *pbsMsg
) {
    UWORD               uwTxId ;
    Console_SB          *pConsole_SB ;
    BOOLEAN             bMessageFormatted = FALSE ;
    
    if  ( bCommand ) {
        uwTxId = M6Console_MonitorClientRequest ;
    }
    else {
        uwTxId = M6Console_MonitorClientResponse ;
    }
    
    vResetListIterator( pCI->pConsoles ) ;
    while ( bIterateList( pCI->pConsoles, (void**) &pConsole_SB ) ) {
        if ( pConsole_SB->bMonitorClientMessages ) {
            if ( !bMessageFormatted ) {
                vBsClear( pCI->pbsConsoleBuffer ) ;
                vBsAppendInt16( pCI->pbsConsoleBuffer, uwTxId ) ;
                vBsAppendByteString( pCI->pbsConsoleBuffer, pbsMsg ) ;
                bMessageFormatted = TRUE ;
            }
            vSendConsoleBytes( pCI->pvHostContext, pConsole_SB->csoConsole,
                pucBsGetByteArray( pCI->pbsConsoleBuffer ), 
                (UCHAR) ulBsLength( pCI->pbsConsoleBuffer ) ) ;
        }
    }
}

void
vSendVerifyResponse(
    CommandInterface    *pCI
) {
    UWORD uwResponse = M6Console_VerifyConnectionResponse ;
    vSendConsoleBytes( pCI->pvHostContext, pCI->pActiveConsole->csoConsole, &uwResponse, sizeof uwResponse ) ;
}

void
vPackAndSendConsoleCommand(
    CommandInterface    *pCI,
    CommandGroupId      eGroupId,
    UWORD               uwConsoleCmd, 
    ByteString          *pbsCmdPayload,
    BS_BITSTREAM_INFO   *pBitStreamDefinition
) {
    vBsClear( pCI->pbsConsoleMsg ) ;
    if ( pBitStreamDefinition != NULL ) {
        iPackBitStream( pBitStreamDefinition, pCI->pbsConsoleMsg, pucBsIndex( pbsCmdPayload ), ulBsBytesRemaining( pbsCmdPayload ) ) ; 
    }
    vQueueCommandRequest( pCI, eGroupId, uwConsoleCmd, pCI->pbsConsoleMsg ) ;
}

INT16
iPackAndSendConsoleCommand(
    CommandInterface    *pCI,
    CommandGroupId      eGroupId,
    UWORD               uwConsoleCmd, 
    ByteString          *pbsCmdPayload,
    BS_BITSTREAM_INFO   *pBitStreamDefinition
) {
    vBsClear( pCI->pbsConsoleMsg ) ;
    if ( pBitStreamDefinition != NULL ) {
        INT16 iResult = iPackBitStream( pBitStreamDefinition, pCI->pbsConsoleMsg, pucBsIndex( pbsCmdPayload ), (size_t) ulBsBytesRemaining( pbsCmdPayload ) ) ;
        if( iResult != BITSTREAM_NO_ERROR ) {
            CS_LPRINTF( "Error packing command payload.\n" ) ;
            return( iResult ) ;
        }
    }
    vQueueCommandRequest( pCI, eGroupId, uwConsoleCmd, pCI->pbsConsoleMsg ) ;
    return( 0 ) ;
}

BOOLEAN
bPackAndSendConsoleCommand(
    CommandInterface    *pCI,
    CommandGroupId      eGroupId,
    UWORD               uwConsoleCmd, 
    ByteString          *pbsCmdPayload,
    BS_BITSTREAM_INFO   *pBitStreamDefinition
) {
    if ( iPackAndSendConsoleCommand( pCI, eGroupId, uwConsoleCmd, pbsCmdPayload, pBitStreamDefinition ) != BITSTREAM_NO_ERROR ) {
        return( TRUE ) ;
    }
    return( FALSE ) ;
}


void
vSetDebugOption(
    CHAR                *sOptName,
    BOOLEAN             *pOptState,
    BOOLEAN             bNewState
) {
    if ( *pOptState != bNewState ) {
        CS_LPRINTF( "%s option has been %s.", sOptName, bNewState ? "enabled" : "disabled" ) ;
        *pOptState = bNewState ;
    }
}

void
vSummarizeCommandGroupState(
    CommandGroupInterface   *pCGI,
    CommandGroupSummary     *p
) {
    p->ucCommandGroupId = (UCHAR) pCGI->eCommandGroupId ;
    p->ucCommandState = (UCHAR) pCGI->eCommandState ;
    p->ucInCmdSeqNum = pCGI->ucInCmdSeqNum ;
    p->ucOutCmdSeqNum = pCGI->ucOutCmdSeqNum ;
    p->ucSyncState = (UCHAR) pCGI->eSyncState ;
    p->ucWriteQueueSize = ucObjectQueueCount( pCGI->pWriteQueue ) ;
    p->bFlowControlEnabled = pCGI->bFlowControlEnabled ;
    p->ucAckTimeouts = pCGI->ucAckTimeouts ;
    p->ucCommandTimeouts = pCGI->ucCommandTimeouts ;
}

void
vSummarizeDriverState(
    CommandInterface        *pCI
) {    
    DriverState             state ;
    CommandGroupInterface   *pCGI ;
    UCHAR                   i ;
        
    state.uwTxId = M6Console_DriverStateResponse ;
    state.InterfaceState.ulReportTime = ulGetCurrentTime() ;
    state.InterfaceState.ucOpState = (UCHAR) pCI->eOpState ;
    state.InterfaceState.ucInMsgSeqNum = pCI->ucInMsgSeqNum ;
    state.InterfaceState.ucOutMsgSeqNum = pCI->ucOutMsgSeqNum ;
    state.InterfaceState.ucSyncState = (UCHAR) pCI->eSyncState ;
    state.InterfaceState.ucBufferPoolSize = ucObjectQueueCount( pCI->pBufferPool ) ;

    state.InterfaceState.ulStatisticsResetTime = pCI->ulStatisticsResetTime ;
    state.InterfaceState.ulTotalMsgsReceived = pCI->ulTotalMsgsReceived ;
    state.InterfaceState.ulTotalMsgsSent = pCI->ulTotalMsgsSent ;
    state.InterfaceState.uwTotalMsgSeqNumberResyncs = pCI->uwTotalMsgSeqNumberResyncs ;
    
    state.InterfaceState.ucResetCount = pCI->ucResetCount ;
    state.InterfaceState.ulResetTime = pCI->ulResetTime ;
    state.InterfaceState.ulInitializationCount = pCI->ulInitializationCount ;
        
    state.InterfaceState.ulDigBrdCpuBootFirmwareVersion = pCI->ulDigBrdCpuBootFirmwareVersion ;
    state.InterfaceState.ulDigBrdApplicationFirmwareVersion = pCI->ulDigBrdApplicationFirmwareVersion ;
    state.InterfaceState.ulDigBrdFPGA1FirmwareVersion = pCI->ulDigBrdFPGA1FirmwareVersion ;
    state.InterfaceState.ulDaughterBrdFPGA2FirmwareVersion = pCI->ulDaughterBrdFPGA2FirmwareVersion ;
    state.InterfaceState.ulRfTransceiverFPGAFirmwareVersion = pCI->ulRfTransceiverFPGAFirmwareVersion ;

    vResetListIterator( pCI->pCommandGroupList ) ;
    i = 0 ;
    while ( bIterateList( pCI->pCommandGroupList, (void**) &pCGI ) ) {
        CommandGroupSummary *p = &state.GroupStates[ i ] ;
        vSummarizeCommandGroupState( pCGI, p ) ;
        memcpy( &state.GroupStats[ i ], &pCGI->Stats , sizeof( CommandGroupStats ) ) ;
        i++ ;
    }

    state.ClientState.ucRequestedMode = (UCHAR) pCI->uwRequestedMode ;
    state.ClientState.ucCurrentMode = (UCHAR) pCI->uwCurrentMode ;
    
    state.ClientState.bFirmwareDownloadInProgress = pCI->bFirmwareDownloadInProgress ;
    state.ClientState.ulCurrentSRecord = pCI->ulCurrentSRecord ;
        
    state.ClientState.uwDeviceId = pCI->pCfg->uwDeviceId ;
    state.ClientState.ulTimeOfLastChange = pCI->ulTimeOfLastChange ;
    state.ClientState.ucReportedStatus = pCI->ucReportedStatus ;
    state.ClientState.ucReportedState = pCI->ucReportedState ;
    state.ClientState.ucReportedReason = pCI->ucReportedReason ;
    
    state.ClientState.ulClientMessagesReceived = pCI->ulClientMessagesReceived ;
    state.ClientState.ulClientMessagesSent = pCI->ulClientMessagesSent ;

    state.ClientState.ucRequestedBufferedTransactionMode = pCI->ucRequestedBufferedTransactionMode ;
    state.ClientState.ucBufferedTransactionMode = pCI->ucBufferedTransactionMode ;
    state.ClientState.ulBufferedTransactions = pCI->ulBufferedTransactions ;
    state.ClientState.ulMostRecentUnbufferedTransaction = pCI->ulMostRecentUnbufferedTransaction ;
    
    state.ClientState.bConfigurationChangesPending = pCI->bConfigurationChangesPending ;
    state.ClientState.bReaderStateIsKnown = pCI->bReaderStateIsKnown ;
            
    vSendConsoleResponse( pCI, M6Console_DriverStateResponse, &state, sizeof state, NULL ) ;
}

BOOLEAN
bGetNextConfigurationRecord(
    void                *pvContext,
    CHAR                **psData,
    UWORD               *puwLength
) {
    CHAR                *sKey ;
    CS_STR_LIST         *pList = (CS_STR_LIST*) pvContext ;
    
    if ( bCsIterateStrEquiv( pList, (const CHAR **) &sKey, (const CHAR **) psData ) ) { 
        *puwLength = (UWORD) strlen( *psData ) ;
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

void
vFlushAuditBuffer(
    CommandInterface    *pCI
) {
    if ( pCI->uwAuditRecordsBuffered > 0 ) {
        vBsSetInt16At( pCI->pbsAuditBuffer, 4, pCI->uwAuditRecordsBuffered ) ;      /* Set record count */
        {
            Console_SB *pConsole ;
            vResetListIterator( pCI->pConsoles ) ;
            while ( ( pConsole = (Console_SB*) pvIterateList( pCI->pConsoles ) ) != NULL ) {
                if ( pConsole->bAuditDeviceIo ) {
                    vSendConsoleBytes( pCI->pvHostContext, 
                        pConsole->csoConsole,
                        pucBsGetByteArray( pCI->pbsAuditBuffer ), 
                        (UWORD) ulBsLength( pCI->pbsAuditBuffer ) ) ;
                }
            }
        }
    }
    vBsClear( pCI->pbsAuditBuffer ) ;
    vBsAppendInt16( pCI->pbsAuditBuffer, M6Console_DeviceAuditStream ) ;            /* TxId */
    vBsAppendInt16( pCI->pbsAuditBuffer, 1 ) ;                                      /* Segment Number */
    vBsAppendInt16( pCI->pbsAuditBuffer, 0 ) ;                                      /* Future record count */
    vBsAppendByte( pCI->pbsAuditBuffer, 1 ) ;                                       /* last segment flag, true */
    pCI->uwAuditRecordsBuffered = 0 ;
}


void
vSendDialogAuditRecord(
    void                *pvContext,
    UCHAR               ucSourceId,
    ByteString          *pbsData
) {
    CommandInterface    *pCI = (CommandInterface*) pvContext ;

    CS_HIGHRES_TIME_T   tNow ;

    if ( pCI->bLogMPI6000MessageBinary ) {
        if ( ucSourceId == 1 ) {
            CS_LPRINTF( "Received %lu bytes from MPI6000:\n", ulBsLength( pbsData ) ) ;
            vBsAnnotate( pbsData ) ;
        }
        else {
            CS_LPRINTF( "Sending %lu bytes to MPI6000:\n", ulBsLength( pbsData ) ) ;
            vBsAnnotate( pbsData ) ;
        }
    }
    
    if ( pCI->bDeviceAuditingEnabled ) {
        ULONGWORD ulSpaceRemaining = ulBsSpaceRemaining( pCI->pbsAuditBuffer ) ;
        ULONGWORD ulSpaceRequired = (ULONGWORD) ( ulBsLength( pbsData ) + 16 ) ;
        
        if ( ulSpaceRemaining <  ulSpaceRequired ) {
            vFlushAuditBuffer( pCI ) ;
        }        
        vCsGetHighResTime( &tNow ) ;
        vBsAppendInt16( pCI->pbsAuditBuffer, pCI->uwAuditRecordSequenceNumber ) ;       /* Record Number */
        pCI->uwAuditRecordSequenceNumber = (UWORD) ( pCI->uwAuditRecordSequenceNumber + 1 ) ;
        vBsAppendBytes( pCI->pbsAuditBuffer, (UCHAR*) &tNow, (ULONGWORD) sizeof tNow ) ;/* TimeStamp */
        if ( ucSourceId == 1 ) {
            vBsAppendByte( pCI->pbsAuditBuffer, 2 ) ;                                   /* Source ID = MPI6000 */
        }
        else {
            vBsAppendByte( pCI->pbsAuditBuffer, 1 ) ;                                   /* Source ID = Driver */
        }
        vBsAppendInt16( pCI->pbsAuditBuffer, (UWORD) ulBsLength( pbsData ) ) ;          /* Length of data */
        vBsAppendByteString( pCI->pbsAuditBuffer, pbsData ) ;                           /* Data */
        
        pCI->uwAuditRecordsBuffered = (UWORD) ( pCI->uwAuditRecordsBuffered + 1 ) ;
        if ( pCI->pCfg->uwAuditBufferFlushInterval == 0 ) {
            vFlushAuditBuffer( pCI ) ;
        }
    }
}

void
vSendConsoleStream(
    CommandInterface    *pCI,
    UWORD               uwTxId,
    bGetNextRecordFunc  fbGetRecordFunc,
    void                *pvContext
) {
#define MAX_STREAM_RECORD_SIZE 128

    UWORD               uwSegmentNumber = 1 ;
    UWORD               uwRecordNumber = 1 ;
    UWORD               uwDataLength ;
    CHAR                *sData ;
    UWORD               uwSpaceRemaining = 0 ;
    UWORD               uwNumberOfRecords = 0 ;
    
    vBsClear( pCI->pbsConsoleBuffer ) ;
    while ( fbGetRecordFunc( pvContext, &sData, &uwDataLength ) ) {
        if ( uwDataLength >= uwSpaceRemaining ) {
            if ( ulBsLength( pCI->pbsConsoleBuffer ) > 0 ) {
                vBsSetInt16At( pCI->pbsConsoleBuffer, 4, uwNumberOfRecords ) ;
                vSendConsoleResponse( pCI, uwTxId, pucBsGetByteArray( pCI->pbsConsoleBuffer ),
                    (size_t) ulBsLength( pCI->pbsConsoleBuffer ), NULL ) ;
                vBsClear( pCI->pbsConsoleBuffer ) ;
                uwNumberOfRecords = 0 ;
            }
            vBsAppendInt16( pCI->pbsConsoleBuffer, uwTxId ) ;
            vBsAppendInt16( pCI->pbsConsoleBuffer, uwSegmentNumber ) ;
            vBsAppendInt16( pCI->pbsConsoleBuffer, 0 ) ;    /* Future # of records */
            vBsAppendByte( pCI->pbsConsoleBuffer, 0 ) ;     /* Future last segment flag */
            uwSegmentNumber ++ ;
        }
        vBsAppendInt16( pCI->pbsConsoleBuffer, uwRecordNumber ) ;
        vBsAppendInt16( pCI->pbsConsoleBuffer, uwDataLength ) ;
        vBsAppendBytes( pCI->pbsConsoleBuffer, (UCHAR*) sData, uwDataLength ) ;
        uwNumberOfRecords ++ ;
        uwRecordNumber ++ ;
        if ( ulBsLength( pCI->pbsConsoleBuffer ) >= MAX_STREAM_RECORD_SIZE ) {
            uwSpaceRemaining = 0 ;
        }
        else {
            uwSpaceRemaining = (UWORD)( MAX_STREAM_RECORD_SIZE - ulBsLength( pCI->pbsConsoleBuffer ) ) ;
        }
    }
    if ( ulBsLength( pCI->pbsConsoleBuffer ) > 0 ) {
        vBsSetInt16At( pCI->pbsConsoleBuffer, 4, uwNumberOfRecords ) ;
        vBsSetByteAt( pCI->pbsConsoleBuffer, 6, 1 ) ;   /* Last segment flag */
        vSendConsoleResponse( pCI, uwTxId, pucBsGetByteArray( pCI->pbsConsoleBuffer ), 
            (size_t) ulBsLength( pCI->pbsConsoleBuffer ), NULL ) ;
    }
}

/*
 * Prototype for unadvertised (but public) CS function.
 */
RETCODE rCsUpdateStrListFromStruct(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo,
    CS_STR_LIST             *pStrList
) ;

void
vSendConfiguration(
    CommandInterface    *pCI
) {
    CS_STR_LIST *pStrList = pCsCreateStrList( "" ) ;
    rCsUpdateStrListFromStruct( pCI->pvHostContext, ((SB_T*)pCI->pvHostContext)->pCfgTable, pStrList ) ;
    vCsResetStrEquivIteration( pStrList ) ;
    vSendConsoleStream( pCI, M6Console_ConfigurationStream, bGetNextConfigurationRecord, pStrList ) ;
    vCsDestroyStrList( pStrList ) ;
}

typedef struct {
    ObjectList *pList ;
    CHAR        sBuffer[ 200 ] ;
} DeviceStatusStreamContext ;

BOOLEAN
bGetNextDeviceStatusRecord(
    void                *pvContext,
    CHAR                **psData,
    UWORD               *puwLength
) {
    HardwareComponent   *p ;
    DeviceStatusStreamContext *pContext = (DeviceStatusStreamContext*) pvContext ;
    
    if ( bIterateList( pContext->pList, (void**) &p ) ) {
        int len = sprintf( pContext->sBuffer, "%s,%u,%u,%lu,%u,%lu",
            p->sName, p->ucSeverity, p->bOk, p->ulState,  p->ucReportedReason, p->ulReportTime ) ;
        *puwLength = (UWORD) len ;
        *psData = pContext->sBuffer ;
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

void
vSendDeviceStatus(
    CommandInterface    *pCI
) {
    DeviceStatusStreamContext Context ;
    Context.pList = pCI->pFaultManager->pHardwareComponents ;
    vResetListIterator( pCI->pFaultManager->pHardwareComponents ) ;
    vSendConsoleStream( pCI, M6Console_DeviceStatusStream, bGetNextDeviceStatusRecord, &Context ) ;
}

BS_BITSTREAM_INFO *
pCommandPayloadDefinition(
    CommandInterface    *pCI,
    UWORD               uwTxId
) {
    typedef struct _TxIdMappingTable {
        UWORD                       uwTxId ;
        GetBitStreamDescriptorFunc  pGetDescriptorFunc ;
    } TxIdMappingTable ;
    
    static TxIdMappingTable XlationTable[] = {
        { M6Console_SI_SetIPAddressAndPortNumber,               pSetUdpIpAddressAndPortNumberCommand },
        { M6Console_SI_GetIPAddressAndPortNumber,               NULL },
        { M6Console_SI_SetIPAddress,                            pSetUdpIpAddressCommand },
        { M6Console_SI_GetIPAddress,                            NULL },
        { M6Console_SI_GetUdpPortNumber,                        NULL },
        { 0,                                                    NULL }
    } ;
    TxIdMappingTable *p = XlationTable ;
    pCI = pCI ;
    while ( p->uwTxId != 0 ) {
        if ( p->uwTxId == uwTxId ) {
            break ;
        }
        p++ ;
    }
    if ( p->pGetDescriptorFunc != NULL ) {
        return( p->pGetDescriptorFunc() ) ;
    }
    return( NULL ) ;    
}

void
vAuditBufferFlushTimerHandler(
    void                    *pvContext,
    UWORD                   uwTimerId
) {
    CommandInterface        *pCI = pvContext ;
    uwTimerId = uwTimerId ;
    /*
     * If there are no consoles listening yet, let the buffer fill up
     * before doing a flush.   This may allow capture of startup messages
     * before the consoles have had a chance to connect.
     */
    if ( ucListSize( pCI->pConsoles ) > 0 ) {
        vFlushAuditBuffer( pCI ) ;
    }
    vStartTimer( pCI->pAuditBufferFlushTimer ) ;
}


PRIVATE void
vInitializeConsoleInterface(
    CommandInterface    *pCI
) {
    pCI->pActiveConsole = NULL ;
    pCI->pConsoles = pCreateObjectList( 5 ) ;
    pCI->pbsConsoleBuffer = pBsCreateByteString( 200 ) ;
    pCI->pbsAuditBuffer = pBsCreateByteString( 255  /* pCI->pCfg->uwAuditBufferSize */ ) ;
    pCI->pbsConsoleMsg = pBsCreateByteString( MPI6000_MAX_MSG_SIZE ) ;

    pCI->bDeviceAuditingEnabled = pCI->pCfg->bEnableAuditingAtStartup ;
    pCI->bClientAuditingEnabled = pCI->pCfg->bEnableAuditingAtStartup ;
    
    pCI->pAuditBufferFlushTimer = pAllocateTimer( pCI->pMultiTimer, 0, 
        pCI->pCfg->uwAuditBufferFlushInterval, vAuditBufferFlushTimerHandler, pCI ) ;
    
    if ( pCI->pCfg->uwAuditBufferFlushInterval > 0 ) {
        vStartTimer( pCI->pAuditBufferFlushTimer ) ;
    }
}

Console *
pCreateConsole(
    CommandInterface    *pCI
) {
    Console             *pConsole = pvCsAllocateOrDie( sizeof *pConsole ) ;
    vInitializeConsoleInterface( pCI ) ;
    return( pConsole ) ;
}


void
vSendDebuggingOptionsToConsoleClients(
    CommandInterface    *pCI
) {
    Console_SB *pConsole_SB ;
    DebuggingOptions Opts ;
    DebuggingOptions *pOpts = &Opts ;
    memset( pOpts, 0, sizeof *pOpts ) ;
    
    pOpts->uwTxId = M6Console_DebuggingOptions ;
    
    pOpts->bLogActivity                 = pCI->bLogActivity ;
    
    pOpts->bLogMPI6000MessageActivity   = pCI->bLogMPI6000MessageActivity ;
    pOpts->bLogMPI6000MessageDetail     = pCI->bLogMPI6000MessageDetail ;
    pOpts->bLogMPI6000MessageBinary     = pCI->bLogMPI6000MessageBinary ;
    
    pOpts->bLogSequenceNumberActivity   = pCI->bLogSequenceNumberActivity ;
    pOpts->bLogCommandEventActivity     = pCI->bLogCommandEventActivity ;
    
    pOpts->bLogClientMessageActivity    = pCI->bLogClientMessageActivity ;
    pOpts->bLogClientMessageDetail      = pCI->bLogClientMessageDetail ;
    pOpts->bLogClientMessageBinary      = pCI->bLogClientMessageBinary ;
    
    pOpts->bLogConsoleMessageActivity   = pCI->bLogConsoleMessageActivity ;
    pOpts->bLogConsoleMessageDetail     = pCI->bLogConsoleMessageDetail ;
    pOpts->bLogConsoleMessageBinary     = pCI->bLogConsoleMessageBinary ;
    
    pOpts->bLogConnectionVerificationActivity = pCI->bLogConectionVerificationActivity ;
    
    // Send message to all console clients
    vResetListIterator( pCI->pConsoles ) ;
    while ( bIterateList( pCI->pConsoles, (void**) &pConsole_SB ) ) {
        vSendConsoleBytes( pCI->pvHostContext, pConsole_SB->csoConsole, pOpts, sizeof Opts ) ;
    }
}


Console_SB * 
pCreateConsoleInterface(
    CSOBJECT        csoConsole
) {
    Console_SB      *pSB = (Console_SB*) pvCsAllocateOrDie( sizeof *pSB ) ;
    pSB->csoConsole = csoConsole ;
    pSB->bMonitorClientMessages = FALSE ;
    pSB->bAuditDeviceIo = FALSE ;
    pSB->bAuditClientIo = FALSE ;
    return( pSB ) ;
}

void
vProcessConsoleMessage(
    void            *pvCI,
    CSOBJECT        csoConsole,
    ByteString      *pbsMsg
) {
    CommandInterface *pCI = pvCI ;
    UWORD uwTxId ;
    
    pCI->pActiveConsole = (Console_SB*) pvCsGetAuxSB( csoConsole ) ;
    if ( pCI->pActiveConsole == NULL ) {
        pCI->pActiveConsole = pCreateConsoleInterface( csoConsole ) ;
        rCsSetAuxSB( csoConsole, pCI->pActiveConsole ) ;
        bAddObjectToList( pCI->pConsoles, pCI->pActiveConsole ) ;
    }
    
    if ( ulBsLength( pbsMsg ) >= 2 ) {
        vBsReset( pbsMsg ) ;
        uwTxId = uwBsGetNextInt16( pbsMsg ) ;
        if ( pCI->bLogConsoleMessageActivity ) {
            if ( ( ( uwTxId != M6Console_VerifyConnection ) && ( uwTxId != M6Console_RequestDriverState ) ) || 
                 ( pCI->bLogConectionVerificationActivity ) ) {
                CS_LPRINTF( "Received %s console command.\n", sConsoleCommand( pCI->pMemory, uwTxId ) ) ;
 
                if ( pCI->bLogConsoleMessageDetail ) {
                    BS_BITSTREAM_INFO *pDescriptor = pCommandPayloadDefinition( pCI, uwTxId ) ;
                    if ( pDescriptor != NULL ) {
                        CS_LPRINTF( "  Console command message detail:\n" ) ;
                        vDisplayBitStream( pDescriptor, pbsMsg ) ;
                    }
                }
                if ( pCI->bLogConsoleMessageBinary ) {
                    CS_LPRINTF( "Received %lu bytes from Console:\n", ulBsLength( pbsMsg ) ) ;
                    vBsAnnotate( pbsMsg ) ;
                }
            }
        }
        switch ( uwTxId ) {
            /*
             * System Interface Group
             */
            case M6Console_SI_SystemIdentify : {
                vSendSystemIdentifyCommand( pCI ) ;
                break ;
            }
            case M6Console_SI_SetTimeAndDate : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_SetTimeAndDate, pbsMsg, pSetTimeAndDateCommand() ) ;
                break ;
            }
            case M6Console_SI_GetTimeAndDate : {
                vSendGetTimeAndDateCommand( pCI ) ;           
                break ;
            }
            case M6Console_SI_ResetReader : {
                vSendReaderReset( pCI ) ;
                break ;
            }
            case M6Console_SI_GetStoredTagResponseMessage : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetBufferedTagTransaction, pbsMsg, pGetBufferedTagTransactionCommand() ) ;
                break ;
            }
            case M6Console_SI_GetNumberOfStoredTagResponseMessages : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetNumberOfBufferedTagTransactions, pbsMsg, NULL ) ;
                break ;
            }
            case M6Console_SI_DeleteStoredTagResponseMessages : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_DeleteAllBufferedTagTransactions, pbsMsg, pDeleteAllBufferedTagTransactionsCommand() ) ;
                break ;
            }                
            case M6Console_SI_GetSystemStartupStatus : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetSystemStartupStatus, NULL, NULL ) ;
                break ;
            }
            case M6Console_SI_GetLaneControllerInterfaceStatus : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetLcInterfaceStatus, NULL, NULL ) ;
                break ;
            }
            case M6Console_SI_GetSystemInterfaceStatus : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetSystemInterfaceStatus, NULL, NULL ) ;
                break ;
            }
            case M6Console_SI_GetDigBrdHdwrRemoteInventory : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetDigBrdHdwrRemoteInventory, NULL, NULL ) ;
                break ;
            }
            case M6Console_SI_GetDigBrdCpuBootFmwrRemoteInventory : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetDigBrdCpuBootFmwrRemoteInventory, NULL, NULL ) ;
                break ;
            }
            case M6Console_SI_GetDigBrdCpuApplFmwrRemoteInventory : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetDigBrdCpuApplFmwrRemoteInventory, NULL, NULL ) ;
                break ;
            }
            case M6Console_SI_GetDigBrdFpgaUdpIpCoreFmwrRemoteInventory : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetDigBrdFpgaUdpIpCoreFmwrRemoteInventory, NULL, NULL ) ;
                break ;
            }
            case M6Console_SI_SetIPAddressAndPortNumber : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_SetUdpIpAddressAndPortNumber, pbsMsg, pSetUdpIpAddressAndPortNumberCommand() ) ;
                break ;
            }
            case M6Console_SI_GetIPAddressAndPortNumber : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetUdpIpAddressAndPortNumber, pbsMsg, NULL ) ;
                break ;
            }
            case M6Console_SI_SetIPAddress : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_SetUdpIpAddress, pbsMsg, pSetUdpIpAddressCommand() ) ;
                break ;
            }
            case M6Console_SI_GetIPAddress : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetUdpIpAddress, pbsMsg, NULL ) ;
                break ;
            }
            case M6Console_SI_GetUdpPortNumber : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetUdpIpPortNumber, pbsMsg, NULL ) ;
                break ;
            }            
            case M6Console_SI_SetBufferedTagTransactionMode : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_SetBufferedTagTransactionMode, pbsMsg, pSetBufferedTagTransactionModeCommand() ) ;
                break ;
            }
            case M6Console_SI_GetBufferedTagTransactionMode : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetBufferedTagTransactionMode, NULL, NULL ) ;
                break ;
            }
            case M6Console_SI_SetDataAcknowledgeTimeoutPeriod : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_SetDataAcknowledgeTimeoutPeriod, pbsMsg, pSetDataAcknowledgeTimeoutPeriodCommand() ) ;
                break ;
            }
            case M6Console_SI_GetDataAcknowledgeTimeoutPeriod : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetDataAcknowledgeTimeoutPeriod, pbsMsg, pGetDataAcknowledgeTimeoutPeriodCommand() ) ;
                break ;
            }
            case M6Console_SI_GetFirmwareVersionNumbers : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetFirmwareVersionNumbers, pbsMsg, NULL ) ;
                break ;
            }
            case M6Console_SI_SetSwitchBufferedTransactionMode : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_SetSwitchBufferedTransactionModeEnable, pbsMsg, pSetSwitchBufferedTransactionModeEnableCommand() ) ;
                break ;
            }
            case M6Console_SI_EraseEntireTransactionBufferSpace : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_EraseEntireTagBufferSpace, pbsMsg, NULL ) ;
                break ;
            }
            case M6Console_SI_GetSystemSerialNumber : {
                vPackAndSendConsoleCommand( pCI, CGI_SystemInterface, SIC_GetSystemSerialNumber, NULL, NULL ) ;
                break;
            }
            /*
             * Mode Command Group
             */
            case M6Console_MC_SetMode : {
                vPackAndSendConsoleCommand( pCI, CGI_ModeCommand, MCC_SetMode, pbsMsg, pSetModeCommand() ) ;
                break ;
            }
            case M6Console_MC_GetMode : {
                vPackAndSendConsoleCommand( pCI, CGI_ModeCommand, MCC_GetMode, pbsMsg, NULL ) ;
                break ;
            }
            case M6Console_TS_SetRetryCount : {
                vPackAndSendConsoleCommand( pCI, CGI_ModeCommand, MCC_SetRetryCount, pbsMsg, pSetRetryCountCommand() ) ;
                break ;
            }
            case M6Console_TS_GetRetryCount : {
                if ( bPackAndSendConsoleCommand( pCI, CGI_ModeCommand, MCC_GetRetryCount, pbsMsg, pGetRetryCountCommand() ) ) {
                }
                break ;
            }
            case M6Console_TS_SetSeenCount : {
                vPackAndSendConsoleCommand( pCI, CGI_ModeCommand, MCC_SetSeenCount, pbsMsg, pSetSeenCountCommand() ) ;
                break ;
            }
            case M6Console_TS_GetSeenCount : {
                vPackAndSendConsoleCommand( pCI, CGI_ModeCommand, MCC_GetSeenCount, pbsMsg, pGetSeenCountCommand() ) ;
                break ;
            }
            //case M6Console_TS_SetSeGoWriteData : {
            //    
            //    break ;
            //}
            //case M6Console_TS_GetSeGoWriteData : {
            //    break ;
            //}
            //case M6Console_TS_AllegroWritePage10wGenAck : {
            //    break ;
            //}             
            /*
             * Tag Transaction Configuration Group
             */
            case M6Console_TC_SetTdmParameters : {
                vPackAndSendConsoleCommand( pCI, CGI_TagTransactionConfiguration, TCC_SetTdmParameters, pbsMsg, pSetTdmParametersCommand() ) ;
                break ;
            }
            case M6Console_TC_GetTdmParameters : {
                vPackAndSendConsoleCommand( pCI, CGI_TagTransactionConfiguration, TCC_GetTdmParameters, pbsMsg, NULL ) ;
                break ;
            }
            case M6Console_TC_SetAsynchronousResponseAppendData : {
                vPackAndSendConsoleCommand( pCI, CGI_TagTransactionConfiguration, TCC_SetAsynchronousResponseAppendData, pbsMsg, pSetAsynchronousResponseAppendData() ) ;
                break ;
            }
            case M6Console_TC_GetAsynchronousResponseAppendData : {
                vPackAndSendConsoleCommand( pCI, CGI_TagTransactionConfiguration, TCC_GetAsynchronousResponseAppendData, pbsMsg, pGetAsynchronousResponseAppendData() ) ;
                break ;
            }
            case M6Console_TC_GetTagInterfaceStatus : {
                vPackAndSendConsoleCommand( pCI, CGI_TagTransactionConfiguration, TCC_GetTagInterfaceStatus, pbsMsg, NULL ) ;
                break ;
            }
            case M6Console_TC_SetDutyCycle : {
                vPackAndSendConsoleCommand( pCI, CGI_TagTransactionConfiguration, TCC_SetDutyCycle, pbsMsg, pSetDutyCycleCommand() ) ;
                break ;
            }
            /*
             * RF Transceiver Group
             */
            case M6Console_RF_SetTransmitAttenuation : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_SetTransmitAttenuation, pbsMsg, pSetTransmitAttenuationCommand() ) ;
                break ;
            }
            case M6Console_RF_GetTransmitAttenuation : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_GetTransmitAttenuation, pbsMsg, pGetTransmitAttenuationCommand() ) ;
                break ;
            }
            case M6Console_RF_SetReceiveAttenuation : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_SetReceiveAttenuation, pbsMsg, pSetReceiveAttenuationCommand() ) ;
                break ;
            }
            case M6Console_RF_GetReceiveAttenuation : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_GetReceiveAttenuation, pbsMsg, pGetReceiveAttenuationCommand() ) ;
                break ;
            }
            case M6Console_RF_SetRangeAdjust : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_SetRangeAdjust, pbsMsg, pSetRangeAdjustCommand() ) ;
                break ;
            }
            case M6Console_RF_GetRangeAdjust : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_GetRangeAdjust, pbsMsg, pGetRangeAdjustCommand() ) ;
                break ;
            }
            //case M6Console_RF_SetProtocolParameters : {
            //    // Not currently implemented by MPI6000.
            //    break ; 
            //}
            case M6Console_RF_GetProtocolParameters : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_GetProtocolParameters, pbsMsg, pGetProtocolParametersCommand() ) ;
                break ; 
            }
            case M6Console_RF_SetFrequency : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_SetFrequency, pbsMsg, pSetFrequencyCommand() ) ;
                break ;
            }
            case M6Console_RF_GetFrequency : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_GetFrequency, pbsMsg, pGetFrequencyCommand() ) ;
                break ;
            }
            case M6Console_RF_GetFirmwareId : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_GetFirmwareId, pbsMsg, pGetFirmwareIdCommand() ) ;
                break ;
            }
            case M6Console_RF_GetRfTransceiverStatus : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_GetStatus, pbsMsg, pGetRfTransceiverStatusCommand() ) ;
                break ;
            }
            case M6Console_RF_ThirteenMHzControl : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_ThirteenMHzReferenceClockControl, pbsMsg, p13MHzReferenceClockCommand() ) ;
                break ;
            }
            case M6Console_RF_ReferenceSynchronization : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_ReferenceSynchronization, pbsMsg, pReferenceSynchronizationCommand() ) ;
                break ;
            }
            case M6Console_RF_RfTransceiverReset : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_Reset, pbsMsg, pResetRfTransceiverCommand() ) ;
                break ;
            }
            case M6Console_RF_SetRfAttenuation : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_SetRfAttenuation, pbsMsg, pSetRfAttenuationCommand() ) ;
                break ;
            }
            case M6Console_RF_GetRfAttenuation : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_GetRfAttenuation, pbsMsg, NULL ) ;            
                break ;
            }
            case M6Console_RF_SetDataDetect : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_SetDataDetect, pbsMsg, pSetDataDetectCommand() ) ;
                break ;
            }
            case M6Console_RF_GetDataDetect : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_GetDataDetect, pbsMsg, pGetDataDetectCommand() ) ;
                break ;
            }
            case M6Console_RF_SetLineLoss : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_SetLineLoss, pbsMsg, pSetLineLossCommand() ) ;
                break ;
            }
            case M6Console_RF_GetLineLoss : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_GetLineLoss, pbsMsg, NULL ) ;
                break ;
            }
            case M6Console_RF_SetUplinkSourceControl : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_SetUplinkSourceControl, pbsMsg, pSetUplinkSourceControlCommand() ) ;
                break ;
            }
            case M6Console_RF_GetUplinkSourceControl : {
                vPackAndSendConsoleCommand( pCI, CGI_RfTransceiver, RTC_GetUplinkSourceControl, pbsMsg, NULL ) ;
                break ;
            }
            /*
             * Diagnostic Interface Group
             */
            case M6Console_DI_GetDiagnosticStatus : {
                vPackAndSendConsoleCommand( pCI, CGI_Diagnostic, DIC_GetDiagnosticStatus, pbsMsg, NULL ) ;
                break ;
            }
            case M6Console_DI_GetDiagnosticInterfaceStatus : {
                vPackAndSendConsoleCommand( pCI, CGI_Diagnostic, DIC_GetDiagnosticInterfaceStatus, pbsMsg, NULL ) ;
                break ;
            }
            case M6Console_DI_GetErrorLog : {
                vPackAndSendConsoleCommand( pCI, CGI_Diagnostic, DIC_GetErrorLog, pbsMsg, pGetErrorLogCommand() ) ;
                break ;
            }
            case M6Console_DI_GetNumberOfErrorLogs : {
                vPackAndSendConsoleCommand( pCI, CGI_Diagnostic, DIC_GetNumberOfErrorLogs, pbsMsg, NULL ) ;
                break ;
            }
            case M6Console_DI_ClearErrorLogs : {
                vPackAndSendConsoleCommand( pCI, CGI_Diagnostic, DIC_ClearErrorLogs, pbsMsg, pClearErrorLogsCommand() ) ;
                break ;
            }
            case M6Console_DI_GetLCICommunicationStatistics : {
                vPackAndSendConsoleCommand( pCI, CGI_Diagnostic, DIC_GetLCICommunicationStatistics, pbsMsg, NULL ) ;
                break ;
            }
            case M6Console_DI_GetUdpIpCoreCommunicationStatistics : {
                vPackAndSendConsoleCommand( pCI, CGI_Diagnostic, DIC_GetUdpIpCoreCommunicationStatistics, pbsMsg, NULL ) ;
                break ;
            }
            /*
             * Driver Control
             */
            case M6Console_ResetDatalink : {
                vMpi6000DatalinkReset( pCI ) ;
                break ;
            }
            case M6Console_VerifyConnection : {
                vSendVerifyResponse( pCI ) ;
                break ;
            }
            case M6Console_GetDebuggingOptions : {
                vSendDebuggingOptionsToConsoleClients( pCI ) ;
                break ;
            }
            case M6Console_SetDebuggingOptions : {
                DebuggingOptions *pOpts  ;
                pOpts = (DebuggingOptions*) pucBsGetByteArray( pbsMsg ) ;
                
                vSetDebugOption( "Log Activity",                        &pCI->bLogActivity,                     pOpts->bLogActivity ) ;
                
                vSetDebugOption( "Log MPI6000 Message Activity",        &pCI->bLogMPI6000MessageActivity,       pOpts->bLogMPI6000MessageActivity ) ;
                vSetDebugOption( "Log MPI6000 Message Detail",          &pCI->bLogMPI6000MessageDetail,         pOpts->bLogMPI6000MessageDetail ) ;
                vSetDebugOption( "Log MPI6000 Message Binary",          &pCI->bLogMPI6000MessageBinary,         pOpts->bLogMPI6000MessageBinary ) ;
                
                vSetDebugOption( "Log Sequence Number Activity",        &pCI->bLogSequenceNumberActivity,       pOpts->bLogSequenceNumberActivity ) ;
                vSetDebugOption( "Log Command Event Activity",          &pCI->bLogCommandEventActivity,         pOpts->bLogCommandEventActivity ) ;
                
                vSetDebugOption( "Log Client Message Activity",         &pCI->bLogClientMessageActivity,        pOpts->bLogClientMessageActivity ) ;
                vSetDebugOption( "Log Client Message Detail",           &pCI->bLogClientMessageDetail,          pOpts->bLogClientMessageDetail ) ;
                vSetDebugOption( "Log Client Message Binary",           &pCI->bLogClientMessageBinary,          pOpts->bLogClientMessageBinary ) ;
                
                vSetDebugOption( "Log Console Message Activity",        &pCI->bLogConsoleMessageActivity,       pOpts->bLogConsoleMessageActivity ) ;
                vSetDebugOption( "Log Console Message Detail",          &pCI->bLogConsoleMessageDetail,         pOpts->bLogConsoleMessageDetail ) ;
                vSetDebugOption( "Log Console Message Binary",          &pCI->bLogConsoleMessageBinary,         pOpts->bLogConsoleMessageBinary ) ;
                
                vSetDebugOption( "Log Connection Verification Activity",&pCI->bLogConectionVerificationActivity,pOpts->bLogConnectionVerificationActivity ) ;
                break ;
            }
            case M6Console_ClientRequest : {
                ByteString bsClientMessage ;
                vBsSubString( &bsClientMessage, pbsMsg ) ;
                vProcessClientMessage( pCI, &bsClientMessage ) ;
                break ;
                
            }
            case M6Console_SetDebugOptionsToDefault : {
                CS_LPRINTF( "Reseting logging options to configured settings.\n" ) ;
                vSetLoggingOptionsToConfiguredSettings( pCI ) ;
                break ;
            }
            case M6Console_EditConfigurationItem : {
                EditConfigurationCommand *pMsg = (EditConfigurationCommand*) pucBsIndex( pbsMsg ) ;
                pMsg->sEditCommand[ sizeof pMsg->sEditCommand ] = 0 ;   // Just in case there is no terminator.
                CS_LPRINTF( "Received configuration edit command: \"%s\".\n", pMsg->sEditCommand ) ;
                {
                    RETCODE rStatus ;
                    SB_T *pSB = (SB_T*) pCI->pvHostContext ;
                    CS_CONFIG_KEYWORD_INFO *pCfgTable = pSB->pCfgTable ;
                    PARSED_STRING *pStr = (PARSED_STRING*) pvCsAllocateOrDie( sizeof *pStr ) ;
                    vCsExtendedParse( pStr, pMsg->sEditCommand, " \t", "\"" ) ;
                    vCsResetDuplicateKeywordFlags( pSB, pCfgTable ) ;
                    rStatus = rCsConfigureDataItem( pSB, pCfgTable, pStr ) ;
                    if ( CS_SUCCESS( rStatus ) ) {
                        CS_LPRINTF( "%s executed successfully, Status = %u, Reason = %u.\n", pMsg->sEditCommand, STATUS( rStatus ), REASON( rStatus ) ) ;
                    }
                    else {
                        CS_LPRINTF( "Error processing configuration command \"%s\".\n", pMsg->sEditCommand ) ;
                    }
                    vCsFreeOrNot( pStr ) ;
                }
                break ;
            }
            case M6Console_DisplayHardwareState : {
                vDisplayFaults( pCI->pFaultManager ) ;
                break ;
            }
            case M6Console_GenericTest : {
                break ;
            }
            case M6Console_RequestDriverState : {
                vSummarizeDriverState( pCI ) ;
                break ;
            }
            case M6Console_RequestConfiguration : {
                vSendConfiguration( pCI ) ;
                break ;
            }
            case M6Console_RequestDeviceStatus : {
                vSendDeviceStatus( pCI ) ;
                break ;
            }
            case M6Console_SendGenericGroupCommand : {
                ByteString bsParameterData ;
                CommandGroupId eId = ucBsGetNextByte( pbsMsg ) ;
                UWORD uwCommandCode = uwBsGetNextInt16( pbsMsg ) ;
                /*UCHAR ucDataLength = */ ucBsGetNextByte( pbsMsg ) ;
                vBsSubString( &bsParameterData, pbsMsg ) ;
                vQueueCommandRequest( pCI, eId, uwCommandCode, &bsParameterData ) ;
                break ;
            }
            case M6Console_EnableListenOnlyMode : {
                break ;
            }
            case M6Console_DisableListenOnlyMode : {
                break ;
            }
            case M6Console_ClientResponse : {
                ByteString bsSubString ;
                vBsSubString( &bsSubString, pbsMsg ) ;
                vSendClientByteString( pCI, &bsSubString ) ;
                break ;
            }
            case M6Console_EnableClientMessageMonitor : {
                pCI->pActiveConsole->bMonitorClientMessages = TRUE ;
                break ;
            }
            case M6Console_DisableClientMessageMonitor : {
                pCI->pActiveConsole->bMonitorClientMessages = FALSE ;
                break ;
            }
            case M6Console_GetDebuggingOptionsUnlessFirst : {
                if ( ucListSize( pCI->pConsoles ) > 1 ) {
                    vSendDebuggingOptionsToConsoleClients( pCI ) ;
                } 
                break ;
            }
            case M6Console_EnableIoAudit : {
                pCI->bDeviceAuditingEnabled = TRUE ;
                pCI->pActiveConsole->bAuditDeviceIo = TRUE ;
                CS_LPRINTF( "Device I/O auditing has been enabled.\n" ) ;
                break ;
            }
            case M6Console_DisableIoAudit : {
                if ( pCI->pActiveConsole->bAuditDeviceIo ) {
                    pCI->pActiveConsole->bAuditDeviceIo = FALSE ;
                    vFlushAuditBuffer( pCI ) ;
                    CS_LPRINTF( "Device I/O Auditing has been disabled.\n" ) ;
                    {
                        Console_SB * pConsole ;
                        BOOLEAN bAuditingActive = FALSE ;
                        vResetListIterator( pCI->pConsoles ) ;
                        while ( ( pConsole = (Console_SB*)pvIterateList( pCI->pConsoles ) ) != NULL ) {
                            if ( pConsole->bAuditDeviceIo ) {
                                bAuditingActive = TRUE ;
                                break ;
                            }
                        }
                        pCI->bDeviceAuditingEnabled = bAuditingActive ;
                    }
                }
                break ;
            }
            case M6Console_ResetStatistics : {
                CommandGroupInterface *pCGI ;
                vResetListIterator( pCI->pCommandGroupList ) ;
                while ( bIterateList( pCI->pCommandGroupList, (void**) &pCGI ) ) {
                    vResetCommandGroupStatistics( pCGI ) ;
                }
                vZeroStatistics( pCI ) ;
                break ;
            }
            case M6Console_EnableClientAudit : {
                pCI->bClientAuditingEnabled = TRUE ;
                pCI->pActiveConsole->bAuditClientIo = TRUE ;
                CS_LPRINTF( "Client I/O auditing has been enabled.\n" ) ;
                break ;
            }
            case M6Console_DisableClientAudit : {
                if ( pCI->pActiveConsole->bAuditClientIo ) {
                    pCI->pActiveConsole->bAuditClientIo = FALSE ;
                    //vFlushAuditBuffer( pCI ) ;
                    CS_LPRINTF( "Client I/O Auditing has been disabled.\n" ) ;
                    {
                        Console_SB * pConsole ;
                        BOOLEAN bAuditingActive = FALSE ;
                        vResetListIterator( pCI->pConsoles ) ;
                        while ( ( pConsole = (Console_SB*)pvIterateList( pCI->pConsoles ) ) != NULL ) {
                            if ( pConsole->bAuditClientIo ) {
                                bAuditingActive = TRUE ;
                                break ;
                            }
                        }
                        pCI->bClientAuditingEnabled = bAuditingActive ;
                    }
                }
                break ;
            }
            case M6Console_SystemCommand : {
                CHAR *sCommand = (CHAR *) pucBsIndex( pbsMsg ) ;
                system( sCommand ) ;
                break ;
            }
            case M6Console_EnableMuteMode : {
                if ( !pCI->bMuteMode ) {
                    pCI->bMuteMode = TRUE ;
                    CS_LPRINTF( "Mute mode has been enabled.\n" ) ;
                }
                break ;
            }
            case M6Console_DisableMuteMode : {
                if ( pCI->bMuteMode ) {
                    pCI->bMuteMode = FALSE ;
                    CS_LPRINTF( "Mute mode has been disabled.\n" ) ;
                }
                break ;
            }
            case M6Console_EnableDeafMode : {
                if ( !pCI->bDeafMode ) {
                    pCI->bDeafMode = TRUE ;
                    CS_LPRINTF( "Deaf mode has been enabled.\n" ) ;
                }
                break ;
            }
            case M6Console_DisableDeafMode : {
                if ( pCI->bDeafMode ) {
                    pCI->bDeafMode = FALSE ;
                    CS_LPRINTF( "Deaf mode has been disabled.\n" ) ;
                }
                break ;
            }
            case M6Console_DiagnosticPortCommand : {
                CHAR *sCommand = (CHAR *) pucBsIndex( pbsMsg ) ;
                vSendDiagPortCommand( pCI, sCommand ) ;
                break ;
            }
            default : {
                CS_LPRINTF( "Unimplemented console command: %s.\n", sConsoleCommand( pCI->pMemory, uwTxId ) ) ;
                break ;
            }
        }
    }
}
