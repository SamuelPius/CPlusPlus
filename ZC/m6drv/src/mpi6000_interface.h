#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_interface.h - MPI6000 external definitions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for symbols exported by the
*   mpi6000_interface.c module.
*
*+  Revision History:
*       12-Oct-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_interface
#define _mpi6000_interface

#include "csapi.h"

#include "mpi6000_bytestrings.h"
#include "mpi6000_bitstreams.h"
#include "mpi6000_queues.h"
#include "mpi6000_lists.h"
#include "mpi6000_timers.h"

#include "mpi6000_ITransport.h"

#include "mpi6000_hostinterface.h"
#include "mpi6000_msgs.h"

#include "mpi6000_faults.h"

#include "mpi6000_host.h"
#include "mpi6000_client.h"


#define MPI6000_MAX_MSG_SIZE                80
#define MODE_UNSPECIFIED                    255


typedef enum {
    CommandEvent_Idle,
    CommandEvent_CommandQueued,
    CommandEvent_CommandReadyToSend,
    CommandEvent_ReadyToStartCommand,
    CommandEvent_ReadyToRestartCommand,
    CommandEvent_ReadyToSendCommand,
    CommandEvent_AckReceived,
    CommandEvent_CommandCompleted,
    CommandEvent_CommandAborted,
    CommandEvent_CommandError,
    CommandEvent_ReadyToDequeueCommand,
    CommandEvent_AckTimeout,
    CommandEvent_CommandTimeout,
    CommandEvent_Xoff,
    CommandEvent_Xon,
    CommandEvent_PauseCompleted
} CommandEvent ;
 
typedef enum {
    CommandState_Idle,
    CommandState_WaitingForTransmit,
    CommandState_WaitingForAck,
    CommandState_WaitingForCompletion,
    CommandState_Completed,
    CommandState_Timeout
} CommandState ;

typedef enum {
    SyncOff,
    OutOfSync,
    ResyncRequested,
    InSync
} SyncState ;

typedef enum {
    OpState_Initializing,
    OpState_AwaitingCommunication,
    OpState_Purging,
    OpState_AwaitingSetIpAddressCommandCompletion,
    OpState_AwaitingSetIpAddressCommandCompletion2,
    OpState_AwaitingActiveModeStatus,
    OpState_AwaitingSystemStartupStatus,
    OpState_AwaitingDiagnosticStatus,
    OpState_AwaitingReaderIdle,
    OpState_AwaitingRfTransceiverStatus,
    OpState_AwaitingTagConfigurationStatus,
    OpState_AwaitingModeCommandsCompletion,
    OpState_AwaitingRfControlStatus,
    OpState_AwaitingModeCommandStatus,
    OpState_AwaitingModeChange,
    OpState_RequestingFirmwareDownload,
    OpState_RebootingForFirmwareDownload,
    OpState_DownloadingFirmware,
    OpState_Ready,
    OpState_Reading,
    OpState_Error,
    OpState_AwaitingRfSettings,
    OpState_AwaitingTagConfigurationSettings,
    OpState_AwaitingModeCommandSettings
} OpState ;

typedef enum {
    OpEvent_None,
    OpEvent_CommunicationFailure,
    OpEvent_CommResponseReceived,
    OpEvent_CommResponseTimeout,
    OpEvent_Reset,
    OpEvent_InitializationComplete,
    OpEvent_DataPurged,
    OpEvent_PurgeComplete,
    OpEvent_SetIpAddressCommandCompleted,
    OpEvent_LcInterfaceStatusReported,
    OpEvent_SystemInterfaceStatusReported,
    OpEvent_SystemStartupStatusReported,
    OpEvent_ReaderInitializationCompleted,
    OpEvent_ReaderConfigurationStarting,
    OpEvent_RfTransceiverStatusReported,
    OpEvent_TagConfigurationStatusReported,
    OpEvent_ModeCommandsCompleted,
    OpEvent_RfControlStatusReported,
    OpEvent_ModeCommandStatusReported,
    OpEvent_ActiveModeStatusReported,
    OpEvent_DiagnosticStatusReported,
    OpEvent_FirmwareDownloadPollTimeout,
    OpEvent_FirmwareDownloadStarting,
    OpEvent_FirmwareDownloadError,
    OpEvent_Timeout,
    OpEvent_Error,
    OpEvent_ReaderConfigurationCompleted,
    OpEvent_ConfigurationVerified,
    OpEvent_ReaderStarted,
    OpEvent_StartingReaderInterrogation,
    OpEvent_RfSettingsReported,
    OpEvent_TagConfigurationSettingsReported,
    OpEvent_ModeCommandSettingsReported,
    OpEvent_ReaderInterrogationCompleted,
} OpEvent ;

