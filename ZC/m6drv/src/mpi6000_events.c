#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_events.c - MPI6000 driver event processing functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*   This file contains functions which implement a state machine to
*   initialize the reader and send configuration commands.
*
*+  Revision History:
*       1-May-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_ITransport.h"
#include "mpi6000_udptransport.h"
#include "mpi6000_serialtransport.h"

#include "mpi6000_groupinterface.h"

#include "mpi6000_interface.h"
#include "mpi6000_systeminterface.h"
#include "mpi6000_modecommand.h"
#include "mpi6000_tagconfiguration.h"
#include "mpi6000_firmwaredownload.h"
#include "mpi6000_events.h"

void
vUnexpectedEvent(
    CommandInterface    *pCI,
    OpEvent             eOpEvent
) {
    CS_LPRINTF( "Unexpected %s operational event while in %s state.\n", 
        sOpEvent( pCI, eOpEvent ), sOpState( pCI, pCI->eOpState ) ) ;
}

void
vEnterNewStateWithTimeoutEvent(
    CommandInterface    *pCI,
    OpState             eNewState,
    ULONGWORD           ulTimeout,
    OpEvent             eTimeoutEvent
) {
    vAdjustTimer( pCI->pOperationTimeout, ulTimeout ) ;   
    vStartTimer( pCI->pOperationTimeout ) ; 
    vSetOpState( pCI, eNewState ) ;
    pCI->eTimeoutOpEvent = eTimeoutEvent ;
}

