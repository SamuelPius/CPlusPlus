#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_driver.c - MPI6000 management functions
**************************************************************************
*   Copyright (c) 2006 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains functions which manage the MPI6000 reader.
*
*+  Revision History:
*       23-Mar-2006     M. Monaco       - original code.
*
**************************************************************************
#endif

/*
 * This string is used to identify the version of the driver in the
 * field and should be changed for each distinct release.  Not to
 * be confused with the build date.
 */
#define RELEASE_VERSION_ID  "2007/06/04"

#include "csapi.h"
#include "mpi6000_groupinterface.h"
#include "mpi6000_interface.h"

#include "mpi6000_systeminterface.h"
#include "mpi6000_modecommand.h"
#include "mpi6000_digitalio.h"
#include "mpi6000_tagconfiguration.h"
#include "mpi6000_rftransceiver.h"
#include "mpi6000_diagnosticinterface.h"

#include "mpi6000_events.h"
#include "mpi6000_console.h"
#include "mpi6000_firmwaredownload.h"


#define MPI6000_MAX_HARDWARE_COMPONENTS     100
#define MPI6000_MAX_COMMAND_INTERFACES      8

BOOLEAN
bSetFrequencyInMHz(
    CommandInterface        *pCI
) {
    if ( ( pCI->pCfg->bReaderSupportsAta || pCI->pCfg->bReaderSupportsSeGo ) && ( pCI->pCfg->bSetFrequencyInMHz ) ) {
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

void
vStatusTimerHandler( 
    void                    *pvContext,
    UWORD                   uwTimerId
) {
    CommandInterface        *pCI = pvContext ;
    uwTimerId = uwTimerId ;
    if ( pCI->bLogActivity ) {
        CS_LPRINTF( "Status timer.\n" ) ;
    } 
    if ( pCI->pCfg->uwStatusMask & 0x0001 ) {
        /*
         * Get Seen Count is used to verify the value of the Allegro Seen Count is the
         * same as was set during reader configuration.  If the reader has been
         * reset, this value will have changed.
         *
         * This message also serves as a communications continuity test.
         */
        vSendGetSeenCountCommand( pCI, 0 ) ;
    }
    if ( pCI->pCfg->uwStatusMask & 0x0002 ) {
        vSendGetBufferedTagTransactionModeCommand( pCI ) ;
    }
    if ( pCI->pCfg->uwStatusMask & 0x0004 ) {
    }
    if ( pCI->pCfg->uwStatusMask & 0x0008 ) {
        /*
         * Request an Allegro check tag trigger.
         *
         * The Allegro check tag should be supported on most configurations.
         */
        vSendRunCheckTagCommand( pCI, 0 ) ;
    }
    if ( pCI->pCfg->uwStatusMask & 0x0010 ) {
        /*
         * Request Diagnostic Status report from Diagnostic group.
         *
         * This command only supported on firmware versions 0.5.3+.
         */
        if ( bGetFaultState( pCI->pApplicationFirmwareChecksumFault ) ) {
            vRequestDiagnosticStatus( pCI ) ;
        }
        else {
            vSendSystemIdentifyCommand( pCI ) ;
        }
    }
    if ( pCI->pCfg->uwStatusMask & 0x0020 ) {
        /*
         * Send Diagnostic string to reader using its diagnostic port.
         *
         * Assumes that the diagnostic port is hooked up and configured.
         */
        vSendReaderDiagnosticRequest( pCI ) ;
    }
    /*
     * If the client (and the reader) support buffered tags then
     * keep them abreast of any changes in the number of buffered
     * transactions.
     */
    if ( ( pCI->pCfg->bReaderSupportsBuffering ) &&
         ( pCI->pCfg->bClientSupportsBufferedTags ) ) {
        vSendGetBufferedTagTransactionModeCommand( pCI ) ;
        vRequestNumberOfBufferedTransactions( pCI ) ;
    }
    /*
     * Propagate this event
     */    
    vStartTimer( pCI->pStatusTimer ) ;
}


void
vReaderTimeResyncTimerHandler( 
    void                    *pvContext,
    UWORD                   uwTimerId
) {
    CommandInterface        *pCI = pvContext ;    
    uwTimerId = uwTimerId ;
    
    if ( pCI->pCfg->ulReaderTimeResyncInterval > 0 ) {
        ULONGWORD ulCurrentTime = ulGetCurrentTime() ;
        if ( ( ulCurrentTime - pCI->ulLastResyncAttemptSeconds ) >= pCI->pCfg->ulReaderTimeResyncInterval ) {
            pCI->ulLastResyncAttemptSeconds = ulCurrentTime ;
            if ( ( pCI->eOpState == OpState_Ready ) || ( pCI->eOpState == OpState_Reading ) ) {
                if ( pCI->uwRequestedMode != MODE_UNSPECIFIED ) {
                    vSetReaderToCurrentSystemTime( pCI ) ;
                }
                else {
                    if ( pCI->bLogActivity ) {
                        CS_LPRINTF( "Periodic reader time resync deferred because the client has not specified a mode.\n" ) ;
                    }
                }
            }
            else {
                if ( pCI->bLogActivity ) {
                    CS_LPRINTF( "Periodic reader time resync deferred because the reader is not ready.\n" ) ;
                }
            }
        }
    }
    vStartTimer( pCI->pTimerResyncTick ) ;
}

void
vReportMostSevereFault(
    CommandInterface        *pCI
) {
    HardwareComponent       *pComponent = pHighestSeverityFault( pCI->pFaultManager ) ;
    if ( pComponent != NULL ) {
        UCHAR ucStatus = ( pComponent->ucSeverity >= 100 ? AVI_DEVICE_STATUS_FAIL : AVI_DEVICE_STATUS_WARN ) ;
        if ( ucStatus == AVI_DEVICE_STATUS_FAIL ) {
            if ( pCI->pCfg->bStopReaderOnError ) {
                /*
                 * Stop reader to prevent possible RF interference.
                 */
                CS_LPRINTF( "Requesting mode 0 in response to reader failure.\n" ) ;
                vRequestMode( pCI, 0 ) ;
            }
        }
        vUpdateDeviceStatus( pCI, ucStatus, 0, pComponent->ucReportedReason  ) ;
    }
    else {
        vUpdateDeviceStatus( pCI, AVI_DEVICE_STATUS_PASS, 0, AVI_REASON_NO_FAULTS ) ;
    }
}

void
vStatusFilterTimerHandler( 
    void                    *pvContext,
    UWORD                   uwTimerId
) {
    CommandInterface        *pCI = pvContext ;
    uwTimerId = uwTimerId ;
    if ( pCI->bLogActivity ) {
        CS_LPRINTF( "Status Filter timer.\n" ) ;
    } 
    vReportMostSevereFault( pCI ) ;
}

void
vHardwareFaultEventHandler(
    void                    *pvContext,
    HardwareEvent           eEvent,
    HardwareComponent       *pComponent
) {
    CommandInterface        *pCI = pvContext ;
    switch ( eEvent ) {
        case FaultDeclared : {
            CS_LPRINTF( "%s has reported a fault.\n", pComponent->sName ) ;
            if ( pCI->pCfg->uwStatusFilterInterval == 0 ) {
                vReportMostSevereFault( pCI ) ;
            }
            else {
                vStartTimer( pCI->pStatusFilterTimer ) ;
            }
            break ;
        }
        case FaultCleared : {
            CS_LPRINTF( "%s fault has been cleared.\n", pComponent->sName ) ;
            if ( pCI->pCfg->uwStatusFilterInterval == 0 ) {
                vReportMostSevereFault( pCI ) ;
            }
            else {
                vStartTimer( pCI->pStatusFilterTimer ) ;
            }
            break ;
        }
        case FirstFaultDeclared : {
            break ;
        }
        case LastFaultCleared : {
            break ;
        }
        default : {
            break ;
        }
    }
}

void
vZeroStatistics(
    CommandInterface        *pCI
) {
    pCI->ulTotalMsgsReceived = 0 ;
    pCI->ulTotalMsgsSent = 0 ;
    pCI->uwTotalMsgSeqNumberResyncs = 0 ;
    pCI->ulStatisticsResetTime = ulGetCurrentTime() ;
}


void
vSendGenericCommands(
    CommandInterface        *pCI,
    CS_STR_LIST             *pCommands
) {
    CHAR *sGroupId ;
    CHAR *sCmd ;
    ByteString bsCommandPart ;
    UWORD uwCommandCode ;
    vCsResetStrEquivIteration( pCommands ) ;
    while ( bCsIterateStrEquiv( pCommands, (const char**) &sGroupId, (const char**) &sCmd ) ) {
        CommandGroupId eId = (CommandGroupId) atoi( sGroupId ) ;
        vBsClear( pCI->pbsCommandBuilder ) ;
        vBsAppendHexString( pCI->pbsCommandBuilder, sCmd ) ;
        if ( eId == CGI_RfTransceiver ) {
            uwCommandCode = ucBsGetNextByte( pCI->pbsCommandBuilder ) ;
        }
        else {
            uwCommandCode = uwBsGetNextInt16( pCI->pbsCommandBuilder ) ;
        }
        vBsSubString( &bsCommandPart, pCI->pbsCommandBuilder ) ;
        vQueueCommandRequest( pCI, eId, uwCommandCode, &bsCommandPart ) ;
    } 
}


void
vSendGenericConfigurationCommands(
    CommandInterface        *pCI
) {
    vSendGenericCommands( pCI, pCI->pCfg->pCfgCommands ) ;
}


void
vSendGenericModeCommands(
    CommandInterface        *pCI
) {
    vSendGenericCommands( pCI, pCI->pCfg->pModeCommands ) ;
    /*
     * Send any defined Diagnostic string to the DiagPort
     */
    vSendModeChangeDiagnostic( pCI ) ;
}


void
vCompileSeGoWriteDataConfiguration(
    CommandInterface        *pCI
) {
    vBsClear( pCI->pbsCommandBuilder ) ;
    vBsAppendHexString( pCI->pbsCommandBuilder, pCI->pCfg->sSeGoWritePageData ) ;
    /* 
     * Expand or truncate the SeGo page data to 8 bytes.
     */
    vBsSetLength( pCI->pbsCommandBuilder, 8 ) ;
    /*
     * Construct a SetSeGoWriteData message
     */
    vBsReset( pCI->pbsCommandBuilder ) ;
    vBsGetBytes( pCI->pbsCommandBuilder, 8, pCI->SeGoWriteDataMsg.ucPageData ) ;
    pCI->SeGoWriteDataMsg.ucAddress = pCI->pCfg->ucSeGoWriteAddress ;
    pCI->SeGoWriteDataMsg.ucByteData = pCI->pCfg->ucSeGoWriteByteData ;
    pCI->SeGoWriteDataMsg.ucStartingAddress = pCI->pCfg->ucSeGoWriteStartingAddress ;
}


void
vStartModeChange(
    CommandInterface        *pCI
) {
    /*
     * Pass through mode 0 on the way to any of the other modes.
     */
    if ( ( pCI->uwCurrentMode != 0 ) && 
         ( ( pCI->uwCurrentMode != pCI->uwRequestedMode ) || pCI->bModeRestartRequested ) ) {
        vSendSetModeCommand( pCI, 0 ) ;
    }
    else {
        if ( ( pCI->bReaderStateIsKnown ) && ( !pCI->bConfigurationChangesPending ) && ( !pCI->bModeRestartRequested ) ) {
            if ( pCI->bLogActivity ) {
                CS_LPRINTF( "Reader configuration is known and no configuration changes are pending.\n" ) ;
            }
            vDeclareOperationalEvent( pCI, OpEvent_ConfigurationVerified ) ;
        }
        else {
            vDeclareOperationalEvent( pCI, OpEvent_StartingReaderInterrogation ) ;
        }
    }
    pCI->bModeRestartRequested = FALSE ;
    pCI->bModeChangeInProgress = TRUE ;
    vStartTimer( pCI->pModeChangeTimeout ) ;
}

void
vCheckForPendingModeChangeInitiation(
    CommandInterface        *pCI
) {
    if ( pCI->uwRequestedMode != MODE_UNSPECIFIED ) {
        if ( !pCI->bModeChangeInProgress ) {
            if ( ( pCI->uwRequestedMode != pCI->uwCurrentMode ) || ( pCI->bModeRestartRequested ) ) {
                if ( pCI->uwRequestedMode == 0 ) {
                    if ( pCI->eOpState == OpState_Reading ) {
                        vStartModeChange( pCI ) ;
                    }
                    else {
                        if ( pCI->bLogActivity ) {
                            CS_LPRINTF( "Mode change request deferred because operating state is not Reading.\n" ) ;
                        }
                    }
                }
                else {
                    if ( pCI->uwCurrentMode != 0 ) {
                        if ( pCI->eOpState == OpState_Reading ) {
                            vStartModeChange( pCI ) ;
                        }
                        else {
                            if ( pCI->bLogActivity ) {
                                CS_LPRINTF( "Mode change request deferred because operating state is not Reading.\n" ) ;
                            }
                        }
                    }
                    else {
                        if ( pCI->eOpState == OpState_Ready ) {
                            vStartModeChange( pCI ) ;
                        }
                        else {
                            if ( pCI->bLogActivity ) {
                                CS_LPRINTF( "Mode change request deferred because operating state is not Ready.\n" ) ;
                            }
                        }
                    }
                }
            }
        }
        else {
            if ( pCI->bLogActivity ) {
                CS_LPRINTF( "Mode change deferred because a mode change is already in progress.\n" ) ;
            }
        }
    }
    else {
        if ( pCI->bLogActivity ) {
            CS_LPRINTF( "Requested mode is UNSPECIFIED.\n" ) ;
        }
    }
}



void
vRequestMode(
    CommandInterface        *pCI,
    UWORD                   uwNewMode
) {
    if ( !bValidMode( pCI, uwNewMode ) ) {
        CS_LPRINTF( "Invalid mode requested, %u.\n", uwNewMode ) ;
        return ;
    }

    pCI->uwRequestedMode = uwNewMode ;

    if ( pCI->bLogActivity ) {
        CS_LPRINTF( "Mode %u requested while mode %u is active.\n", 
            pCI->uwRequestedMode, pCI->uwCurrentMode ) ;
    }

    /*
     * By specifying a mode, the client is indicating that the
     * reader configuration has been completely specified.
     *
     * The reader interrogation/configuration cycle can now begin.
     */
    if ( uwNewMode != 0 ) {
        if ( ( !pCI->bReaderStateIsKnown ) ||
             ( pCI->bConfigurationChangesPending ) ) {
            /*
             * Reader configuration will need to be interrogated
             * and possibly updated even though the mode may not
             * be changing.
             */
            pCI->bModeRestartRequested = TRUE ;
        }
    }        
    //    /*
    //     * Interrogate reader to find out current configuration.
    //     *
    //     * If there is a mismatch the reader will be stopped and reconfigured.
    //     */
    //    vDeclareOperationalEvent( pCI, OpEvent_StartingReaderInterrogation ) ;     
    //}
    //else {

    vCheckForPendingModeChangeInitiation( pCI ) ;
//    }
}

void
vModeChanged(
    CommandInterface        *pCI,
    UWORD                   uwNewMode
) {
    if ( pCI->uwCurrentMode == uwNewMode ) {
        if ( pCI->bLogActivity ) {
            CS_LPRINTF( "Mode %u reported while mode %u is already active.\n", uwNewMode, pCI->uwCurrentMode ) ;
        }
    }
    else {
        if ( pCI->bLogActivity ) {
            CS_LPRINTF( "Mode changing from %u to %u.\n", pCI->uwCurrentMode, uwNewMode ) ;
        }
        
        pCI->uwCurrentMode = uwNewMode ;
        
        /*
         * Inform client that the mode has changed.
         */
        vReportModeToClient( pCI, pCI->uwCurrentMode, AVI_MODE_CHANGED ) ;
        
        //if ( !pCI->bModeChangeInProgress ) {
        //    if ( pCI->bLogActivity ) {
        //        CS_LPRINTF( "Mode changed while no mode change request in progress.\n" ) ;
        //    }
        //}
        /*
         * If the new mode is not zero, send any configured post-mode change
         * configuration commands.
         */
        
        if ( uwNewMode == 0 ) {
            if ( pCI->eOpState == OpState_Reading ) {
                vSetOpState( pCI, OpState_Ready ) ;
            }
        }
        
        /*
         * Mode change completed.
         */
        pCI->bModeChangeInProgress = FALSE ;
        vCancelTimer( pCI->pModeChangeTimeout ) ;

        if ( pCI->uwCurrentMode != pCI->uwRequestedMode ) {
            vCheckForPendingModeChangeInitiation( pCI ) ;
        }
    }
}


void
vModeChangeTimeoutHandler( 
    void                    *pvContext,
    UWORD                   uwTimerId
) {
    CommandInterface        *pCI = pvContext ;    
    uwTimerId = uwTimerId ;
    
    CS_LPRINTF( "Mode change timeout.\n" ) ;
    pCI->bModeChangeInProgress = FALSE ;
}


void
vSetLoggingOptionsToConfiguredSettings(
    CommandInterface        *pCI
) {
    MPI6000_CFG             *pCfg = pCI->pCfg ;
    
    vSetDebugOption( "Log Activity",                        &pCI->bLogActivity,                     pCfg->bLogActivity ) ;
    
    vSetDebugOption( "Log MPI6000 Message Activity",        &pCI->bLogMPI6000MessageActivity,       pCfg->bLogMPI6000MessageActivity ) ;
    vSetDebugOption( "Log MPI6000 Message Detail",          &pCI->bLogMPI6000MessageDetail,         pCfg->bLogMPI6000MessageDetail ) ;
    vSetDebugOption( "Log MPI6000 Message Binary",          &pCI->bLogMPI6000MessageBinary,         pCfg->bLogMPI6000MessageBinary ) ;
    
    vSetDebugOption( "Log Sequence Number Activity",        &pCI->bLogSequenceNumberActivity,       pCfg->bLogCommandEventActivity ) ;
    vSetDebugOption( "Log Command Event Activity",          &pCI->bLogCommandEventActivity,         pCfg->bLogCommandEventActivity ) ;
    
    vSetDebugOption( "Log Client Message Activity",         &pCI->bLogClientMessageActivity,        pCfg->bLogClientMessageActivity ) ;
    vSetDebugOption( "Log Client Message Detail",           &pCI->bLogClientMessageDetail,          pCfg->bLogClientMessageDetail ) ;
    vSetDebugOption( "Log Client Message Binary",           &pCI->bLogClientMessageBinary,          pCfg->bLogClientMessageBinary ) ;
    
    vSetDebugOption( "Log Console Message Activity",        &pCI->bLogConsoleMessageActivity,       pCfg->bLogConsoleMessageActivity ) ;
    vSetDebugOption( "Log Console Message Detail",          &pCI->bLogConsoleMessageDetail,         pCfg->bLogConsoleMessageDetail ) ;
    vSetDebugOption( "Log Console Message Binary",          &pCI->bLogConsoleMessageBinary,         pCfg->bLogConsoleMessageBinary ) ;
    
    vSetDebugOption( "Log Maint Message Activity",          &pCI->bLogMaintMessageActivity,         pCfg->bLogMaintMessageActivity ) ;
}

void
vSetReaderToCurrentSystemTime(
    CommandInterface        *pCI
) {
    TimeAndDate currentTime ;
    vSetTimeStamp( &currentTime ) ;
    if ( pCI->bLogActivity ) {
        CS_LPRINTF( "Synchronizing reader time.\n" ) ;
    }
    pCI->ulLastResyncAttemptSeconds = ulGetCurrentTime() ;
    vSendSetTimeCommand( pCI, &currentTime ) ;
}



void
vInitializeDriver(
    CommandInterface        *pCI
) {
    strcpy( pCI->cDriverBuildDate, __DATE__ " " __TIME__ ) ;
    strcpy( pCI->cDriverVersion, RELEASE_VERSION_ID ) ;
    CS_LPRINTF( "Encompass Driver release %s, built %s.\n", pCI->cDriverVersion, pCI->cDriverBuildDate ) ;

    pCI->pConsole = pCreateConsole( pCI ) ;
    /*
     * Initialize device status data structures
     */
    pCI->pFaultManager = pCreateFaultManager( MPI6000_MAX_HARDWARE_COMPONENTS, vHardwareFaultEventHandler, pCI ) ;
    pCI->pStatusFilterTimer = pAllocateTimer( pCI->pMultiTimer, 0, 50, vStatusFilterTimerHandler, pCI ) ;
    /*
     * Create fault management psuedo-devices
     */
    pCI->pDeviceCommunications = pAddHardwareComponent( pCI->pFaultManager, "Device Communication", AVI_REASON_DEVICE_COMMUNICATIONS_FAILURE, 200 ) ;
    pCI->pDeviceInitializing = pAddHardwareComponent( pCI->pFaultManager, "Initialization In Progress", AVI_REASON_INITIALIZATION_IN_PROGRESS, 100 ) ;
    pCI->pDeviceInitializationFailure = pAddHardwareComponent( pCI->pFaultManager, "Initialization Failure", AVI_REASON_INITIALIZATION_FAILURE, 120 ) ;
    pCI->pApplicationFirmwareChecksumFault = pAddHardwareComponent( pCI->pFaultManager, "Application Firmware Checksum Fault", AVI_REASON_APPLICATION_FIRMWARE_CHECKSUM_FAULT, 190 ) ;
    pCI->pSource1FrequencyConfigFault = pAddHardwareComponent( pCI->pFaultManager, "Downlink Frequency Configuration", AVI_REASON_DOWNLINK_FREQUENCY_CONFIG_FAULT, 105 ) ;
    pCI->pSource2FrequencyConfigFault = pAddHardwareComponent( pCI->pFaultManager, "Uplink Frequency Configuration", AVI_REASON_UPLINK_FREQUENCY_CONFIG_FAULT, 105 ) ;
    pCI->pReaderConfigurationFault = pAddHardwareComponent( pCI->pFaultManager, "Reader Configuration", AVI_REASON_READER_CONFIGURATION_FAULT, 120 ) ;
    /*
     * Allocate periodic statusing timer
     */
    pCI->pStatusTimer = pAllocateTimer( pCI->pMultiTimer, 0, pCI->pCfg->uwStatusInterval, vStatusTimerHandler, pCI ) ;
    pCI->pModeChangeTimeout = pAllocateTimer( pCI->pMultiTimer, 0, 1000, vModeChangeTimeoutHandler, pCI ) ;
    /*
     * Allocate timer for initialization operation timeout
     */
    pCI->pOperationTimeout = pAllocateTimer( pCI->pMultiTimer, 0, pCI->pCfg->uwOperationTimeout, vOperationTimeoutHandler, pCI ) ;
    vSetOpState( pCI, OpState_Initializing ) ;
    /*
     * Allocate timer for 1 second tick timer, which counts down reader time resync timer.
     */
    pCI->pTimerResyncTick = pAllocateTimer( pCI->pMultiTimer, 0, 100, vReaderTimeResyncTimerHandler, pCI ) ;
    vStartTimer( pCI->pTimerResyncTick ) ;
    /*
     * Clear out all fault conditions, device must re-report any current faults.
     */
    vClearAllFaults( pCI->pFaultManager ) ;
    /* 
     * Post-process configuration items
     *
     * Convert frequencies to PLL counter values
     */
    if ( strlen( pCI->pCfg->sSource1Frequency ) > 0 ) {
        if ( bSetFrequencyInMHz( pCI ) ) {
            if ( bConvertFrequencyToFrequencyControl( pCI, 
                pCI->pCfg->sSource1Frequency, &pCI->uwSource1FrequencyControl ) ) {
            }
            else {
                CS_LPRINTF( "Source 1 frequency (\"%s\") is not valid.\n", pCI->pCfg->sSource1Frequency ) ;
                vDeclareFault( pCI->pSource1FrequencyConfigFault ) ;
            }
        }
        else {
            if ( bConvertFrequencyToABCounters( pCI, pCI->pCfg->sSource1Frequency, 
                &pCI->pCfg->ucSource1ACounter, &pCI->pCfg->ucSource1BCounter ) ) {
            }
            else {
                CS_LPRINTF( "Source 1 frequency (\"%s\") is not valid.\n", pCI->pCfg->sSource1Frequency ) ;
                vDeclareFault( pCI->pSource1FrequencyConfigFault ) ;
            }
        }
    }
    else {
        if ( ( pCI->pCfg->ucSource1ACounter != 0xFF ) && ( pCI->pCfg->ucSource1BCounter != 0xFF ) ) {
            if ( pCI->bLogActivity ) {
                CS_LPRINTF( "Source 1 frequency was not specified, using PLL counter values 0x%02x, 0x%02x.\n",
                    pCI->pCfg->ucSource1ACounter, pCI->pCfg->ucSource1BCounter ) ;
            }
        }
        else {
            if ( pCI->bLogActivity ) {
                CS_LPRINTF( "Source 1 frequency was not specified in the configuration.\n" ) ;
            }
            vDeclareFault( pCI->pSource1FrequencyConfigFault ) ;
        }
    }
    if ( strlen( pCI->pCfg->sSource2Frequency ) > 0 ) {
        if ( bSetFrequencyInMHz( pCI ) ) {
            if ( bConvertFrequencyToFrequencyControl( pCI, 
                pCI->pCfg->sSource2Frequency, &pCI->uwSource2FrequencyControl ) ) {
            }
            else {
                CS_LPRINTF( "Source 2 frequency (\"%s\") is not valid.\n", pCI->pCfg->sSource2Frequency ) ;
                vDeclareFault( pCI->pSource2FrequencyConfigFault ) ;
            }
        }
        else {
            if ( bConvertFrequencyToABCounters( pCI, pCI->pCfg->sSource2Frequency, 
                &pCI->pCfg->ucSource2ACounter, &pCI->pCfg->ucSource2BCounter ) ) {
            }
            else {
                CS_LPRINTF( "Source 2 frequency (\"%s\") is not valid.\n", pCI->pCfg->sSource2Frequency ) ;
                vDeclareFault( pCI->pSource2FrequencyConfigFault ) ;
            }
        }
    }
    else {
        if ( ( pCI->pCfg->ucSource2ACounter != 0xFF ) && ( pCI->pCfg->ucSource2BCounter != 0xFF ) ) {
            if ( pCI->bLogActivity ) {
                CS_LPRINTF( "Source 2 frequency was not specified, using PLL counter values 0x%02x, 0x%02x.\n",
                    pCI->pCfg->ucSource2ACounter, pCI->pCfg->ucSource2BCounter ) ;
            }
        }
        else {
            if ( pCI->bLogActivity ) {
                CS_LPRINTF( "Source 2 frequency was not specified in the configuration.\n" ) ;
            }
            vDeclareFault( pCI->pSource2FrequencyConfigFault ) ;
        }
    }
    pCI->ulClientMessagesReceived = 0 ;
    pCI->ulClientMessagesSent = 0 ;
    
    vCompileSeGoWriteDataConfiguration( pCI ) ;
    /*
     * Buffered Tags
     */
    pCI->ucRequestedBufferedTransactionMode = 0 ;
    pCI->ulBufferedTransactions = 0 ;
    pCI->bEnableBufferingOnCommFailure = pCI->pCfg->bClientSupportsBufferedTags ;
    /*
     * Initialize Firmware Download features
     */
    pCI->pFirmwareQueue = pCreateObjectQueue( pCI->pCfg->ucFirmwarePrefetchBuffers ) ;
    /*
     * Trace/Debug support disabled by default
     */
    pCI->bTraceDebugChannelEnabled = FALSE ;
    /*
     * Create command groups
     */
    pCI->pCommandGroupList = pCreateObjectList( MPI6000_MAX_COMMAND_INTERFACES ) ;    

    bAddObjectToList( pCI->pCommandGroupList, 
        pCreateCommandGroupInterface( pCI, "System Interface Group", 
            CGI_SystemInterface, uwSystemInterfaceGroupInitializer ) ) ;

    bAddObjectToList( pCI->pCommandGroupList,
        pCreateCommandGroupInterface( pCI, "Digital I/O Group",
            CGI_DigitalIo, uwDigitalIoGroupInitializer ) ) ;

    bAddObjectToList( pCI->pCommandGroupList,
        pCreateCommandGroupInterface( pCI, "Mode Command Group",
            CGI_ModeCommand, uwModeCommandGroupInitializer ) ) ;
            
    bAddObjectToList( pCI->pCommandGroupList,
        pCreateCommandGroupInterface( pCI, "Tag Configuration Group",
            CGI_TagTransactionConfiguration, uwTagConfigurationGroupInitializer ) ) ;

    bAddObjectToList( pCI->pCommandGroupList,
        pCreateCommandGroupInterface( pCI, "RF Transceiver Group",
            CGI_RfTransceiver, uwRfTransceiverGroupInitializer ) ) ;

    bAddObjectToList( pCI->pCommandGroupList,
        pCreateCommandGroupInterface( pCI, "Diagnostic Group",
            CGI_Diagnostic, uwDiagnosticInterfaceGroupInitializer ) ) ;    
}