typedef enum {
    Unknown_Firmware,
    Application_Firmware,
    FPGA_Firmware
} FirmwareType ;

typedef enum {
    DownloadState_InActive,
    DownloadState_Requested,
    DownloadState_AwaitingComms,
    DownloadState_InProgress,
    DownloadState_Rebooting,
    DownloadState_Completed
} FirmwareDownloadState ;

typedef enum {
    ErrorLogFetch_Idle,
    ErrorLogFetch_GettingCount,
    ErrorLogFetch_Active,
    ErrorLogFetch_VerifyCount
} ErrorLogFetchState ;

typedef struct {
    ULONGWORD               ulTotalReceivedMessages ;
    ULONGWORD               ulTotalTransmittedMessages ;
    
    ULONGWORD               ulTotalExecutedCommands ;
    ULONGWORD               ulTotalUnsolicitedResponses ;
    
    UWORD                   uwTotalAckTimeouts ;
    UWORD                   uwTotalCommandTimeouts ;
    UWORD                   uwTotalCommandFailures ;
    UWORD                   uwTotalCommandSequenceNumberResyncs ;
    UWORD                   uwTotalRetransmits ;
} CommandGroupStats ;

typedef struct {
    CSOBJECT                csoConsole ;
    BOOLEAN                 bMonitorClientMessages ;
    BOOLEAN                 bAuditDeviceIo ;
    BOOLEAN                 bAuditClientIo ;
} Console_SB ;

typedef struct {
    UCHAR unused ;
} Console ;

typedef struct {
    BOOLEAN                 bIsClientRequest ;
    BOOLEAN                 bIsConsoleRequest ;
    BOOLEAN                 bDoNotWaitForCompletion ;
} CommandInfo ;

typedef struct {
    ByteString              *pCommandMessage ;
    CommandInfo             Info ;
} CommandQueueEntry ;