void
vDeclareOperationalEvent(
    CommandInterface    *pCI,
    OpEvent             eOpEvent
) {
    if ( pCI->bLogActivity ) {
        CS_LPRINTF( "%s event while in %s state.\n", sOpEvent( pCI, eOpEvent ), sOpState( pCI, pCI->eOpState ) ) ;
    }
    switch ( eOpEvent ) {
        case OpEvent_CommunicationFailure : {
            /*
             * Declare a commnications fault.
             */
            if ( bGetFaultState( pCI->pDeviceCommunications ) ) {
                vDeclareFault( pCI->pDeviceCommunications ) ;
            }
            /*
             * Stop all periodic messaging to the reader until communications
             * have been reestablished.
             */
            vCancelTimer( pCI->pStatusTimer ) ;
            vCancelTimer( pCI->pOperationTimeout ) ;
            
            /*
             * Reader may need to be re-initialized when comms restored.
             */
            pCI->bReaderStateIsKnown = FALSE ;
            pCI->ulBufferedTransactions = 0 ;
            
            /*
             * Start pinging reader.
             */
            vDeclareOperationalEvent( pCI, OpEvent_CommResponseTimeout ) ;
            break ;
        }
        case OpEvent_CommResponseTimeout : {
            /*
             * Clear out any messages in the outgoing queues before trying again.
             */
            vMpi6000DatalinkReset( pCI ) ;
            
            /*
             * Ping the reader with a harmless message.
             */
            vSendSystemIdentifyCommand( pCI ) ;
            
            /*
             * Wait for a response from the reader, or a timeout.
             */
            vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingCommunication, pCI->pCfg->uwCommPollInterval, OpEvent_CommResponseTimeout ) ;            
            break ;
        }
        case OpEvent_CommResponseReceived : {
            /*
             * Reader has responded, clear communications fault.
             */          
            vClearFault( pCI->pDeviceCommunications ) ;
            /*
             * Proceed with initialization (for now)
             */
            if ( pCI->pCfg->bEnableStartupStateMachine ) {
                if ( pCI->pCfg->bWarmStartEnabled ) {
                    /*
                    * Take the state machine out of Purge state before issuing any commands.
                    */
                    vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingSetIpAddressCommandCompletion, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;             
                    /*
                    * If a custom reader acknowledge timeout was specified, tell the reader.
                    */
                    if ( pCI->pCfg->uwReaderAckTimeout != 0 ) {
                        vSetDataAcknowledgeTimeoutPeriod( pCI, pCI->pCfg->uwReaderAckTimeout ) ;
                    }
                    if ( pCI->pCfg->sIpAddress != NULL ) {
                        vSetIpAddress( pCI ) ;
                    }
                    else {
                        CS_LPRINTF( "LC IP address not specified in configuration, getting default IP address from reader.\n" ) ;
                        vGetIpAddress( pCI ) ;
                    }
                }
                else {
                    /*
                     * Warm start procedure is disabled, reset the reader before initializing it.
                     */
                    vDeclareOperationalEvent( pCI, OpEvent_Reset ) ;
                }
            }
            else {
                CS_LPRINTF( "Startup State Machine is disabled.\n" ) ;
            }
            break ;
        }
        case OpEvent_StartingReaderInterrogation : {
            /*
             * Start inquiring about the current reader configuration
             */
            pCI->bConfigurationIsDifferent = FALSE ;
     
            if ( pCI->bConfigurationChangesPending ) {
                pCI->ucConfigurationRetryCount = 0 ;
                pCI->bConfigurationChangesPending = FALSE ;
            }
                
            if ( bSetFrequencyInMHz( pCI ) ) {
                vSendGetFrequencyInMHzCommand( pCI, 0 ) ;
                vSendGetFrequencyInMHzCommand( pCI, 1 ) ;
            }
            else {
                vRequestFrequency( pCI, 0 ) ;
                vRequestFrequency( pCI, 1 ) ;
            }

            /*
             * Get Attenuations (for each protocol)
             */
            if ( pCI->pCfg->bReaderSupportsAllegro ) {
                vSendGetRfAttenuationCommand( pCI, Allegro_Protocol ) ;
            }
            if ( pCI->pCfg->bReaderSupportsSeGo ) {
                vSendGetRfAttenuationCommand( pCI, SeGo_Protocol ) ;
            }
            if ( pCI->pCfg->bReaderSupportsCvisn ) {
                vSendGetRfAttenuationCommand( pCI, Cvisn_Protocol ) ;
            }
            if ( pCI->pCfg->bReaderSupportsIag ) {
                vSendGetRfAttenuationCommand( pCI, Iag_Protocol ) ;                
            }
            if ( pCI->pCfg->bReaderSupportsTitle21 ) {
                vSendGetRfAttenuationCommand( pCI, Title21_Protocol ) ;
            }
            if ( pCI->pCfg->bReaderSupportsAta ) {
                vSendGetRfAttenuationCommand( pCI, Ata_Protocol ) ;
            }

            /*
             * Get Data Detect (for each protocol)
             */
            if ( pCI->pCfg->bReaderSupportsAllegro ) {
                vSendGetDataDetectCommand( pCI, Allegro_Protocol ) ;
            }
            if ( pCI->pCfg->bReaderSupportsSeGo ) {
                vSendGetDataDetectCommand( pCI, SeGo_Protocol ) ;
            }            
            if ( pCI->pCfg->bReaderSupportsCvisn ) {
                vSendGetDataDetectCommand( pCI, Cvisn_Protocol ) ;
            }
            if ( pCI->pCfg->bReaderSupportsIag ) {
                vSendGetDataDetectCommand( pCI, Iag_Protocol ) ;
            }
            if ( pCI->pCfg->bReaderSupportsTitle21 ) {
                vSendGetDataDetectCommand( pCI, Title21_Protocol ) ;
            }
            if ( pCI->pCfg->bReaderSupportsAta ) {
                vSendGetDataDetectCommand( pCI, Ata_Protocol ) ;
            }
            
            /*
             * Get Line Loss 
             */
            vSendGetLineLossCommand( pCI ) ;
            vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingRfSettings, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;
            break ;
        }
        case OpEvent_RfSettingsReported : {
            /*
             * SeGo
             */
            if ( pCI->pCfg->bReaderSupportsSeGo ) {
                if ( pCI->pCfg->ucSeGoProtocolSlot != 0xFF ) {
                    vSendGetProtocolSlotCommand( pCI, SeGo_Protocol ) ;
                }
            }

            /*
             * IAG
             */
            if ( pCI->pCfg->bReaderSupportsIag ) {
                vSendGetIagLocalWindowTimeoutCommand( pCI ) ;
                vSendGetIagSlotCommand( pCI ) ;
            }

            /*
             * Check number of antennas selected
             */
            if ( pCI->pCfg->ucNumberOfAntennas != 0xFF ) {
                /*
                 * This command code is overloaded with the IAG Set IAG Slot command.
                 */
                if ( !pCI->pCfg->bReaderSupportsIag ) {
                    vSendGetAntennaMuxCommand( pCI ) ;
                }
            }

            /*
             * If a TDM synchronization period has been configured
             */
            if ( pCI->pCfg->uwTdmSynchronizationPeriod != 0 ) {
                /*
                 * Send the Get TDM Parameters command
                 */
                vSendGetTDMParametersCommand( pCI ) ;
            }
            else {
                /*
                 * Send the Get Master/Slave Mode command
                 */
                vSendGetMasterSlaveModeCommand( pCI ) ;
            }

            /*
             * Get TDM Parameters / Get Master/Slave Mode command is used to synchronize this group.
             */
            vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingTagConfigurationSettings, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;
            break ;
        }
        case OpEvent_TagConfigurationSettingsReported : {
            /*
             * Get Retry and Seen Counts for all protocols.
             */
            if ( pCI->pCfg->bReaderSupportsAllegro ) {
                vSendGetRetryCountCommand( pCI, Allegro_Protocol, 9 ) ;
                vSendGetRetryCountCommand( pCI, Allegro_Protocol, 10 ) ;
                vSendGetSeenCountCommand( pCI, Allegro_Protocol ) ;
            }
            
            if ( pCI->pCfg->bReaderSupportsSeGo ) {
                vSendGetRetryCountCommand( pCI, SeGo_Protocol, 10 ) ;
                if ( pCI->pCfg->uwSeGoSeenFrameCounter != 0 ) {
                    vSendGetSeenCountCommand( pCI, SeGo_Protocol ) ;
                }

                if ( pCI->pCfg->uwNeoSeenFrameCounter != 0 ) {
                    vSendGetNeoSeenCountCommand( pCI, SeGo_Protocol ) ;
                }

                if ( pCI->pCfg->ucSeGoPage1RetryCount != 0 ) {
                    vSendGetRetryCountCommand( pCI, SeGo_Protocol, 1 ) ;
                }

                if ( pCI->pCfg->ucSeGoPage2RetryCount != 0 ) {
                    vSendGetRetryCountCommand( pCI, SeGo_Protocol, 2 ) ;
                }

                if ( pCI->pCfg->ucSeGoWriteAddress != 0 ) {
                    vSendGetSeGoWriteDataCommand( pCI ) ;
                }

                if ( pCI->pCfg->ucSeGoSlot != 0xFF ) {
                    vSendGetSeGoSlotCommand( pCI ) ;
                }
            }
            
            if ( pCI->pCfg->bReaderSupportsCvisn ) {
                vSendGetSeenCountCommand( pCI, Cvisn_Protocol ) ;
            }
            
            if ( pCI->pCfg->bReaderSupportsIag ) {
                vSendGetSeenCountCommand( pCI, Iag_Protocol ) ;
            }
            
            if ( pCI->pCfg->bReaderSupportsTitle21 ) {
                vSendGetRetryCountCommand( pCI, Title21_Protocol, 0 ) ;
                vSendGetSeenCountCommand( pCI, Title21_Protocol ) ;
            }
            
            if ( pCI->pCfg->bReaderSupportsAta ) {
                vSendGetSeenCountCommand( pCI, Ata_Protocol ) ;
            }

            if ( pCI->pCfg->ucRfControl != 0xFF ) {
                vSendGetRfControlCommand( pCI ) ;
            }

            /*
             * Use a Get Mode command to synchronize completion of all queued commands.
             */
            vSendGetModeCommand( pCI ) ;
            vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingModeCommandSettings, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;
            break ;
        }
        case OpEvent_ModeCommandSettingsReported : {
            /*
             * Mode Command is the last group to interrogate.
             */
            vDeclareOperationalEvent( pCI, OpEvent_ReaderInterrogationCompleted ) ;
            break ;
        }
        
        case OpEvent_ReaderInterrogationCompleted : {

            if ( pCI->bConfigurationChangesPending ) {
                /*
                 * Requested configuration parameters have been changed
                 * during the interrogation process.
                 *
                 * Repeat the interrogation until it can complete without
                 * the parameters being changed.
                 */
                if ( pCI->bLogActivity ) {
                    CS_LPRINTF( "Requested configuration has changed during reader interrogation, restarting interrogation.\n" ) ;
                }                
                pCI->ucConfigurationRetryCount = 0 ;
                pCI->bConfigurationVerifyInProgress = FALSE ;
                vDeclareOperationalEvent( pCI, OpEvent_StartingReaderInterrogation ) ;
                break ;
            }
            
            /*
             * If this is not the first pass...
             */
            if ( pCI->ucConfigurationRetryCount > 0 ) {
                /*
                 * ... and the configuration matches...
                 */
                if ( !pCI->bConfigurationIsDifferent ) {
                    /*
                     * Reader configuration matches requested parameters.
                     */
                    if ( pCI->bLogActivity ) {
                        CS_LPRINTF( "Configuration verified.\n" ) ;
                    }
                    pCI->bReaderStateIsKnown = TRUE ;
                    vDeclareOperationalEvent( pCI, OpEvent_ConfigurationVerified ) ;
                    break ;
                }
            
                if ( pCI->bLogActivity ) {
                    CS_LPRINTF( "Reader configuration does not match settings.\n" ) ;
                }
            }

            pCI->ucConfigurationRetryCount ++ ;
            if ( pCI->ucConfigurationRetryCount <= pCI->pCfg->ucConfigurationRetryLimit ) {
                if ( pCI->bLogActivity ) {
                    CS_LPRINTF( "Starting reader configuration (%u/%u).\n",
                        pCI->ucConfigurationRetryCount, pCI->pCfg->ucConfigurationRetryLimit ) ;
                }                        
                /*
                 * Configuration retry limit has not been reached, configure again.
                 */
                if ( pCI->uwCurrentMode != 0 ) {
                    /*
                     * Reader is active, stop reader before starting configuration
                     */
                    vSendSetModeCommand( pCI, 0 ) ;
                    vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingReaderIdle, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;                    
                }
                else {
                    /*
                     * Reader is not active, proceed directly to configuration steps.
                     */
                    vDeclareOperationalEvent( pCI, OpEvent_ReaderConfigurationStarting ) ;
                }
                break ;
            }
            else {
                if ( !pCI->pCfg->bSuppressErrorLogging ) {
                    CS_LPRINTF( "Reader will not accept configuration.\n" ) ;
                }
                
                pCI->bReaderStateIsKnown = FALSE ;
                pCI->ucConfigurationRetryCount = 0 ;

                /*
                 * Declare configuration fault if it has not already been done.
                 */
                if ( bGetFaultState( pCI->pReaderConfigurationFault ) ) {
                    vDeclareFault( pCI->pReaderConfigurationFault ) ;
                }

                /*
                 * Cancel any pending active mode changes.
                 */
                if ( pCI->bLogActivity ) {
                    CS_LPRINTF( "Requesting mode 0 in response to configuration failure.\n" ) ;
                }
                
                /*
                 * Mode change completed.
                 */
                pCI->bModeChangeInProgress = FALSE ;
                vCancelTimer( pCI->pModeChangeTimeout ) ;
                
                vRequestMode( pCI, 0 ) ;
                
                /*
                 * Give up trying to configure.
                 */
                vDeclareOperationalEvent( pCI, OpEvent_ReaderInitializationCompleted ) ;
            }
            break ;
        }
        
        case OpEvent_Reset : {
            
            pCI->bConfigurationInProgress = FALSE ;

            vCancelTimer( pCI->pStatusTimer ) ;
            vDeclareFault( pCI->pDeviceInitializing ) ;

            /*
             * Clear any configuration faults and force reader reconfiguration.
             */
            vReaderConfigurationChangeRequested( pCI ) ;

            /*
             * Clear out any messages in the outgoing queues before trying again.
             */
            vMpi6000DatalinkReset( pCI ) ;

            pCI->ulResetTime = ulGetCurrentTime() ;
            vSendReaderReset( pCI ) ;       //-- message transmitted without ack-wait or completion-wait

            /*
             * If the reader time is being maintained by the client then the
             * reader cannot be automatically placed back in the requested mode
             * when the reader has finished reseting.
             *
             * The client must re-request the mode when the status transitions to GOOD.
             */
            if ( pCI->pCfg->ulReaderTimeResyncInterval == 0 ) {
                pCI->uwRequestedMode = 0 ;
            }

            vEnterNewStateWithTimeoutEvent( pCI, OpState_Purging, pCI->pCfg->uwPurgeInterval, OpEvent_PurgeComplete ) ;
            break ;
        }
        case OpEvent_DataPurged : {
            /*
             * Data received from reader while purging.   No change to current state.
             */
            break ;
        }
        case OpEvent_PurgeComplete : {
            /*
             * Re-acquire communications with the reader before proceeding.
             */
            vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingCommunication, pCI->pCfg->uwCommPollInterval, OpEvent_CommResponseTimeout ) ;            
            vDeclareOperationalEvent( pCI, OpEvent_CommResponseTimeout ) ;
            break ;
        }        
        case OpEvent_SetIpAddressCommandCompleted : {
            if ( pCI->eOpState == OpState_AwaitingSetIpAddressCommandCompletion ) {
                vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingSetIpAddressCommandCompletion2, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;             
                if ( pCI->pCfg->sIpAddress != NULL ) {
                    vSetIpAddress( pCI ) ;
                }
                else {
                    vGetIpAddress( pCI ) ;
                }
            }
            else if ( pCI->eOpState == OpState_AwaitingSetIpAddressCommandCompletion2 ) {
                vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingSystemStartupStatus, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;             

                vSendGetFirmwareVersionNumbersCommand( pCI ) ;
                vSendGetSystemSerialNumberCommand( pCI ) ;
                vSendSystemIdentifyCommand( pCI ) ;
                
                if ( pCI->pCfg->bReaderSupportsBuffering ) {
                    /*
                     * Find out if there are any buffered transactions.
                     */
                    vRequestNumberOfBufferedTransactions( pCI ) ;
                }

                /*
                 * Perform one-time configuration of non-dynamically
                 * configurable options.
                 *
                 * These values are only set once upon the establishment
                 * of communications and are not checked during the
                 * reader interrogation cycle.
                 */
                
                /*
                 * If external interrupt support is enabled, then
                 * initialize the parameters.
                 */
                //if ( pCI->pCfg->uwExternalInterruptLeadTime != 0xFFFF ) {
                //    vSendSetExternalInterruptControlCommand( pCI,
                //        pCI->pCfg->uwExternalInterruptLeadTime,
                //        pCI->pCfg->uwExternalInterruptLagTime,
                //        pCI->pCfg->ucExternalInterruptPolarity,
                //        pCI->pCfg->ucExternalInterruptEventMode ) ;
                //}
                //
                /*
                 * Synchronize completion
                 */
                vRequestSystemStartupStatus( pCI ) ;
            }
            break ;
        }
        case OpEvent_SystemStartupStatusReported : {
            if ( pCI->eOpState == OpState_AwaitingSystemStartupStatus ) {
                
                if ( pCI->ulDigBrdApplicationFirmwareVersion != 0 ) {
                    /*
                     * Get complete diagnostic status
                     */
                    if ( pCI->pCfg->bReaderSupportsDiagnostics ) {
                        vRequestDiagnosticStatus( pCI ) ;
                        vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingDiagnosticStatus, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;
                    }
                    else {
                        vDeclareOperationalEvent( pCI, OpEvent_DiagnosticStatusReported ) ;
                    }
                }
                else {
                    CS_LPRINTF( "No application firmware is loaded.\n" ) ;
                    /*
                     * If a firmware checksum fault has not been declared by
                     * the reader then declare it now.
                     */
                    if ( bGetFaultState( pCI->pApplicationFirmwareChecksumFault ) ) {
                        vDeclareFault( pCI->pApplicationFirmwareChecksumFault ) ;
                    }
                    /*
                     * Stay in this state waiting for a firmware download request
                     * from the maintenance client.
                     */
                    vCancelTimer( pCI->pOperationTimeout ) ;
                    /*
                     * Periodically poll the reader in order to detect reader
                     * reboots and disconnections.
                     */
                    vStartTimer( pCI->pStatusTimer ) ;
                }
            }
            break ;
        }
        case OpEvent_DiagnosticStatusReported : {
            /*
             * Find out what mode the reader is in.
             */
            vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingActiveModeStatus, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;
            vSendGetModeCommand( pCI ) ;
            break ;
        }
        case OpEvent_ActiveModeStatusReported : {
            if ( pCI->pCfg->bWarmStartEnabled ) {
                vDeclareOperationalEvent( pCI, OpEvent_ReaderInitializationCompleted ) ;
            }
            else {
                if ( pCI->uwCurrentMode != 0 ) {
                    vSendSetModeCommand( pCI, 0 ) ;
                    vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingReaderIdle, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;                
                }
                else {
                    vDeclareOperationalEvent( pCI, OpEvent_ReaderInitializationCompleted ) ;
                }
            }
            break ;
        }
        case OpEvent_ReaderInitializationCompleted : {
            pCI->ulInitializationCount ++ ;
            vCancelTimer( pCI->pOperationTimeout ) ;
            
            if ( pCI->uwCurrentMode == 0 ) {
                vSetOpState( pCI, OpState_Ready ) ;
            }
            else {
                vSetOpState( pCI, OpState_Reading ) ;
            }
            
            vClearFault( pCI->pDeviceInitializing ) ;
            vClearFault( pCI->pDeviceInitializationFailure ) ;
            
            vStartTimer( pCI->pStatusTimer ) ;         

            vCheckForPendingModeChangeInitiation( pCI ) ;
            break ;
        }
        case OpEvent_ReaderConfigurationStarting : {
            vCancelTimer( pCI->pStatusTimer ) ;
            /*
             * Send RF configuration commands
             */
            pCI->bConfigurationInProgress = TRUE ;
            pCI->bConfigurationChangesPending = FALSE ;
            pCI->bConfigurationVerifyInProgress = FALSE ;
            /*
             * Set RF Source.
             *
             * The RF source must be specified prior to setting the attenuations.
             *
             * It is only necessary to set the source control for SeGo if the RF uplink needs to
             * use the RF downlink frequency.   For readers which do not support setting the source
             * make sure to configure this value to zero.
             */
            if ( pCI->pCfg->bReaderSupportsSeGo ) {
                if ( pCI->pCfg->ucSeGoSourceControl != 0 ) {
                    vSendUplinkSourceControl( pCI, SeGo_Protocol, pCI->pCfg->ucSeGoSourceControl ) ;
                }
            }
            
            /*
             * Set Frequencies
             */
            if ( bSetFrequencyInMHz( pCI ) ) {
                vSendSetFrequencyInMHzCommand( pCI, 0, pCI->uwSource1FrequencyControl ) ;
                vSendSetFrequencyInMHzCommand( pCI, 1, pCI->uwSource2FrequencyControl ) ;
            }
            else {
                vSendFrequency( pCI, 0, pCI->pCfg->ucSource1ACounter, pCI->pCfg->ucSource1BCounter ) ;
                vSendFrequency( pCI, 1, pCI->pCfg->ucSource2ACounter, pCI->pCfg->ucSource2BCounter ) ;
            }
            /*
             * Set Attenuations
             */
            if ( pCI->pCfg->bReaderSupportsAllegro ) {
                vSendRfAttenuation( pCI, Allegro_Protocol, pCI->pCfg->ucAllegroUplinkAttenuation, pCI->pCfg->ucAllegroDownlinkAttenuation ) ;
            }
            if ( pCI->pCfg->bReaderSupportsSeGo ) {
                vSendRfAttenuation( pCI, SeGo_Protocol, pCI->pCfg->ucSeGoUplinkAttenuation, pCI->pCfg->ucSeGoDownlinkAttenuation ) ;
            }
            if ( pCI->pCfg->bReaderSupportsCvisn ) {
                vSendRfAttenuation( pCI, Cvisn_Protocol, pCI->pCfg->ucCvisnUplinkAttenuation, pCI->pCfg->ucCvisnDownlinkAttenuation ) ;
            }
            if ( pCI->pCfg->bReaderSupportsIag ) {
                vSendRfAttenuation( pCI, Iag_Protocol, pCI->pCfg->ucIagUplinkAttenuation, pCI->pCfg->ucIagDownlinkAttenuation ) ;                
            }
            if ( pCI->pCfg->bReaderSupportsTitle21 ) {
                vSendRfAttenuation( pCI, Title21_Protocol, pCI->pCfg->ucTitle21UplinkAttenuation, pCI->pCfg->ucTitle21DownlinkAttenuation ) ;
            }
            if ( pCI->pCfg->bReaderSupportsAta ) {
                vSendRfAttenuation( pCI, Ata_Protocol, pCI->pCfg->ucAtaUplinkAttenuation, pCI->pCfg->ucAtaDownlinkAttenuation ) ;
            }
            
            /*
             * Set Data Detect
             */
            if ( pCI->pCfg->bReaderSupportsAllegro ) {
                vSendDataDetect( pCI, Allegro_Protocol, pCI->pCfg->ucAllegroDataDetectValue ) ;
            }
            if ( pCI->pCfg->bReaderSupportsSeGo ) {
                vSendDataDetect( pCI, SeGo_Protocol, pCI->pCfg->ucSeGoDataDetectValue ) ;
            }            
            if ( pCI->pCfg->bReaderSupportsCvisn ) {
                vSendDataDetect( pCI, Cvisn_Protocol, pCI->pCfg->ucCvisnDataDetectValue ) ;
            }
            if ( pCI->pCfg->bReaderSupportsIag ) {
                vSendDataDetect( pCI, Iag_Protocol, pCI->pCfg->ucIagDataDetectValue ) ;
            }
            if ( pCI->pCfg->bReaderSupportsTitle21 ) {
                vSendDataDetect( pCI, Title21_Protocol, pCI->pCfg->ucTitle21DataDetectValue ) ;
            }
            if ( pCI->pCfg->bReaderSupportsAta ) {
                vSendDataDetect( pCI, Ata_Protocol, pCI->pCfg->ucAtaDataDetectValue ) ;    
            }
            
            /*
             * Set Line Loss
             */
            vSendLineLoss( pCI, pCI->pCfg->ucLineLoss ) ;

            vRequestRfTransceiverStatus( pCI ) ;
            vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingRfTransceiverStatus, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;
            break ;
        }
        case OpEvent_RfTransceiverStatusReported : {
            if ( pCI->eOpState == OpState_AwaitingRfTransceiverStatus ) {
                /*
                 * Set Reader Time and Date if periodic time updates are configured.
                 */
                if ( pCI->pCfg->ulReaderTimeResyncInterval > 0 ) {
                    vSetReaderToCurrentSystemTime( pCI ) ;
                }
                /*
                 * If reader supports transaction buffering, 
                 * find out if there are buffered transactions.
                 */
                if ( pCI->pCfg->bReaderSupportsBuffering ) {
                    /*
                     * Find out if there are any buffered transactions.
                     */
                    vRequestNumberOfBufferedTransactions( pCI ) ;
                    /*
                     * Enable automatic transaction buffering in the event of
                     * a communications failure, but only if the client supports
                     * buffered transactions.
                     */
                    vSendSetSwitchBufferedTransactionModeEnableCommand( pCI, pCI->bEnableBufferingOnCommFailure ) ;
                }

                /*
                 * Append Time Stamp to all tag related event messages (except timeouts)
                 */
                vSendAsychronousResponseAppendDataControl( pCI, TRUE ) ;

                /*
                 * Set Protocol Slot
                 */
                if ( pCI->pCfg->bReaderSupportsSeGo ) {
                    if ( pCI->pCfg->ucSeGoProtocolSlot != 0xFF ) {
                        vSendSetProtocolSlotCommand( pCI, SeGo_Protocol, pCI->pCfg->ucSeGoProtocolSlot ) ;
                    }
                }

                /*
                 * If a TDM synchronization period has been configured
                 */
                if ( pCI->pCfg->uwTdmSynchronizationPeriod != 0 ) {
                    /*
                     * Send the TDM Parameters
                     */
                    vSendTDMParameters( pCI ) ;
                }
                else {
                    /*
                     * Otherwise set the Master/Slave Mode
                     */
                    vSendSetMasterSlaveModeCommand( pCI ) ;
                }

                /*
                 * Allegro
                 */
                if ( pCI->pCfg->ucAllegroDutyCycle != 0x80 ) {
                    vSendSetDutyCycleCommand( pCI, Allegro_Protocol, 0, pCI->pCfg->ucAllegroRxLength, pCI->pCfg->ucAllegroDutyCycle ) ;
                }
                /*
                 * SeGo
                 */
                if ( pCI->pCfg->ucSeGoDutyCycle != 0x80 ) {
                    vSendSetDutyCycleCommand( pCI, SeGo_Protocol, 0, pCI->pCfg->ucSeGoRxLength, pCI->pCfg->ucSeGoDutyCycle ) ;
                }
                /*
                 * CVISN
                 */
                if ( pCI->pCfg->bReaderSupportsCvisn ) {
                    if ( pCI->pCfg->ucCvisnFcmDutyCycle != 0x80 ) {
                        vSendSetDutyCycleCommand( pCI, Cvisn_Protocol, 0, pCI->pCfg->ucCvisnFcmRxLength, pCI->pCfg->ucCvisnFcmDutyCycle ) ; 
                    }
                    if ( pCI->pCfg->ucCvisnPreambleDutyCycle != 0x80 ) {
                        vSendSetDutyCycleCommand( pCI, Cvisn_Protocol, 1, pCI->pCfg->ucCvisnPreambleRxLength, pCI->pCfg->ucCvisnPreambleDutyCycle ) ;
                    }
                    if ( pCI->pCfg->ucCvisnNormalDutyCycle != 0x80 ) {
                        vSendSetDutyCycleCommand( pCI, Cvisn_Protocol, 2, pCI->pCfg->ucCvisnNormalRxLength, pCI->pCfg->ucCvisnNormalDutyCycle ) ;
                    }
                }
                /*
                 * IAG
                 */
                if ( pCI->pCfg->bReaderSupportsIag ) {
                    vSendIagLocalWindowTimeout( pCI, pCI->pCfg->uwIagLocalWindowTimeout ) ;
                    vSendIagSlot( pCI, pCI->pCfg->ucIagDownlinkSlot ) ;
                    if ( pCI->pCfg->ucIagDutyCycle != 0x80 ) {
                        vSendSetDutyCycleCommand( pCI, Iag_Protocol, 0, pCI->pCfg->ucIagRxLength, pCI->pCfg->ucIagDutyCycle ) ;
                    }
                }
                /*
                 * Title 21
                 */
                if ( pCI->pCfg->bReaderSupportsTitle21 ) {
                    if ( pCI->pCfg->ucTitle21DutyCycle != 0x80 ) {
                        vSendSetDutyCycleCommand( pCI, Title21_Protocol, 0, pCI->pCfg->ucTitle21RxLength, pCI->pCfg->ucTitle21DutyCycle ) ;
                    }
                }

                /*
                 * Select Correct Antenna(s)
                 */
                if ( pCI->pCfg->ucNumberOfAntennas != 0xFF ) {
                    vSendSetAntennaMuxCommand( pCI, pCI->pCfg->ucNumberOfAntennas ) ;
                }

                /*
                 * Use a Get Append Data control command to synchronize
                 * completion of all queued commands.
                 */
                vRequestAsynchronousResponseAppendDataControl( pCI ) ;                                
                vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingTagConfigurationStatus, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;
            }
            break ;
        }
        case OpEvent_TagConfigurationStatusReported : {
            if ( pCI->eOpState == OpState_AwaitingTagConfigurationStatus ) {
                /*
                 * Send Mode Command Group configuration commands
                 * 
                 * Allegro
                 */
                if ( pCI->pCfg->bReaderSupportsAllegro ) {
                    vSendSetRetryCountCommand( pCI, Allegro_Protocol,  9, pCI->pCfg->ucAllegroPage9RetryCount ) ;
                    vSendSetRetryCountCommand( pCI, Allegro_Protocol, 10, pCI->pCfg->ucAllegroPage10RetryCount ) ;
                    vSendSetSeenCountCommand( pCI, Allegro_Protocol, pCI->pCfg->uwAllegroSeenFrameCounter, pCI->pCfg->uwAllegroUniquenessCounter ) ;
                }
                /*
                 * SeGo
                 */
                if ( pCI->pCfg->bReaderSupportsSeGo ) {
                    vSendSetRetryCountCommand( pCI, SeGo_Protocol, 10, pCI->pCfg->ucSeGoPage10RetryCount ) ;
                    
                    if ( pCI->pCfg->ucSeGoPage1RetryCount != 0 ) {
                        vSendSetRetryCountCommand( pCI, SeGo_Protocol, 1, pCI->pCfg->ucSeGoPage1RetryCount ) ;
                    }
                    
                    if ( pCI->pCfg->ucSeGoPage2RetryCount != 0 ) {
                        vSendSetRetryCountCommand( pCI, SeGo_Protocol, 2, pCI->pCfg->ucSeGoPage2RetryCount ) ;                    
                    }
                    
                    if ( pCI->pCfg->ucSeGoSlot != 0xFF ) {
                        vSendSetSeGoSlotCommand( pCI, pCI->pCfg->ucSeGoSlot ) ;
                    }

                    if ( pCI->pCfg->uwSeGoSeenFrameCounter != 0 ) {
                        vSendSetSeenCountCommand( pCI, SeGo_Protocol, pCI->pCfg->uwSeGoSeenFrameCounter, pCI->pCfg->uwSeGoUniquenessCounter ) ;
                    }

                    if ( pCI->pCfg->uwNeoSeenFrameCounter != 0 ) {
                        vSendSetNeoSeenCountCommand( pCI, SeGo_Protocol, pCI->pCfg->uwNeoSeenFrameCounter, pCI->pCfg->uwSeGoUniquenessCounter ) ;
                    }

                    /*
                     * Send SeGo Write Data parameters
                     */                    
                    if ( pCI->pCfg->ucSeGoWriteAddress != 0 ) {
                        vSendSetSeGoWriteDataCommand( pCI, &pCI->SeGoWriteDataMsg ) ;
                    }
                }
                /*
                 * CVISN
                 */
                if ( pCI->pCfg->bReaderSupportsCvisn ) {
                    vSendSetSeenCountCommand( pCI, Cvisn_Protocol, pCI->pCfg->uwCvisnSeenFrameCounter, pCI->pCfg->uwCvisnUniquenessCounter ) ;
                }
                /*
                 * IAG
                 */
                if ( pCI->pCfg->bReaderSupportsIag ) {
                    vSendIagWriteDataCommand( pCI, pCI->pCfg->ucIagAgencyId, pCI->pCfg->ucIagPlazaId, pCI->pCfg->ucIagLaneId ) ;
                    vSendSetSeenCountCommand( pCI, Iag_Protocol, pCI->pCfg->uwIagSeenFrameCounter, pCI->pCfg->uwIagUniquenessCounter ) ;
                }
                /*
                 * Title 21 
                 */
                if ( pCI->pCfg->bReaderSupportsTitle21 ) {
                    vSendSetRetryCountCommand( pCI, Title21_Protocol, 0, pCI->pCfg->ucTitle21RetryCount ) ;
                    vSendSetSeenCountCommand( pCI, Title21_Protocol, pCI->pCfg->uwTitle21SeenFrameCounter, pCI->pCfg->uwTitle21UniquenessCounter ) ;
                }
                /*
                 * ATA
                 */
                if ( pCI->pCfg->bReaderSupportsAta ) {
                    vSendSetSeenCountCommand( pCI, Ata_Protocol, pCI->pCfg->uwAtaSeenFrameCounter, pCI->pCfg->uwAtaUniquenessCounter ) ;
                }
                
                /*
                 * Send last minute configuration commands specified in the configuation file, if any.
                 */
                vSendGenericConfigurationCommands( pCI ) ;

                /*
                 * Use a Get Mode command to synchronize completion of all queued commands.
                 */
                vSendGetModeCommand( pCI ) ;
                vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingModeCommandsCompletion, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;
            }
            break ;
        }
        case OpEvent_ModeCommandsCompleted : {
            if ( pCI->eOpState == OpState_AwaitingModeCommandsCompletion ) {
                /*
                 * If we need to set RF control
                 */
                if ( pCI->pCfg->ucRfControl != 0xFF ) {
                    /*
                     * Set Set RF Control and synchronize on the Get RF Control command
                     */
                    vSendSetRfControlCommand( pCI, pCI->pCfg->ucRfControl ) ;
                    vSendGetRfControlCommand( pCI ) ;
                    vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingRfControlStatus, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;
                }
                else {
                    /*
                     * Otherwise, go straight to Set Mode
                     */
                    vSendGetModeCommand( pCI ) ;
                    vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingModeCommandStatus, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;
                }
            }
            break ;
        }
        case OpEvent_RfControlStatusReported : {
            if ( pCI->eOpState == OpState_AwaitingRfControlStatus ) {
                /*
                 * Use a Get Mode command to synchronize completion of all queued commands.
                 */
                vSendGetModeCommand( pCI ) ;
                vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingModeCommandStatus, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;
            }
            break ;
        }
        case OpEvent_ModeCommandStatusReported : {
            vDeclareOperationalEvent( pCI, OpEvent_ReaderConfigurationCompleted ) ;
            break ;
        }
        case OpEvent_FirmwareDownloadPollTimeout : {
            CS_LPRINTF( "Firmware download failed to start before the timeout.\n" ) ;
            vDeclareOperationalEvent( pCI, OpEvent_FirmwareDownloadError ) ;
            break ;
        }
        case OpEvent_FirmwareDownloadStarting : {
            vEnterNewStateWithTimeoutEvent( pCI, OpState_DownloadingFirmware, pCI->pCfg->ulFirmwareDownloadTimeLimit, OpEvent_FirmwareDownloadError ) ;
            break ;
        }
        case OpEvent_FirmwareDownloadError : {
            CS_LPRINTF( "Firmware download timeout or error.\n" ) ;
            if ( ( pCI->eOpState == OpState_RequestingFirmwareDownload ) ||
                 ( pCI->eOpState == OpState_RebootingForFirmwareDownload ) ) {
                vFirmwareDownloadError( pCI, FIRMWARE_DOWNLOAD_STATUS_ERROR_START_TIMEOUT ) ;
            }
            else {
                vFirmwareDownloadError( pCI, FIRMWARE_DOWNLOAD_STATUS_ERROR_UNKNOWN ) ;
            }
            vDeclareOperationalEvent( pCI, OpEvent_Error ) ;
            break ;
        }
        case OpEvent_Timeout : {
            vDeclareOperationalEvent( pCI, OpEvent_Error ) ;
            break ;
        }
        case OpEvent_Error : {
            vDeclareFault( pCI->pDeviceInitializationFailure ) ;
            vDeclareOperationalEvent( pCI, OpEvent_CommunicationFailure ) ;
            break ;
        }
        case OpEvent_ReaderConfigurationCompleted : {

            pCI->bConfigurationInProgress = FALSE ;
            vCancelTimer( pCI->pOperationTimeout ) ;
            
            if ( pCI->bConfigurationChangesPending ) {
                /*
                 * Client requested a change to the configuration while the
                 * reader was being configured.
                 *
                 * Interrogate the reader again, maybe it matches.
                 */
                pCI->ucConfigurationRetryCount = 0 ;
                pCI->bConfigurationVerifyInProgress = FALSE ;
                vDeclareOperationalEvent( pCI, OpEvent_StartingReaderInterrogation ) ;
                break ;
            }
            
            if ( pCI->bConfigurationVerifyInProgress ) {
                /*
                 * Reader interrogation completed with a match or a
                 * retry limit reached.
                 */
                pCI->bConfigurationVerifyInProgress = FALSE ;

                if ( pCI->bReaderStateIsKnown ) {
                    vDeclareOperationalEvent( pCI, OpEvent_ConfigurationVerified ) ;
                }
            }
            else {
                /*
                 * Reader reconfiguration has completed.
                 */
                if ( pCI->pCfg->bVerifyReaderConfiguration ) {
                    /*
                     * Go back and verify that the reader can repeat back
                     * all of the settings put into it.
                     */
                    pCI->bConfigurationVerifyInProgress = TRUE ;
                    vDeclareOperationalEvent( pCI, OpEvent_StartingReaderInterrogation ) ;
                }
                else {
                    /*
                     * Configuration verification is not enabled.'
                     *
                     * Proceed as if it checked out OK.
                     */
                    if ( pCI->bLogActivity ) {
                        CS_LPRINTF( "Configuration verification is not enabled, assuming correct configuration.\n" ) ;
                    }
                    pCI->bReaderStateIsKnown = TRUE ;
                    vDeclareOperationalEvent( pCI, OpEvent_ConfigurationVerified )  ;
                }
            }

            break ;
        }
        case OpEvent_ConfigurationVerified : {
            /*
             * Configuration verified successfully. Clear any pending
             * configuration fault.
             */
            if ( !bGetFaultState( pCI->pReaderConfigurationFault ) ) {
                vClearFault( pCI->pReaderConfigurationFault ) ;
            }

            vStartTimer( pCI->pStatusTimer ) ;
            if ( ( pCI->uwRequestedMode != 0 ) && ( pCI->uwRequestedMode != pCI->uwCurrentMode ) ) {
                /*
                 * If the configuration was unchanged, the reader may still be running.
                 *
                 * If the requested mode is different, the reader must be stopped before the
                 * new mode is requested.
                 */
                if ( ( pCI->uwRequestedMode != 0 ) && ( pCI->uwCurrentMode != 0 ) ) {
                    if ( pCI->bLogActivity ) {
                        CS_LPRINTF( "Reader is still active after configuration verify and mode is changing.  Stopping reader.\n" ) ;
                    }
                    vSendSetModeCommand( pCI, 0 ) ;
                }
                
                /*
                 * Make sure that time and date are set before the mode command.
                 *
                 * If the resync interval is zero, it is assumed that the client wants to 
                 * set the reader time to some other time than the driver's platform time.
                 * In this case, the client is responsible for setting the reader's clock
                 * after communication has been established with the reader but before the
                 * the mode request command is issued.
                 */
                if ( pCI->pCfg->ulReaderTimeResyncInterval != 0 ) {
                    vSetReaderToCurrentSystemTime( pCI ) ;
                }
                
                /*
                 * Mode 7 in Allegro/SeGo is a E5 auto-GenAck mode that 
                 * requires that the Allegro Write Page 10 options be set
                 * prior to the mode command being issued.
                 */
                if ( pCI->pCfg->bReaderSupportsAllegro ) {
                    if ( pCI->uwRequestedMode == 7 ) {
                        vSendAllegroWritePage10wGenAckCommand( pCI, &pCI->AllegroWriteDataMsg ) ;
                    }
                }

                /*
                 * Place the reader in the desired mode.
                 */
                vSendSetModeCommand( pCI, (UCHAR) pCI->uwRequestedMode ) ;
                vEnterNewStateWithTimeoutEvent( pCI, OpState_AwaitingModeChange, pCI->pCfg->uwOperationTimeout, OpEvent_Timeout ) ;
            }
            else {
                vCancelTimer( pCI->pModeChangeTimeout ) ;
                pCI->bModeChangeInProgress = FALSE ;
                if ( pCI->uwCurrentMode != 0 ) {
                    vDeclareOperationalEvent( pCI, OpEvent_ReaderStarted ) ;
                }
                else {
                    vSetOpState( pCI, OpState_Ready ) ;
                }
            }
            break ;
        }
        case OpEvent_ReaderStarted : {

            if ( pCI->pCfg->bReaderSupportsBuffering ) {
                /*
                 * Set the desired transaction buffering mode
                 */                
                vSendSetBufferedTagTransactionMode( pCI, pCI->ucRequestedBufferedTransactionMode ) ;
                /*
                 * Set the desired buffering behavior on communication failure.
                 */            
                vSendSetSwitchBufferedTransactionModeEnableCommand( pCI, pCI->bEnableBufferingOnCommFailure ) ;
            }
            
            /*
             * Make sure the write data parameters are up to date.
             *
             * Some firmware versions require that the write data be specified after the
             * mode command transition has occurred.
             */
            if ( pCI->pCfg->bReaderSupportsAllegro ) {
                /*
                 * Mode 7 in Allegro/SeGo is a E5 auto-GenAck mode that 
                 * requires that the Allegro Write Page 10 options be set
                 * prior to the mode command being issued.
                 */
                if ( pCI->uwCurrentMode == 7 ) {
                    vSendAllegroWritePage10wGenAckCommand( pCI, &pCI->AllegroWriteDataMsg ) ;
                }
            }
            if ( pCI->pCfg->bReaderSupportsSeGo ) {
                if ( pCI->pCfg->ucSeGoWriteAddress != 0 ) {
                    vSendSetSeGoWriteDataCommand( pCI, &pCI->SeGoWriteDataMsg ) ;
                }
            }
            if ( pCI->pCfg->bReaderSupportsIag ) {
                vSendIagWriteDataCommand( pCI, pCI->pCfg->ucIagAgencyId, pCI->pCfg->ucIagPlazaId, pCI->pCfg->ucIagLaneId ) ;
            }

            /*
             * Send any post-mode change configurable commands to the reader.
             */
            vSendGenericModeCommands( pCI ) ;
            
            /*
             * Reader ready to go...
             */
            vSetOpState( pCI, OpState_Reading ) ;
            vCancelTimer( pCI->pOperationTimeout ) ;
            break ;
        }
        default : {
            break ;
        }
    }
}

