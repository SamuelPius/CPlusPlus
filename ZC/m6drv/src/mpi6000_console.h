#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_console.h - MPI6000 driver console definitions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for functions implemented by the
*   driver console port.
*
*+  Revision History:
*       16-Mar-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_console
#define _mpi6000_console

#define M6Console_SI_SystemIdentify                             0

#define M6Console_SI_SetTimeAndDate                             3
#define M6Console_SI_GetTimeAndDate                             4

#define M6Console_SI_ResetReader                                6
#define M6Console_SI_GetStoredTagResponseMessage                7
#define M6Console_SI_GetNumberOfStoredTagResponseMessages       8
#define M6Console_SI_DeleteStoredTagResponseMessages            9
#define M6Console_SI_GetSystemStartupStatus                     10
#define M6Console_SI_GetLaneControllerInterfaceStatus           11
#define M6Console_SI_GetSystemInterfaceStatus                   12
#define M6Console_SI_GetDigBrdHdwrRemoteInventory               13
#define M6Console_SI_GetDigBrdCpuBootFmwrRemoteInventory        14
#define M6Console_SI_GetDigBrdCpuApplFmwrRemoteInventory        15
#define M6Console_SI_GetDigBrdFpgaUdpIpCoreFmwrRemoteInventory  16
#define M6Console_SI_SetIPAddressAndPortNumber                  17
#define M6Console_SI_GetIPAddressAndPortNumber                  18
#define M6Console_SI_SetIPAddress                               19
#define M6Console_SI_GetIPAddress                               20
#define M6Console_SI_GetUdpPortNumber                           21
#define M6Console_SI_SetBufferedTagTransactionMode              22
#define M6Console_SI_GetBufferedTagTransactionMode              23
#define M6Console_SI_SetDataAcknowledgeTimeoutPeriod            24
#define M6Console_SI_GetDataAcknowledgeTimeoutPeriod            25
#define M6Console_SI_GetFirmwareVersionNumbers                  26
#define M6Console_SI_SetSwitchBufferedTransactionMode           27
#define M6Console_SI_EraseEntireTransactionBufferSpace          28
#define M6Console_SI_GetSystemSerialNumber                      29

#define M6Console_MC_SetMode                                    30
#define M6Console_MC_GetMode                                    31

#define M6Console_TS_SetRetryCount                              58
#define M6Console_TS_GetRetryCount                              59
#define M6Console_TS_SetSeenCount                               60
#define M6Console_TS_GetSeenCount                               61
#define M6Console_TS_SetSeGoWriteData                           62
#define M6Console_TS_GetSeGoWriteData                           63
#define M6Console_TS_AllegroWritePage10wGenAck                  64

#define M6Console_TC_SetTdmParameters                           40
#define M6Console_TC_GetTdmParameters                           41
#define M6Console_TC_SetAsynchronousResponseAppendData          42
#define M6Console_TC_GetAsynchronousResponseAppendData          43
#define M6Console_TC_SetTransactionConfiguration                44
#define M6Console_TC_GetTransactionConfiguration                45
#define M6Console_TC_SetTransactionStateMachine                 46
#define M6Console_TC_GetTransactionStateMachine                 47
#define M6Console_TC_GetTxBuffer                                48
#define M6Console_TC_SetEnDecCommandMode                        49
#define M6Console_TC_GetEnDecCommandMode                        50
#define M6Console_TC_GetTagInterfaceStatus                      51
#define M6Console_TC_SetDutyCycle                               52

#define M6Console_RF_SetTransmitAttenuation                     1300
#define M6Console_RF_GetTransmitAttenuation                     1301
#define M6Console_RF_SetReceiveAttenuation                      1302
#define M6Console_RF_GetReceiveAttenuation                      1303
#define M6Console_RF_SetRangeAdjust                             1304
#define M6Console_RF_GetRangeAdjust                             1305
#define M6Console_RF_SetProtocolParameters                      1306
#define M6Console_RF_GetProtocolParameters                      1307
#define M6Console_RF_SetFrequency                               1308
#define M6Console_RF_GetFrequency                               1309
#define M6Console_RF_GetFirmwareId                              1310
#define M6Console_RF_GetRfTransceiverStatus                     1311
#define M6Console_RF_ThirteenMHzControl                         1312
#define M6Console_RF_ReferenceSynchronization                   1313
#define M6Console_RF_RfTransceiverReset                         1314