typedef struct {
    void                    *pvHostContext ;                    /* Context pointer passed back to host support functions */
    MPI6000_CFG             *pCfg ;                             /* Structure containing configuration parameters */

    ITransport              *pITransport ;                      /* -> to reader data transport layer */

    OpState                 eOpState ;
    OpEvent                 eTimeoutOpEvent ;                   /* Event to declare upon timeout */
    UCHAR                   ucInMsgSeqNum ;
    UCHAR                   ucOutMsgSeqNum ;
    SyncState               eSyncState ;                        /* Sync State of message sequence numbers */
    CommandInfo             CurrentCommand ;
    ObjectQueue             *pSerializationQueue ;
    BOOLEAN                 bDeafMode ;
    BOOLEAN                 bMuteMode ;
    UCHAR                   ucMessageIgnoreCount ;              /* Used to test the readers retransmit logic */
    UCHAR                   ucAckSuppressCount ;                /* Used to test the readers retransmit logic */

    ULONGWORD               ulStatisticsResetTime ;
    ULONGWORD               ulTotalMsgsReceived ;
    ULONGWORD               ulTotalMsgsSent ;
    UWORD                   uwTotalMsgSeqNumberResyncs ;

    ObjectList              *pCommandGroupList ;                /* List of Command Group handler pointers */
    ObjectQueue             *pBufferPool ;                      /* List of free write buffers */

    MultiTimer              *pMultiTimer ;                      /* Shared timer multiplexor */

    ByteString              *pbsOutputMsg ;                     /* buffer used by SendMessage() */
    ByteString              *pbsLogTemp ;                       /* buffer used by LogMessage() */
    ByteString              *pbsCommandBuilder ;                /* General purpose */
    
    UCHAR                   ucResetCount ;                      /* Reader Reset count after last configuration completion */
    ULONGWORD               ulResetTime ;                       /* Time of most recent reset */
    ULONGWORD               ulInitializationCount ;             /* Number of times reader initialized */
    
    Timer                   *pStatusTimer ;                     /* Periodic reader statusing timer */
    Timer                   *pOperationTimeout ;                /* Timeout for reader initialization state machine */
    Timer                   *pTimerResyncTick ;                 /* Timer for resyncing reader time */
    ULONGWORD               ulLastResyncSeconds ;               /* Time of last reader time resync */
    ULONGWORD               ulLastResyncAttemptSeconds ;        /* Time of last attempt to set reader time */
    
    BOOLEAN                 bModeRestartRequested ;             /* TRUE if reader needs stop/start in order to reconfigure */
    BOOLEAN                 bConfigurationInProgress ;          /* True if currently configuring reader */
    BOOLEAN                 bConfigurationChangesPending ;      /* True if waiting for a mode change to reconfigure reader */
    BOOLEAN                 bConfigurationIsDifferent ;         /* TRUE if a difference from the configured settings has been detected */
    BOOLEAN                 bReaderStateIsKnown ;               /* TRUE if reader has been configured */
    BOOLEAN                 bConfigurationVerifyInProgress ;    /* TRUE if rechecking configuration */
    UCHAR                   ucConfigurationRetryCount ;         /* Number of times reader configuration attempted */
    
    Console                 *pConsole ;
    
    ObjectList              *pConsoles ;
    Console_SB              *pActiveConsole ;
    ByteString              *pbsConsoleBuffer ;
    ByteString              *pbsConsoleMsg ;                    /* Used by Console interface */
    
    BOOLEAN                 bDeviceAuditingEnabled ;
    BOOLEAN                 bClientAuditingEnabled ;
    ByteString              *pbsAuditBuffer ;
    UWORD                   uwAuditRecordsBuffered ;
    UWORD                   uwAuditRecordSequenceNumber ;
    Timer                   *pAuditBufferFlushTimer ;

    BOOLEAN                 bLogActivity ;
    BOOLEAN                 bLogMPI6000MessageActivity ;
    BOOLEAN                 bLogMPI6000MessageDetail ;
    BOOLEAN                 bLogMPI6000MessageBinary ;
    
    BOOLEAN                 bLogCommandEventActivity ;
    BOOLEAN                 bLogSequenceNumberActivity ;

    BOOLEAN                 bLogClientMessageActivity ;
    BOOLEAN                 bLogClientMessageDetail ;
    BOOLEAN                 bLogClientMessageBinary ;

    BOOLEAN                 bLogConsoleMessageActivity ;
    BOOLEAN                 bLogConsoleMessageDetail ;
    BOOLEAN                 bLogConsoleMessageBinary ;

    BOOLEAN                 bLogMaintMessageActivity ;
    
    BOOLEAN                 bLogConectionVerificationActivity ;
    /*
     * Client state
     */
    ULONGWORD               ulClientMessagesReceived ;
    ULONGWORD               ulClientMessagesSent ;
    
    UWORD                   uwCurrentMode ;        
    UWORD                   uwRequestedMode ;
    BOOLEAN                 bModeChangeInProgress ;
    Timer                   *pModeChangeTimeout ;
    
    UCHAR                   ucRequestedBufferedTransactionMode ;
    BOOLEAN                 bEnableBufferingOnCommFailure ;
    UCHAR                   ucBufferedTransactionMode ;
    ULONGWORD               ulBufferedTransactions ;
    ULONGWORD               ulMostRecentUnbufferedTransaction ;    
    BOOLEAN                 bClientBufferedFetchInProgress ;
    BOOLEAN                 bTraceDebugChannelEnabled ;
    
    BOOLEAN                 bAllegroWriteDataSpecified ;
    AviAllegroWritePage10wGenAck_Msg AllegroWriteDataMsg ;
    
    AviSetSeGoWriteData_Msg SeGoWriteDataMsg ;
    UCHAR                   ucMostRecentSeGoID[ 8 ] ;
    BOOLEAN                 bSeGoReadOnlyModeEnabled ;
        
    UWORD                   uwSource1FrequencyControl ;
    UWORD                   uwSource2FrequencyControl ;

    ULONGWORD               ulTimeOfLastChange ;
    UCHAR                   ucReportedStatus ;
    UCHAR                   ucReportedState ;
    UCHAR                   ucReportedReason ;

    ULONGWORD               ulDigBrdCpuBootFirmwareVersion ;
    ULONGWORD               ulDigBrdApplicationFirmwareVersion ;
    ULONGWORD               ulDigBrdFPGA1FirmwareVersion ;
    ULONGWORD               ulDaughterBrdFPGA2FirmwareVersion ;
    ULONGWORD               ulRfTransceiverFPGAFirmwareVersion ;
    CHAR                    cReaderSerialNumber[ 16 ] ;
    CHAR                    cVendorName[ 16 ] ;
    CHAR                    cVersionNumber[ 16 ] ;
    CHAR                    cPartNumber[ 16 ] ;
    CHAR                    cReaderSerialNumber2[ 16 ] ;
    CHAR                    cDriverVersion[ 32 ] ;
    CHAR                    cDriverBuildDate[ 32 ] ;
    
    ULONGWORD               ulFirmwareDownloadPollCount ;
    BOOLEAN                 bFirmwareDownloadInProgress ;
    BOOLEAN                 bReaderReadyForSRecord ;            /* TRUE if reader is ready but no S-Records available from client */
    BOOLEAN                 bFirmwareRequestInProgress ;        /* TRUE is waiting for S-Record from maintenance client */
    BOOLEAN                 bLastSRecordReceived ;              /* TRUE if S7 record received in stream */
    ULONGWORD               ulCurrentSRecord ;
    FirmwareType            eFirmwareType ;                     /* Type of firmware being downloaded */
    UWORD                   uwFirmwareDownloadAckTimeout ;      /* Typically a longer timeout is used while downloading */
    UWORD                   uwNormalAckTimeout ;                /* Used to save original ACK timeout value during download */
    
    ErrorLogFetchState      eErrorLogFetchState ;
    UWORD                   uwErrorLogCount ;
    UWORD                   uwCurrentErrorLog ;
    
    PARSED_STRING           *pPStr ;                            /* Used to parse maintenance port commands */
    /*
     * Device Fault Status management
     */
    FaultManager            *pFaultManager ;
    Timer                   *pStatusFilterTimer ;
    
    //  System Interface components
    HardwareComponent       *pDeviceCommunications ;
    HardwareComponent       *pDeviceInitializing ;
    HardwareComponent       *pDeviceInitializationFailure ;
    HardwareComponent       *pApplicationFirmwareChecksumFault ;
    HardwareComponent       *pLcInterface ;
    
    HardwareComponent       *pSystemTimers ;
    HardwareComponent       *pBMU ;
    HardwareComponent       *pSystemQueues ;
    HardwareComponent       *pSystemTasks ;

    HardwareComponent       *pFlashWriter ;
    HardwareComponent       *pFlashEraser ;
        
    /*
     * Diagnostic Interface components
     *
     * These devices are defined by the DiagnosticStatusResponse message.
     */
    HardwareComponent       *pFRam ;
    HardwareComponent       *pFRamDataStorage ;

    HardwareComponent       *pFpga1 ;
    HardwareComponent       *pFpga2 ;

    HardwareComponent       *pPowerSupply ;

    HardwareComponent       *pDigBrdOverVoltage ;
    HardwareComponent       *pDigBrdUnderVoltage ;
    
    HardwareComponent       *pRfTransceiverAdcMax ;
    HardwareComponent       *pRfTransceiverAdcMin ;
    HardwareComponent       *pRfTransceiverAttnDac1Max ;
    HardwareComponent       *pRfTransceiverAttnDac1Min ;
    HardwareComponent       *pRfTransceiverAttnDac2Max ;
    HardwareComponent       *pRfTransceiverAttnDac2Min ;
    HardwareComponent       *pRfTransceiverDomDacMax ;
    HardwareComponent       *pRfTransceiverDomDacMin ;
    HardwareComponent       *pRfTransceiverSource1Pll ;
    HardwareComponent       *pRfTransceiverSource2Pll ;
    HardwareComponent       *pRfTransceiverUncalibrated ;
    HardwareComponent       *pRfTransceiver5VOverVoltage ;
    HardwareComponent       *pRfTransceiver5VUnderVoltage ;
   
    HardwareComponent       *pGpsAutoSurveyFault ;
    HardwareComponent       *pGpsTraimAlarmSetFault ;
    HardwareComponent       *pGpsSelfTestFault ;
    HardwareComponent       *pGpsPowerOnFault ;
    
    HardwareComponent       *pTdmTwoMasters ;
    HardwareComponent       *pTdmMasterSlave ;
    HardwareComponent       *pTdmClock ;
    HardwareComponent       *pGpsWindow ;
    HardwareComponent       *pGpsOnePps ;
    HardwareComponent       *pGpsCommLink ;
    HardwareComponent       *pSerialCommLink ;
    HardwareComponent       *pUdpIpCommLink ;
    HardwareComponent       *pSerialDebugCommLink ;
    HardwareComponent       *pRfTransceiverCommLink ;

    HardwareComponent       *pSource1FrequencyConfigFault ;
    HardwareComponent       *pSource2FrequencyConfigFault ;

    HardwareComponent       *pReaderMaintenance ;
    HardwareComponent       *pReaderConfigurationFault ;
    
    ObjectQueue             *pFirmwareQueue ;
    
    TemporaryMemory         *pMemory ;
} CommandInterface ;