void
vOperationTimeoutHandler( 
    void                    *pvContext,
    UWORD                   uwTimerId
) {
    CommandInterface        *pCI = pvContext ;
    uwTimerId = uwTimerId ;
    if ( pCI->eTimeoutOpEvent != OpEvent_None ) {
        vDeclareOperationalEvent( pCI, pCI->eTimeoutOpEvent ) ;
    }
    else {
        CS_LPRINTF( "Operation Timeout while in %s state.\n", sOpState( pCI, pCI->eOpState ) ) ;
        vDeclareOperationalEvent( pCI, OpEvent_Timeout ) ;
    }
}

CHAR *
sOpState( 
    CommandInterface    *pCI,
    OpState             eOpState
) {
    CS_VALUE_MAP_BEGIN( mapOpState )
        CS_VALUE_MAP( "Initializing",                               OpState_Initializing ),
        CS_VALUE_MAP( "Awaiting_Communication",                     OpState_AwaitingCommunication ),
        CS_VALUE_MAP( "Purging",                                    OpState_Purging ),
        CS_VALUE_MAP( "AwaitingSetIpAddressCommandCompletion",      OpState_AwaitingSetIpAddressCommandCompletion ),
        CS_VALUE_MAP( "AwaitingSetIpAddressCommandCompletion2",     OpState_AwaitingSetIpAddressCommandCompletion2 ),
        CS_VALUE_MAP( "AwaitingSystemStartupStatus",                OpState_AwaitingSystemStartupStatus ),
        CS_VALUE_MAP( "AwaitingRfTransceiverStatus",                OpState_AwaitingRfTransceiverStatus ),
        CS_VALUE_MAP( "AwaitingTagConfigurationStatus",             OpState_AwaitingTagConfigurationStatus ),
        CS_VALUE_MAP( "AwaitingModeCommandsCompletion",             OpState_AwaitingModeCommandsCompletion ),
        CS_VALUE_MAP( "AwaitingRfControlStatus",                    OpState_AwaitingRfControlStatus ),
        CS_VALUE_MAP( "AwaitingModeCommandStatus",                  OpState_AwaitingModeCommandStatus ),
        CS_VALUE_MAP( "AwaitingReaderIdle",                         OpState_AwaitingReaderIdle ),
        CS_VALUE_MAP( "AwaitingActiveModeStatus",                   OpState_AwaitingActiveModeStatus ),
        CS_VALUE_MAP( "AwaitingDiagnosticStatus",                   OpState_AwaitingDiagnosticStatus ),
        CS_VALUE_MAP( "AwaitingModeChange",                         OpState_AwaitingModeChange ),
        CS_VALUE_MAP( "RequestingFirmwareDownload",                 OpState_RequestingFirmwareDownload ),
        CS_VALUE_MAP( "RebootingForFirmwareDownload",               OpState_RebootingForFirmwareDownload ),
        CS_VALUE_MAP( "DownloadingFirmware",                        OpState_DownloadingFirmware ),
        CS_VALUE_MAP( "Ready",                                      OpState_Ready ),
        CS_VALUE_MAP( "Reading",                                    OpState_Reading ),
        CS_VALUE_MAP( "Error",                                      OpState_Error ),
        
        CS_VALUE_MAP( "AwaitingRfSettings",                         OpState_AwaitingRfSettings ),
        CS_VALUE_MAP( "AwaitingTagConfigurationSettings",           OpState_AwaitingTagConfigurationSettings ),
        CS_VALUE_MAP( "AwaitingModeCommandSettings",                OpState_AwaitingModeCommandSettings ),
    CS_VALUE_MAP_END

    return( sFormatMappedValue( mapOpState, (ULONGWORD) eOpState, pCI->pMemory ) ) ;
}