#define M6Console_RF_SetRfAttenuation                           1315
#define M6Console_RF_GetRfAttenuation                           1316
#define M6Console_RF_SetDataDetect                              1317
#define M6Console_RF_GetDataDetect                              1318
#define M6Console_RF_SetLineLoss                                1319
#define M6Console_RF_GetLineLoss                                1320
#define M6Console_RF_SetUplinkSourceControl                     1321
#define M6Console_RF_GetUplinkSourceControl                     1322

#define M6Console_DI_GetDiagnosticStatus                        80
#define M6Console_DI_GetDiagnosticInterfaceStatus               81
#define M6Console_DI_GetErrorLog                                82
#define M6Console_DI_GetNumberOfErrorLogs                       83
#define M6Console_DI_ClearErrorLogs                             84
#define M6Console_DI_GetLCICommunicationStatistics              85
#define M6Console_DI_GetUdpIpCoreCommunicationStatistics        86


/*
 * Console Commands
 */
#define M6Console_ResetDatalink                                 100
#define M6Console_VerifyConnection                              101
#define M6Console_GetDebuggingOptions                           102
#define M6Console_SetDebuggingOptions                           103
#define M6Console_ClientRequest                                 104
#define M6Console_SetDebugOptionsToDefault                      105
#define M6Console_EditConfigurationItem                         106

#define M6Console_DisplayHardwareState                          111
#define M6Console_GenericTest                                   112
#define M6Console_RequestDriverState                            113
#define M6Console_RequestConfiguration                          114
#define M6Console_RequestDeviceStatus                           115
#define M6Console_SendGenericGroupCommand                       116
#define M6Console_EnableListenOnlyMode                          117
#define M6Console_DisableListenOnlyMode                         118
#define M6Console_ClientResponse                                119
#define M6Console_EnableClientMessageMonitor                    120
#define M6Console_DisableClientMessageMonitor                   121
#define M6Console_GetDebuggingOptionsUnlessFirst                122
#define M6Console_EnableIoAudit                                 123
#define M6Console_DisableIoAudit                                124
#define M6Console_ResetStatistics                               125
#define M6Console_EnableClientAudit                             126
#define M6Console_DisableClientAudit                            127
#define M6Console_SystemCommand                                 128
#define M6Console_EnableMuteMode                                131
#define M6Console_DisableMuteMode                               132
#define M6Console_EnableDeafMode                                133
#define M6Console_DisableDeafMode                               134
#define M6Console_DiagnosticPortCommand                         135

/*
 * Console Responses
 */
#define M6Console_VerifyConnectionResponse                      201
#define M6Console_DebuggingOptions                              202
#define M6Console_MonitorClientRequest                          203
#define M6Console_MonitorClientResponse                         204
#define M6Console_MonitorIoResponse                             205
#define M6Console_DriverStateResponse                           206
#define M6Console_ConfigurationStream                           207
#define M6Console_DeviceStatusStream                            208
#define M6Console_DeviceAuditStream                             209
#define M6Console_ClientAuditStream                             210

typedef struct {
    UWORD       uwTxId ;
    BOOLEAN     bLogActivity ;
    
    BOOLEAN     bLogMPI6000MessageActivity ;
    BOOLEAN     bLogMPI6000MessageDetail ;
    BOOLEAN     bLogMPI6000MessageBinary ;
    
    BOOLEAN     bLogSequenceNumberActivity ;
    BOOLEAN     bLogCommandEventActivity ;
    
    BOOLEAN     bLogClientMessageActivity ;
    BOOLEAN     bLogClientMessageDetail ;
    BOOLEAN     bLogClientMessageBinary ;
    
    BOOLEAN     bMonitorClientMessageActivity ;
    
    BOOLEAN     bLogConsoleMessageActivity ;
    BOOLEAN     bLogConsoleMessageDetail ;
    BOOLEAN     bLogConsoleMessageBinary ;
    
    BOOLEAN     bLogConnectionVerificationActivity ;

    BOOLEAN     bLogSystemInterfaceActivity ;
    BOOLEAN     bLogDownloadableActivity ;
    BOOLEAN     bLogRfTransceiverActivity ;
    BOOLEAN     bLogTagTransactionActivity ;
    BOOLEAN     bLogTagConfigurationActivity ;
    BOOLEAN     bLogDiagnosticActivity ;
} DebuggingOptions ;

typedef struct {
    CHAR        sEditCommand[ 120 ] ;
} EditConfigurationCommand ;