/*
 * Exported functions to MPI6000 internals
 */

CHAR *sFormatConstant(
    TemporaryMemory     *pMemory,
    CS_VALUE_MAP        *pMapTable,
    ULONGWORD           ulValue
) ;

CHAR *sFormatResponseCode(
    TemporaryMemory     *pMemory,
    CS_VALUE_MAP        *pMapTable,
    ULONGWORD           ulValue
) ;

void vLogMessage(
    CommandInterface    *pCI,
    ByteString          *pbsMsg,
    BOOLEAN             bOutgoing
) ;

void vLogMessageType(
    CommandInterface    *pCI,
    ByteString          *pbsMsg,
    BOOLEAN             bOutgoing
) ;

void vSendMessage(
    CommandInterface    *pCI,
    ByteString          *pbsMsg
) ;

ULONGWORD ulGetCurrentTime(
    void
) ;

void vResetDriver(
    CommandInterface        *pCI
) ;

void vSendReaderResetHardCommand(
    CommandInterface        *pCI
) ;

void vMpi6000DatalinkReset(
    CommandInterface    *pCI
) ;

void  vSetSyncState(
    CommandInterface    *pCI,
    SyncState           newSyncState
) ;

void vQueueMessageSequenceNumberResyncCommand(
    CommandInterface        *pCI
) ;

