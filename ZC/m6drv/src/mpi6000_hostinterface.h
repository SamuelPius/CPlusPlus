#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_hostinterface.h - MPI6000 external definitions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for symbols exported by the
*   mpi6000_interface.c module for use by the host code.
*
*+  Revision History:
*       20-Jan-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_hostinterface
#define _mpi6000_hostinterface

/*
 * Driver Configuration record
 *
 * This structure, when populated, contains all of the static operating
 * parameters for the driver.
 */
typedef struct {
    UCHAR           ucProtocol ;                        /* UDP/Serial comunication configuration */
    CHAR            *sIpAddress ;                       /* Reader IP address string in dotted format */
    UWORD           uwUdpPortNumber ;                   /* Reader UPD port number */
     
    UCHAR           ucAllocatedIoBuffers ;              /* Buffers for messages queued for transmission to MPI */
    UWORD           uwCommPollInterval ;                /* Number of ticks to wait for initial comm response */
    UWORD           uwAckTimeout ;                      /* Number of ticks to wait for MPI6000 to ACK a message */
    UWORD           uwReaderAckTimeout ;                /* Number of milliseconds that reader waits for our ACKs */
    UCHAR           ucMessageIgnoreCount ;              /* Number of times a message is ignored before being processed */
    UCHAR           ucAckSuppressCount ;                /* Number of times an ACK is NOT sent */
    UCHAR           ucMaxAckTimeouts ;                  /* Maximum number of ACK timeouts before a fault is declared */
    UWORD           uwCommandTimeout ;                  /* Number of ticks to wait for a command to complete */
    UCHAR           ucMaxCommandTimeouts ;              /* Maximum number of command timeouts before a fault is declared */
    UWORD           uwCommandPauseInterval ;            /* Number of ticks to wait after command complete before sending next command */
    
    BOOLEAN         bEnableConsole ;                    /* TRUE if Console channel should be opened */
    
    UWORD           uwStartupDelay ;                    /* Number of ticks to wait for network channels to open */
    BOOLEAN         bWarmStartEnabled ;                 /* TRUE if reader configuration checked to avoid reset */
    BOOLEAN         bStopReaderOnError ;                /* If TRUE, reader is put in mode 0 on DEVICE_FAIL transition */
    BOOLEAN         bHonorReaderResetRequests ;         /* TRUE if client allowed to reset reader */
    BOOLEAN         bEnableStartupStateMachine ;
    CHAR            *sModeChangeDiagnostic ;            /* String to send to DiagPort after mode is changed */
    CHAR            *sDiagnosticRequest ;               /* String to send to DiagPort when a significant event occurs */
    
    UWORD           uwBasicTimerInterval ;
    
    UWORD           uwPurgeInterval ;                   /* Number of ticks to wait and discard input from MPI6000 during initialization */
    UWORD           uwStatusInterval ;                  /* Number of ticks to wait between status polls */
    UWORD           uwOperationTimeout ;
    UWORD           uwStatusMask ;
    UWORD           uwStatusFilterInterval ;            /* Number of ticks to wait to low-pass filter status changes */
    ULONGWORD       ulReaderTimeResyncInterval ;        /* Number of ticks between reader time updates */
    BOOLEAN         bReaderSupportsBuffering ;          /* TRUE if buffered transaction commands work */
    BOOLEAN         bReaderSupportsDiagnostics ;        /* TRUE if DiagnosticStatus message supported (0.6+) */
    BOOLEAN         bReaderSupportsGps ;                /* TRUE if GPS diagnostic status should be checked */
    BOOLEAN         bAlwaysUseReaderTimeStamp ;         /* TRUE for readers which reliably report time stamps */
    BOOLEAN         bUploadReaderErrorLog ;             /* TRUE if reader error logs should be fetched, logged, and deleted */
    BOOLEAN         bVerifyReaderConfiguration ;        /* TRUE if reader configuration should be read back and checked */
    UCHAR           ucConfigurationRetryLimit ;         /* Maximum number of reader configuration retries */
    
    BOOLEAN         bLogActivity ;
    
    BOOLEAN         bLogMPI6000MessageActivity ;
    BOOLEAN         bLogMPI6000MessageDetail ;
    BOOLEAN         bLogMPI6000MessageBinary ;
    BOOLEAN         bLogCommandEventActivity ;
    
    BOOLEAN         bLogClientMessageActivity ;
    BOOLEAN         bLogClientMessageDetail ;
    BOOLEAN         bLogClientMessageBinary ;

    BOOLEAN         bLogConsoleMessageActivity ;
    BOOLEAN         bLogConsoleMessageDetail ;
    BOOLEAN         bLogConsoleMessageBinary ;

    BOOLEAN         bLogMaintMessageActivity ;
    
    BOOLEAN         bSuppressErrorLogging ;

    BOOLEAN         bEnableAuditingAtStartup ;
    UWORD           uwAuditBufferFlushInterval ;
    /*
     * Client configuration data
     */
    UWORD           uwDeviceId ;                        /* Used to differentiate in multi-device settings */
    UWORD           uwDefaultMode ;                     /* Mode to enter upon driver initialization */
    BOOLEAN         bReportSeenCounts ;                 /* If FALSE, Seen Count Reports are not forwarded to client */
    BOOLEAN         bReportSeenCountErrors ;            /* If FALSE, Seen Count Error Reports are not forwarded to client */
    BOOLEAN         bAllowCheckTagRequests ;            /* If TRUE, client check tag requests are ignored. */
    BOOLEAN         bClientSupportsBufferedTags ;       /* If FALSE, buffered tags are discarded */
    BOOLEAN         bForwardDeviceStatus ;              /* If TRUE, DiagnosticStatus message from reader is forwarded to client */
    BOOLEAN         bReportClientCommandErrors ;        /* If TRUE, AviCommandFailureReport_Msg sent for client command errors */
    BOOLEAN         bReportModeChanges ;                /* If TRUE, AviModeReport_Msg is sent to client when reader mode changes */
    BOOLEAN         bClientInterfaceEnabled ;           /* If FALSE, message from Client external interface are ignored */
    BOOLEAN         bValidateModeRequests ;             /* If FALSE, mode requests not validated */
    BOOLEAN         bSuppressIagPreWriteCRC ;           /* If TRUE, IAG Pre-write CRC is always returned as zero to client why? dunno */
    
    /*
     * Reader configuration data
     */
    CHAR            *sSource1Frequency ;
    CHAR            *sSource2Frequency ;

    UCHAR           ucSource1ACounter ;
    UCHAR           ucSource1BCounter ;
    UCHAR           ucSource2ACounter ;
    UCHAR           ucSource2BCounter ;
    
    UCHAR           ucNumberOfAntennas ;
        
    BOOLEAN         bReaderSupportsAllegro ;
    UCHAR           ucAllegroUplinkAttenuation ;
    UCHAR           ucAllegroDownlinkAttenuation ;
    UCHAR           ucAllegroDataDetectValue ;
    UCHAR           ucAllegroSourceControl ;
    UWORD           uwAllegroSeenFrameCounter ;
    UWORD           uwAllegroUniquenessCounter ;
    UCHAR           ucAllegroPage7RetryCount ;
    UCHAR           ucAllegroPage9RetryCount ;
    UCHAR           ucAllegroPage10RetryCount ;
    UCHAR           ucWritePage10RetryCount ;
    UCHAR           ucGenAckRetryCount ;
    UCHAR           ucAllegroRxLength ;
    UCHAR           ucAllegroDutyCycle ;
    
    BOOLEAN         bReaderSupportsSeGo ;
    UCHAR           ucSeGoUplinkAttenuation ;
    UCHAR           ucSeGoDownlinkAttenuation ;
    UCHAR           ucSeGoDataDetectValue ;
    UCHAR           ucSeGoSourceControl ;
    UWORD           uwSeGoSeenFrameCounter ;
    UWORD           uwSeGoUniquenessCounter ;
    UCHAR           ucSeGoPage1RetryCount ;
    UCHAR           ucSeGoPage2RetryCount ;
    UCHAR           ucSeGoPage10RetryCount ;
    UCHAR           ucSeGoRxLength ;
    UCHAR           ucSeGoDutyCycle ;
    UCHAR           ucSeGoSlot ;
    UCHAR           ucSeGoProtocolSlot ;
    UCHAR           ucRfControl ;
    UWORD           uwNeoSeenFrameCounter ;

    UCHAR           ucSeGoWriteAddress ;
    UCHAR           ucSeGoWriteByteData ;
    UCHAR           ucSeGoWriteStartingAddress ;
    UCHAR           ucSeGoWritePageData[ 8 ] ;
    CHAR            *sSeGoWritePageData ;
                
    BOOLEAN         bReaderSupportsCvisn ;
    UCHAR           ucCvisnUplinkAttenuation ;
    UCHAR           ucCvisnDownlinkAttenuation ;
    UCHAR           ucCvisnDataDetectValue ;
    UWORD           uwCvisnSeenFrameCounter ;
    UWORD           uwCvisnUniquenessCounter ;
    
    UCHAR           ucCvisnFcmRxLength ;
    UCHAR           ucCvisnFcmDutyCycle ;
    UCHAR           ucCvisnPreambleRxLength ;
    UCHAR           ucCvisnPreambleDutyCycle ;
    UCHAR           ucCvisnNormalRxLength ;
    UCHAR           ucCvisnNormalDutyCycle ;
    
    BOOLEAN         bReaderSupportsIag ;
    UCHAR           ucIagUplinkAttenuation ;
    UCHAR           ucIagDownlinkAttenuation ;
    UCHAR           ucIagDataDetectValue ;
    UWORD           uwIagSeenFrameCounter ;
    UWORD           uwIagUniquenessCounter ;
    UCHAR           ucIagRxLength ;
    UCHAR           ucIagDutyCycle ;
    
    UCHAR           ucIagAgencyId ;
    UCHAR           ucIagPlazaId ;
    UCHAR           ucIagLaneId ;
    
    UWORD           uwIagLocalWindowTimeout ;
    UCHAR           ucIagDownlinkSlot ;
    
    BOOLEAN         bReaderSupportsTitle21 ;
    UCHAR           ucTitle21UplinkAttenuation ;
    UCHAR           ucTitle21DownlinkAttenuation ;
    UCHAR           ucTitle21DataDetectValue ;
    UWORD           uwTitle21SeenFrameCounter ;
    UWORD           uwTitle21UniquenessCounter ;
    UCHAR           ucTitle21RetryCount ;
    UCHAR           ucTitle21RxLength ;
    UCHAR           ucTitle21DutyCycle ;
    
    BOOLEAN         bReaderSupportsAta ;

    UCHAR           ucAtaUplinkAttenuation ;
    UCHAR           ucAtaDownlinkAttenuation ;
    UCHAR           ucAtaDataDetectValue ;
    UWORD           uwAtaSeenFrameCounter ;
    UWORD           uwAtaUniquenessCounter ;    
    BOOLEAN         bSetFrequencyInMHz ;
    BOOLEAN         bAtaResponseIncludesAntenna ;
    
    UCHAR           ucLineLoss ;

    UCHAR           ucTdmMasterEnable ;
    UCHAR           ucTdmSlaveEnable ;
    UCHAR           ucTdmGpsMasterEnable ;
    UCHAR           ucTdmGpsSlaveEnable ;
    UWORD           uwTdmSynchronizationPeriod ;
    UWORD           uwTdmTransactionDuration ;
    UWORD           uwTdmTransactionDelay ;
    UCHAR           ucTdmSlaveSelectCount ;
    
    UWORD           uwExternalInterruptLeadTime ;
    UWORD           uwExternalInterruptLagTime ;
    UCHAR           ucExternalInterruptPolarity ;
    UCHAR           ucExternalInterruptEventMode ;
    
    CS_STR_LIST     *pCfgCommands ;
    CS_STR_LIST     *pModeCommands ;
    
    UCHAR           ucFirmwarePrefetchBuffers ;
    ULONGWORD       ulFirmwareStartInterval ;
    ULONGWORD       ulFirmwareDownloadTimeLimit ;
    BOOLEAN         bUseSingleRecordFetchMode ;
    UWORD           uwFirmwareDownloadAckTimeout ;      /* Typically a longer timeout is used while downloading */
        
    BOOLEAN         bUseRawSeenCountMessage ;
    
    BOOLEAN         bSendHardResetCommand ;
} MPI6000_CFG ;


typedef struct {
    CSOBJECT        csoMpi6000 ;
    CSOBJECT        csoTimer ;
    CSOBJECT        csoClient ;    
    CSOBJECT        csoMH ;
    CSOBJECT        csoDiagPort ;
    
    CSOBJECT        csoConsole ;
    CSOBJECT        csoConsole2 ;

    CSOBJECT        csoMaintPort ;
    BOOLEAN         bMaintPortFlowControlEnabled ;
        
    void            *pvMPI6000 ;            // Command Interface object

    MPI6000_CFG     Cfg ;
    CS_CONFIG_KEYWORD_INFO *pCfgTable ;
    
    BOOLEAN         bChannelsOpened ;
    BOOLEAN         bShutdownRequested ;
} SB_T ;

/*
 * Exported functions
 */

void *pvCreateMpi6000Interface(
    void                    *pClientContext,
    MPI6000_CFG             *pCfg
) ;

void vProcessMpi6000Bytes(
    void            *pvCI,
    UCHAR           *pucBytes,
    UCHAR           ucLength
) ;

void vMpi6000PeriodicTimer(
    void            *pvCI
) ;


#endif