typedef struct {
    UWORD       uwTxId ;
    UCHAR       ucGroupId ;
    UWORD       uwCommandCode ;
    UCHAR       ucDataLength ;
    UCHAR       ucData[ 64 ] ;
} GenericGroupCommand ;

typedef struct {
    ULONGWORD               ulReportTime ;
    UCHAR                   ucOpState ;
    UCHAR                   ucInMsgSeqNum ;
    UCHAR                   ucOutMsgSeqNum ;
    UCHAR                   ucSyncState ;
    UCHAR                   ucBufferPoolSize ;

    ULONGWORD               ulStatisticsResetTime ;
    ULONGWORD               ulTotalMsgsReceived ;
    ULONGWORD               ulTotalMsgsSent ;
    UWORD                   uwTotalMsgSeqNumberResyncs ;

    UCHAR                   ucResetCount ;
    ULONGWORD               ulResetTime ;
    ULONGWORD               ulInitializationCount ;
    
    ULONGWORD               ulDigBrdCpuBootFirmwareVersion ;
    ULONGWORD               ulDigBrdApplicationFirmwareVersion ;
    ULONGWORD               ulDigBrdFPGA1FirmwareVersion ;
    ULONGWORD               ulDaughterBrdFPGA2FirmwareVersion ;
    ULONGWORD               ulRfTransceiverFPGAFirmwareVersion ;
} InterfaceSummary ;

typedef struct {
    UCHAR                   ucCommandGroupId ;
    UCHAR                   ucCommandState ;
    UCHAR                   ucInCmdSeqNum ;
    UCHAR                   ucOutCmdSeqNum ;
    UCHAR                   ucSyncState ;
    UCHAR                   ucWriteQueueSize ;
    BOOLEAN                 bFlowControlEnabled ;
    UCHAR                   ucAckTimeouts ;
    UCHAR                   ucCommandTimeouts ;
} CommandGroupSummary ;

typedef struct {
    UCHAR                   ucRequestedMode ;
    UCHAR                   ucCurrentMode ;
    
    BOOLEAN                 bFirmwareDownloadInProgress ;
    ULONGWORD               ulCurrentSRecord ;

    UWORD                   uwDeviceId ;
    ULONGWORD               ulTimeOfLastChange ;
    UCHAR                   ucReportedStatus ;
    UCHAR                   ucReportedState ;
    UCHAR                   ucReportedReason ;
    
    ULONGWORD               ulClientMessagesReceived ;
    ULONGWORD               ulClientMessagesSent ;

    UCHAR                   ucRequestedBufferedTransactionMode ;
    UCHAR                   ucBufferedTransactionMode ;
    ULONGWORD               ulBufferedTransactions ;
    ULONGWORD               ulMostRecentUnbufferedTransaction ;   
    
    BOOLEAN                 bConfigurationChangesPending ;
    BOOLEAN                 bReaderStateIsKnown ;
} ClientSummary ;

typedef struct {
    UWORD                   uwTxId ;
    InterfaceSummary        InterfaceState ;
    ClientSummary           ClientState ;    
    CommandGroupSummary     GroupStates[ 6 ] ;
    CommandGroupStats       GroupStats[ 6 ] ;
} DriverState ;


Console* pCreateConsole(
    CommandInterface    *pCI
) ;

void vProcessConsoleMessage(
    void            *pvCI,
    CSOBJECT        csoConsole,
    ByteString      *pbsMsg
) ;

void vMonitorClientMessage(
    CommandInterface    *pCI,
    BOOLEAN             bCommand,
    ByteString          *pbsMsg
) ;

typedef BOOLEAN (*bGetNextRecordFunc)(
    void            *pvContext,
    CHAR            **psData,
    UWORD           *puwLength
) ;

typedef BS_BITSTREAM_INFO *(*GetBitStreamDescriptorFunc)(void) ;

void vSendDialogAuditRecord(
    void                *pvContext,
    UCHAR               ucSourceId,
    ByteString          *pbsData
) ;

void vSendConsoleMessage(
    CommandInterface    *pCI,
    Console_SB          *pConsoleSB,
    UWORD               uwTxId,
    void                *pvData,
    size_t              stLength,
    BS_BITSTREAM_INFO   *pBitStreamInfo
) ;

void vSendConsoleResponse(
    CommandInterface    *pCI,
    UWORD               uwTxId,
    void                *pvData,
    size_t              stLength,
    BS_BITSTREAM_INFO   *pBitStreamInfo
) ;

#endif