void vSetLoggingOptionsToConfiguredSettings(
    CommandInterface        *pCI
) ;

void vSetDebugOption(
    CHAR                *sOptName,
    BOOLEAN             *pOptState,
    BOOLEAN             bNewState
) ;

void vEnterNewStateWithTimeoutEvent(
    CommandInterface    *pCI,
    OpState             eNewState,
    ULONGWORD           ulTimeout,
    OpEvent             eTimeoutEvent
) ;

CHAR *sCommandState(
    TemporaryMemory     *pMemory,
    CommandState        eCommandState
) ;

CHAR *sCommandEvent(
    TemporaryMemory     *pMemory,
    CommandEvent        eCommandEvent
) ;

CHAR *sSyncState(
    TemporaryMemory     *pMemory,
    SyncState           eSyncState
) ;

void vSetIncomingMessageSequenceNumber(
    CommandInterface    *pCI,
    UCHAR               ucNewSequenceNumber
) ;

void vIncrementIncomingMessageSequenceNumber(
    CommandInterface    *pCI
) ;

void vSetOutgoingMessageSequenceNumber(
    CommandInterface    *pCI,
    UCHAR               ucNewSequenceNumber
) ;

void vIncrementOutgoingMessageSequenceNumber(
    CommandInterface    *pCI
) ;

void vUpdateDeviceStatus(
    CommandInterface        *pCI,
    UCHAR                   ucNewStatus,
    UCHAR                   ucNewState,
    UCHAR                   ucNewReason
) ;

BOOLEAN bSetFrequencyInMHz(
    CommandInterface        *pCI
) ;

void vRequestRfTransceiverStatus(
    CommandInterface        *pCI
) ;

void vRequestDiagnosticStatus(
    CommandInterface        *pCI
) ;

void vRequestDiagnosticInterfaceStatus(
    CommandInterface        *pCI
) ;

/*
 * These functions implemented in client.c but not included there
 * so that external clients who include client.h will not see them.
 */
 
void vProcessClientBytes(
    void                *pvCI,
    CHAR                *pcMsg,
    ULONGWORD           ulMsgLength
) ;

void vProcessClientMessage(
    void        *pvCI,
    ByteString  *pMsg
) ;