CHAR *
sOpEvent( 
    CommandInterface    *pCI,
    OpEvent             eOpEvent
) {
    CS_VALUE_MAP_BEGIN( mapOpEvent )
        CS_VALUE_MAP( "OpEvent_None",                               OpEvent_None ),
        CS_VALUE_MAP( "CommunicationFailure",                       OpEvent_CommunicationFailure ),
        CS_VALUE_MAP( "CommResponseReceived",                       OpEvent_CommResponseReceived ),
        CS_VALUE_MAP( "CommResponseTimeout",                        OpEvent_CommResponseTimeout ),
        CS_VALUE_MAP( "Reset",                                      OpEvent_Reset ),
        CS_VALUE_MAP( "InitializationComplete",                     OpEvent_InitializationComplete ),
        CS_VALUE_MAP( "PurgeComplete",                              OpEvent_PurgeComplete ),
        CS_VALUE_MAP( "DataPurged",                                 OpEvent_DataPurged ),
        CS_VALUE_MAP( "SetIpAddressCommandCompleted",               OpEvent_SetIpAddressCommandCompleted ),
        CS_VALUE_MAP( "LcInterfaceStatusReported",                  OpEvent_LcInterfaceStatusReported ),
        CS_VALUE_MAP( "SystemInterfaceStatusReported",              OpEvent_SystemInterfaceStatusReported ),
        CS_VALUE_MAP( "SystemStartupStatusReported",                OpEvent_SystemStartupStatusReported ),
        CS_VALUE_MAP( "ReaderInitializationCompleted",              OpEvent_ReaderInitializationCompleted ),
        CS_VALUE_MAP( "ReaderConfigurationStarting",                OpEvent_ReaderConfigurationStarting ),
        CS_VALUE_MAP( "RfTransceiverStatusReported",                OpEvent_RfTransceiverStatusReported ),
        CS_VALUE_MAP( "TagConfigurationStatusReported",             OpEvent_TagConfigurationStatusReported ),
        CS_VALUE_MAP( "ModeCommandsCompleted",                      OpEvent_ModeCommandsCompleted ),
        CS_VALUE_MAP( "RfControlStatusReported",                    OpEvent_RfControlStatusReported ),
        CS_VALUE_MAP( "ModeCommandStatusReported",                  OpEvent_ModeCommandStatusReported ),
        CS_VALUE_MAP( "ActiveModeStatusReported",                   OpEvent_ActiveModeStatusReported ),
        CS_VALUE_MAP( "DiagnosticStatusReported",                   OpEvent_DiagnosticStatusReported ),
        CS_VALUE_MAP( "FirmwareDownloadPollTimeout",                OpEvent_FirmwareDownloadPollTimeout ),
        CS_VALUE_MAP( "FirmwareDownloadStarting",                   OpEvent_FirmwareDownloadStarting ),
        CS_VALUE_MAP( "FirmwareDownloadError",                      OpEvent_FirmwareDownloadError ),
        CS_VALUE_MAP( "Timeout",                                    OpEvent_Timeout ),
        CS_VALUE_MAP( "Error",                                      OpEvent_Error ),
        CS_VALUE_MAP( "ReaderConfigurationCompleted",               OpEvent_ReaderConfigurationCompleted ),
        CS_VALUE_MAP( "ConfigurationVerified",                      OpEvent_ConfigurationVerified ),
        CS_VALUE_MAP( "ReaderStarted",                              OpEvent_ReaderStarted ),
        CS_VALUE_MAP( "StartingReaderInterrogation",                OpEvent_StartingReaderInterrogation ),
        CS_VALUE_MAP( "RfSettingsReported",                         OpEvent_RfSettingsReported ),
        CS_VALUE_MAP( "TagConfigurationSettingsReported",           OpEvent_TagConfigurationSettingsReported ),
        CS_VALUE_MAP( "ModeCommandSettingsReported",                OpEvent_ModeCommandSettingsReported ),        
        CS_VALUE_MAP( "ReaderInterrogationCompleted",               OpEvent_ReaderInterrogationCompleted ),
    CS_VALUE_MAP_END

    return( sFormatMappedValue( mapOpEvent, (ULONGWORD) eOpEvent, pCI->pMemory ) ) ;
}


void 
vSetOpState(
    CommandInterface    *pCI,
    OpState             newOpState
) {
    if ( pCI->eOpState != newOpState ) {
        if ( pCI->bLogActivity ) {
            CS_LPRINTF( "Operating State changing from %s to %s.\n", 
                sOpState( pCI, pCI->eOpState ), sOpState( pCI, newOpState ) ) ;
        }
        pCI->eOpState = newOpState ;        
    }
}