void vSendClientData(
    CommandInterface    *pCI,
    void                *pvData,
    UWORD               uwLength
) ;

void vSendClientMessage(
    CommandInterface    *pCI,
    UWORD               uwTxId,
    void                *pvData,
    size_t              stLength,
    BS_BITSTREAM_INFO   *pBitStreamInfo
) ;

void  vSendClientByteString(
    CommandInterface    *pCI,
    ByteString          *pbsMsg
) ;

void vProcessDiagPortLine(
    void        *pvCI,
    ByteString  *pbsData
) ;

void vSendReaderDiagnosticRequest(
    CommandInterface        *pCI
) ;

void
vSendModeChangeDiagnostic(
    CommandInterface        *pCI
) ;

void vSendDiagPortCommand(
    CommandInterface        *pCI,
    CHAR                    *sCommand
) ;

/*
 * The functions used to construct client messages are grouped together in client.c.
 */

void vSetTimeStamp(
    TimeAndDate             *pTimeAndDate
) ;

void vHandleAllegroReadResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) ;

void vHandleAllegroWritePage10Response(
    CommandInterface        *pCI,
    ByteString              *pbsData
) ;

void vHandle0x1133Response(
    CommandInterface        *pCI,
    ByteString              *pbsData
) ;

void vHandleAllegroWritePage10TimeoutErrorResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData
) ;

void vHandleAllegroWritePage10TimeoutResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData
) ;

void vHandleStreamlinedWriteResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) ;

void vHandleStreamlinedReadResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) ;

void vHandleReadVerifyPageResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) ;

void
vHandleGroupSelectEqualsResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) ;

void vHandleStreamlinedWriteTimeoutResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData
) ;

void vHandleSeenFrameCounterReport(
    CommandInterface        *pCI,
    ByteString              *pbsData
) ;

void vHandleSeenFrameCounterErrorReport(
    CommandInterface        *pCI,
    ByteString              *pbsData
) ;

void vHandleCvisnReadResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) ;

void vHandleCvisnSeenFrameCounterReport(
    CommandInterface        *pCI,
    ByteString              *pbsData
) ;

void vHandleIagReadWriteAttemptResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) ;

void vHandleIagAdjacentLaneWriteFailedResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) ;

void vHandleIagTagAlreadyProgrammedResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData
) ;

void vHandleIagSeenFrameCounterReport(
    CommandInterface        *pCI,
    ByteString              *pbsData
) ;

void vHandleIagOrtAdjacentLaneWriteFailedResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) ;

void vHandleTitle21ReadResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData
) ;

void vHandleAtaHalfFrameResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) ;

void vHandleAtaFullFrameResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) ;
    
void vHandleLightCurtainResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) ;

void vProcessOutOfBandMessage(
    CommandInterface        *pCI,
    ByteString              *pbsMsg
) ;

void vReportBufferedTransactionCountToClient(
    CommandInterface        *pCI
) ;

void vReportDiagnosticStatusToClient(
    CommandInterface        *pCI,
    UCHAR                   *pReaderStatus
) ;

void vReportModeToClient(
    CommandInterface        *pCI,
    UWORD                   uwMode,
    UWORD                   uwTxId
) ;

void vSendGenericConfigurationCommands(
    CommandInterface        *pCI
) ;

void vSendGenericModeCommands(
    CommandInterface        *pCI
) ;

void vSendRunCheckTagCommand(
    CommandInterface    *pCI,
    UCHAR               ucProtocol
) ;

BOOLEAN bCompareFrequencies(
    CommandInterface        *pCI,
    CHAR                    *sFrequency,
    CHAR                    *sUserInput
) ;

BOOLEAN bConvertFrequencyToABCounters(
    CommandInterface        *pCI,
    CHAR                    *sFrequency,
    UCHAR                   *pucACounter,
    UCHAR                   *pucBCounter
) ;

CHAR *sConvertABCountersToFrequency(
    CommandInterface        *pCI,
    UCHAR                   ucACounter,
    UCHAR                   ucBCounter
) ;

BOOLEAN bConvertFrequencyToFrequencyControl(
    CommandInterface        *pCI,
    CHAR                    *sUserFrequency,
    UWORD                   *puwFrequencyControl
) ;

CHAR *sConvertFrequencyControlToFrequency(
    CommandInterface        *pCI,
    UWORD                   uwFrequencyControl
) ;

void vRequestFrequency(
    CommandInterface        *pCI,
    UCHAR                   ucSource
) ;

void vSendFrequency(
    CommandInterface        *pCI,
    UCHAR                   ucSource,
    UCHAR                   ucACounter,
    UCHAR                   ucBCounter
) ;

void vSendRfAttenuation(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UCHAR                   ucUplinkAttenuation,
    UCHAR                   ucDownlinkAttenuation
) ;

void vSendGetRfAttenuationCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol
) ;

void vSendDataDetect(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UCHAR                   ucDataDetectValue
) ;

void vSendGetDataDetectCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol
) ;

void vSendLineLoss(
    CommandInterface        *pCI,
    UCHAR                   ucLineLoss
) ;

void vSendGetLineLossCommand(
    CommandInterface        *pCI
) ;

void vSendUplinkSourceControl(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UCHAR                   ucControl
) ;

void vSendSetFrequencyInMHzCommand(
    CommandInterface        *pCI,
    UCHAR                   ucSource,
    UWORD                   uwFrequencyControl
) ;

void vSendGetFrequencyInMHzCommand(
    CommandInterface        *pCI,
    UCHAR                   ucSource
) ;

void vSendAsychronousResponseAppendDataControl(
    CommandInterface        *pCI,
    BOOLEAN                 bAppendData
) ;

void vRequestAsynchronousResponseAppendDataControl(
    CommandInterface        *pCI
) ;

void vSendTDMParameters(
    CommandInterface        *pCI
) ;

void vSendGetTDMParametersCommand(
    CommandInterface        *pCI
) ;

void vSendSetMasterSlaveModeCommand(
    CommandInterface        *pCI
) ;

void vSendGetMasterSlaveModeCommand(
    CommandInterface        *pCI
) ;

void vReportConfigurationDifference(
    CommandInterface        *pCI,
    CHAR                    *sText
) ;

void vSendIagLocalWindowTimeout(
    CommandInterface    *pCI,
    UWORD                uwTimeoutWindow
) ;

void vSendGetIagLocalWindowTimeoutCommand(
    CommandInterface    *pCI
) ;

void vSendIagSlot(
    CommandInterface    *pCI,
    UCHAR               ucSlot
) ;

void vSendGetIagSlotCommand(
    CommandInterface    *pCI
) ;

void vSendSetAntennaMuxCommand(
    CommandInterface    *pCI,
    UCHAR               ucNumberOfAntennas
) ;

void vSendGetAntennaMuxCommand(
    CommandInterface    *pCI
) ;

void vSendGetModeCommand(
    CommandInterface    *pCI
) ;

void vSendGetRetryCountCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UCHAR                   ucPageNumber
) ;

void vSendIagWriteDataCommand(
    CommandInterface        *pCI,
    UCHAR                   ucAgencyId,
    UCHAR                   ucPlazaId,
    UCHAR                   ucLaneId
) ;

void vSendSetProtocolSlotCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UCHAR                   ucSlot
) ;

void vSendGetProtocolSlotCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol
) ;

void vSendSetRfControlCommand(
    CommandInterface        *pCI,
    UCHAR                   ucRfControl
) ;

void vSendGetRfControlCommand(
    CommandInterface        *pCI
) ;

void vSendSetExternalInterruptControlCommand(
    CommandInterface        *pCI,
    UWORD                   uwLeadTime,
    UWORD                   uwLagTime,
    UCHAR                   ucPolarity,
    UCHAR                   ucEventMode
) ;

void vZeroStatistics(
    CommandInterface        *pCI
) ;

void vSendSetSeGoWriteDataCommand(
    CommandInterface        *pCI,
    AviSetSeGoWriteData_Msg *p
) ;

/*
 * Driver functions
 */

void vInitializeDriver(
    CommandInterface        *pCI
) ;

void vStatusTimerHandler( 
    void                    *pvContext,
    UWORD                   uwTimerId
) ;

void vHardwareFaultEventHandler(
    void                    *pvContext,
    HardwareEvent           eEvent,
    HardwareComponent       *pComponent
) ;

void vCheckForPendingModeChangeInitiation(
    CommandInterface        *pCI
) ;

void vReaderConfigurationChangeRequested(
    CommandInterface    *pCI
) ;

#endif
