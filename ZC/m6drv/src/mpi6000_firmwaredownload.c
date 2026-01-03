#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_firmwaredownload.c - MPI6000 Firmware download functions
**************************************************************************
*   Copyright (c) 2006 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains functions which implement the firmware download
* feature of the MPI6000.
*
*+  Revision History:
*       6-Mar-2005      M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_groupinterface.h"
#include "mpi6000_systeminterface.h"
#include "mpi6000_modecommand.h"
#include "mpi6000_firmwaredownload.h"
#include "mpi6000_events.h"

#define REQUEST_STATUS_CMD                          "ReqStat"   // <>
#define STATUS_RESPONSE                             "Status"    // <Status State Reason Mode OpState>

#define REQUEST_MODE                                "ReqMode"   // <Mode>
#define REQUEST_VERSION_CMD                         "ReqVer"    // <>
#define VERSION_RESPONSE                            "VerData"   // "<M6Drv Build Date>" "<E6 Serial Number>" <Boot> <Application> <FPGA1> <FPGA2> <RF> 

#define REQUEST_FIRMWARE_DOWNLOAD_CMD               "ReqFrmDwn" // <FirmwareType>
#define FIRMWARE_DOWNLOAD_STATUS_RESPONSE           "FrmStat"   // <Status>
#define FIRMWARE_DATA_COMMAND                       "FrmData"   // <SRecord>

#define ERROR_RESPONSE                              "Error"     // <Reason>


PRIVATE void
vDownloadRequestRefused(
    CommandInterface    *pCI,
    CHAR                *sReason
) {
    pCI = pCI ;
    CS_LPRINTF( "Reader firmware download request refused because %s.\n", sReason ) ;
}

UWORD
uwFirmwareDownloadAvailable(
    CommandInterface    *pCI
) {
    if ( !pCI->bFirmwareDownloadInProgress ) {
        if ( pCI->eOpState == OpState_Ready ) {
            if ( pCI->uwCurrentMode == 0 ) {
                return( FIRMWARE_DOWNLOAD_STATUS_INACTIVE ) ;
            }
            else {
                vDownloadRequestRefused( pCI, "the reader is active" ) ;
                return( FIRMWARE_DOWNLOAD_STATUS_REFUSED_BUSY ) ;
            }
        }
        else if ( ( pCI->eOpState == OpState_AwaitingSystemStartupStatus ) &&
                  ( !bGetFaultState( pCI->pApplicationFirmwareChecksumFault ) ) ) {
                return( FIRMWARE_DOWNLOAD_STATUS_INACTIVE ) ;            
        }
        else {
            vDownloadRequestRefused( pCI, "the reader is not ready" ) ;
            return( FIRMWARE_DOWNLOAD_STATUS_REFUSED_NOT_READY ) ;
        }
    }
    else {
        vDownloadRequestRefused( pCI, "a download is already active" ) ;
        return( FIRMWARE_DOWNLOAD_STATUS_REFUSED_IN_PROGRESS ) ;
    }
}

void
vSendFirmwareRecordToReader( 
    CommandInterface    *pCI,
    UCHAR               ucDataLength,
    UCHAR               *ucData
) {
    pCI->ulCurrentSRecord ++ ;
    vBsClear( pCI->pbsCommandBuilder ) ;
    vBsAppendBytes( pCI->pbsCommandBuilder, ucData, ucDataLength ) ;
    vQueueCommandRequest( pCI, CGI_SystemInterface, SIC_CpuFirmwareDownload, pCI->pbsCommandBuilder ) ;
}

void
vSendFirmwareDownloadStatus(
    CommandInterface    *pCI,
    UWORD               uwStatus
) {
    vSendMaintPortResponse( pCI, "%s %d", (void*) FIRMWARE_DOWNLOAD_STATUS_RESPONSE, (void*)(size_t) uwStatus, NULL ) ;    
}

void
vRequestNextFirmwareRecord(
    CommandInterface    *pCI
) {
    if ( !pCI->bFirmwareRequestInProgress ) {
        /*
         * If the prefetch queue is not full then request another record from the client.
         */
        if ( !bQueueFull( pCI->pFirmwareQueue ) ) {
            /*
             * Do not request another S-Record if this is the last
             */
            if ( !pCI->bLastSRecordReceived ) {

                pCI->bFirmwareRequestInProgress = TRUE ;
                
                if ( pCI->pCfg->bUseSingleRecordFetchMode ) {
                    /*
                     * Request next firmware record from maintenance client.
                     */
                    vSendFirmwareDownloadStatus( pCI, FIRMWARE_DOWNLOAD_STATUS_REQUEST_NEXT_RECORD ) ;
                }
                else {
                    /*
                     * Enable receiving more S-Records from maintenance client
                     */
                    vSetMaintenancePortFlowControl( pCI->pvHostContext, FALSE ) ;
                }
            }
            else {
                if ( !pCI->pCfg->bUseSingleRecordFetchMode ) {
                    vSetMaintenancePortFlowControl( pCI->pvHostContext, FALSE ) ;
                }
            }
        }
    }
}

void
vStartFirmwareDownload(
    CommandInterface    *pCI,
    FirmwareType        eFirmwareType
) {
    CommandQueueEntry   *pCQE ;
    UWORD               uwReaderCommand ; 
    /*
     * Setting FirmwareDownloadInProgress to TRUE has the following effects:
     *
     *    1. Most client requests are rejected.
     *    2. The reader ACK timeout limit is infinite.
     */
    pCI->bFirmwareDownloadInProgress = TRUE ;
    vDeclareFault( pCI->pReaderMaintenance ) ;
    pCI->ulCurrentSRecord = 0 ;
    pCI->bReaderReadyForSRecord = FALSE ;
    pCI->bFirmwareRequestInProgress = FALSE ;
    pCI->bLastSRecordReceived  = FALSE ;
    pCI->eFirmwareType = eFirmwareType ;
    /*
     * Adjust the message ACK timeout to the value used while downloading
     */
    pCI->uwNormalAckTimeout = pCI->pCfg->uwAckTimeout ;
    pCI->pCfg->uwAckTimeout = pCI->pCfg->uwFirmwareDownloadAckTimeout ;
    /*
     * Do not status reader during firmware download.
     */
    vCancelTimer( pCI->pStatusTimer ) ;
    /*
     * Inform maintenance client that a download is starting.
     */     
    vSendFirmwareDownloadStatus( pCI, FIRMWARE_DOWNLOAD_STATUS_STARTED ) ;
    /*
     * Request that the reader enter the firmware download state.
     *
     * This message is special in that the reader does not send
     * a command completion response.  It does ACK it.
     */
    if ( eFirmwareType == Application_Firmware ) {
        uwReaderCommand = SIC_CpuFirmwareDownload ;
    }
    else {
        uwReaderCommand = SIC_FpgaFirmwareDownload ;
    }
    pCQE = pQueueCommandRequestMsg( pCI, CGI_SystemInterface, SCT_CommandRequest, uwReaderCommand, NULL ) ;
    if ( pCQE != NULL ) pCQE->Info.bDoNotWaitForCompletion = TRUE ;  
    /*
     * Start polling reader's boot firmware comms using a Set IP command.
     */
    vSetIpAddress( pCI ) ;
    vEnterNewStateWithTimeoutEvent( pCI, OpState_RequestingFirmwareDownload, pCI->pCfg->ulFirmwareStartInterval, OpEvent_FirmwareDownloadPollTimeout ) ;
    /*
     * Request a prefetch of the first firmware record from the client.
     */
    vRequestNextFirmwareRecord( pCI ) ;
    /*
     * Clear out the reader firmware identification information in case
     * the maintenance client asks for this info before the reader has
     * recovered and reported the new values.
     */
    pCI->ulDigBrdCpuBootFirmwareVersion = 0 ;
    pCI->ulDigBrdApplicationFirmwareVersion = 0 ;
    pCI->ulDigBrdFPGA1FirmwareVersion = 0 ;
    pCI->ulDaughterBrdFPGA2FirmwareVersion = 0 ;
    pCI->ulRfTransceiverFPGAFirmwareVersion = 0 ;
}

BOOLEAN
bSupportedFirmwareType(
    CommandInterface    *pCI,
    FirmwareType        eFirmwareType
) {
    pCI = pCI ;
    if ( eFirmwareType == Application_Firmware ) {
        return( TRUE ) ;
    }
    if ( eFirmwareType == FPGA_Firmware ) {
        return( TRUE ) ;
    }
    
    CS_LPRINTF( "Firmware download request for unsupported firmware type, %d.\n", eFirmwareType ) ;
    return( FALSE ) ;
}


void
vRequestFirmwareDownload(
    CommandInterface    *pCI,
    FirmwareType        eFirmwareType
) {
    /*
     * Make sure that firmware download is available.
     */
    UWORD uwStatus = uwFirmwareDownloadAvailable( pCI ) ;
    if ( uwStatus == FIRMWARE_DOWNLOAD_STATUS_INACTIVE ) {
        /*
         * Make sure that the firmware type is valid
         */
        if ( bSupportedFirmwareType( pCI, eFirmwareType ) ) {
            /*
             * Start the download.
             */
            vStartFirmwareDownload( pCI, eFirmwareType ) ;
        }
        else {
            /*
             * Inform maintenance client of the unsupported firmware bogon.
             */
            vSendFirmwareDownloadStatus( pCI, FIRMWARE_DOWNLOAD_STATUS_REFUSED_NOT_SUPPORTED ) ;
        }
    }
    else {
        /*
         * Download already active or some error, send error status to requestor.
         */
        vSendFirmwareDownloadStatus( pCI, uwStatus ) ;
    }
}

void
vStopFirmwareDownload(
    CommandInterface    *pCI
) {
    /*
     * Release any firmware prefetch buffers back to the buffer pool.
     */
    bEnqueueQueue( pCI->pBufferPool, pCI->pFirmwareQueue ) ;
    pCI->bFirmwareDownloadInProgress = FALSE ;
    vClearFault( pCI->pReaderMaintenance ) ;
    if ( !pCI->pCfg->bUseSingleRecordFetchMode ) {
        vSetMaintenancePortFlowControl( pCI->pvHostContext, FALSE ) ;
    }
    pCI->ulCurrentSRecord = 0 ;
    /*
     * Adjust the message ACK timeout back to the normal value
     */
    pCI->pCfg->uwAckTimeout = pCI->uwNormalAckTimeout ;

    /*
     * When communications are re-established the new firmware should be running.
     */
    vDeclareOperationalEvent( pCI, OpEvent_CommunicationFailure ) ;
}

void
vFirmwareDownloadComplete(
    CommandInterface    *pCI
) {
    /*
     * Send completion message to client.
     */
    vSendFirmwareDownloadStatus( pCI, FIRMWARE_DOWNLOAD_STATUS_COMPLETED ) ;
    /*
     * Shutdown download process and release resources.
     */
    vStopFirmwareDownload( pCI ) ;
}

void
vFirmwareDownloadError(
    CommandInterface    *pCI,
    UWORD               uwStatus
) {
    vSendFirmwareDownloadStatus( pCI, uwStatus ) ;
    vStopFirmwareDownload( pCI ) ;
}


void
vSendNextFirmwareRecordToReader(
    CommandInterface    *pCI
) {
    /*
     * Make sure there is an S-Record in the prefetch queue.
     */
    if ( ucObjectQueueCount( pCI->pFirmwareQueue ) > 0 ) {
        CommandQueueEntry *pCQE = pvDequeueObject( pCI->pFirmwareQueue ) ;
        ByteString *pbsSRec = pCQE->pCommandMessage ;

        vRequestNextFirmwareRecord( pCI ) ;

        vSendFirmwareRecordToReader( pCI, (UCHAR) ulBsLength( pbsSRec ), pucBsGetByteArray( pbsSRec ) ) ;
        /*
         * Release now-used buffer back to buffer pool.
         */
        bEnqueueObject( pCI->pBufferPool, pCQE ) ;
    }
    else {
        /*
         * Still waiting for a firmware record from the client.
         * Send the next S-Record when it arrives.
         */
        pCI->bReaderReadyForSRecord = TRUE ;
    }
}

void
vProcessSRecord(
    CommandInterface    *pCI,
    CHAR                *sRecord,
    UWORD               ulLength
) {
    if ( pCI->bFirmwareDownloadInProgress ) {
        /*
         * Firmware request completed.
         */
        pCI->bFirmwareRequestInProgress = FALSE ;
        if ( !pCI->pCfg->bUseSingleRecordFetchMode ) {
            vSetMaintenancePortFlowControl( pCI->pvHostContext, TRUE ) ;
        }
        /*
         * Put firmware record in firmware queue.
         */
        if ( !bQueueFull( pCI->pFirmwareQueue ) ) {
            ByteString *pBuffer ;
            CommandQueueEntry *pCQE = pvDequeueObject( pCI->pBufferPool ) ;
            if ( pCQE == NULL ) {
                /*
                 * Serious problem with buffer allocation during firware download.
                 *
                 * BAIL
                 */
                vDeclareOperationalEvent( pCI, OpEvent_Error ) ;
                return ;
            }
            pBuffer = pCQE->pCommandMessage ;
            vBsClear( pBuffer ) ;
            vBsAppendBytes( pBuffer, (UCHAR*) sRecord, ulLength ) ;
            bEnqueueObject( pCI->pFirmwareQueue, pCQE ) ;
            /*
             * Check to see if this is the last S-Record
             */
            if ( sRecord[ 0 ] == 'S' ) {
                if ( ( sRecord[ 1 ] == '7' ) || 
                     ( sRecord[ 1 ] == '8' ) || 
                     ( sRecord[ 1 ] == '9' ) ) {
                    pCI->bLastSRecordReceived = TRUE ;
                }
            }            
        }
        /*
         * If the reader has been waiting for a firmware record then send it.
         */
        if ( pCI->bReaderReadyForSRecord ) {
            vSendNextFirmwareRecordToReader( pCI ) ;
            pCI->bReaderReadyForSRecord = FALSE ;
        }
        /*
         * If the prefetch queue is not full then request another record from the client.
         */
        vRequestNextFirmwareRecord( pCI ) ;
        /*
         * Reset operation timeout since both reader and maintenance
         * client are responding.
         */
        vStartTimer( pCI->pOperationTimeout ) ;
    }
}

CHAR *
sPrintableText(
    CommandInterface    *pCI,
    CHAR                *sText
) {
    CHAR *sOut = pcAllocateTemporaryMemory( pCI->pMemory, 128 ) ;
    vCsPrintQuotedTokenBinary( sOut, sText, strlen( sText ), 128 ) ;
    return( sOut ) ;
}

void
vSendMaintPortText(
    CommandInterface    *pCI,
    CHAR                *sText
) {
    size_t len = strlen( sText ) ;
    vSendMaintPortBytes( pCI->pvHostContext, sText, (UWORD) len ) ;
    if ( pCI->bLogMaintMessageActivity ) {
        CS_LPRINTF( "Sending Maint Response: \"%s\"", sPrintableText( pCI, sText ) ) ;
    }
    if ( ( len == 0 ) || ( sText[ len - 1 ] != '\n' ) ) {
        vSendMaintPortBytes( pCI->pvHostContext, "\n", 1 ) ;
    }
}

void
vSendMaintPortResponse(
    CommandInterface    *pCI,
    CHAR                *sFmtStr,
    void                *pvArg1,
    void                *pvArg2,
    void                *pvArg3
) {
    CHAR *sTemp = pcAllocateTemporaryMemory( pCI->pMemory, 128 ) ;
    sprintf( sTemp, sFmtStr, pvArg1, pvArg2, pvArg3 ) ;
    vSendMaintPortText( pCI, sTemp ) ;
}

void
vSendErrorMessage(
    CommandInterface    *pCI,
    CHAR                *sText
) {
    CHAR *sTemp = pcAllocateTemporaryMemory( pCI->pMemory, 200 ) ;
    sprintf( sTemp, "ERROR %s", sText ) ;
    vSendMaintPortText( pCI, sTemp ) ;    
}    
    
void
vProcessMaintPortMessage(
    CommandInterface    *pCI,
    CHAR                *sMsg
) {
    CHAR *sCmd ;
    if ( pCI->bLogMaintMessageActivity ) {
        CS_LPRINTF( "Received Maint command: \"%s\"", sPrintableText( pCI, sMsg ) ) ;
    }
    if ( pCI->pPStr == NULL ) {
        pCI->pPStr = pvCsAllocateOrDie( sizeof *pCI->pPStr ) ;        
    }
    vCsExtendedStringParse( pCI->pPStr, sMsg, " " ) ;
    sCmd = pCI->pPStr->sToken[ 0 ] ;
    if ( bCsStrMatch( REQUEST_STATUS_CMD, sCmd ) ) {
        /*
         * STATUS REQUEST
         */
        CHAR *sTemp = pcAllocateTemporaryMemory( pCI->pMemory, 128 ) ;
        sprintf( sTemp, "%s %d %d %d %d %d\n", STATUS_RESPONSE,
            pCI->ucReportedStatus, pCI->ucReportedState, pCI->ucReportedReason, pCI->uwCurrentMode, pCI->eOpState ) ;
        vSendMaintPortText( pCI, sTemp ) ;
    }
    else if ( bCsStrMatch( REQUEST_MODE, sCmd ) ) {
        /*
         * MODE REQUEST
         */
        UWORD uwMode = (UWORD) atoi( pCI->pPStr->sToken[ 1 ] ) ;
        vRequestMode( pCI, uwMode ) ;
    }
    else if ( bCsStrMatch( REQUEST_VERSION_CMD, sCmd ) ) {
        /*
         * VERSION REQUEST
         */
        CHAR *sTemp = pcAllocateTemporaryMemory( pCI->pMemory, 200 ) ;
        sprintf( sTemp, "%s \"%s\" \"%s\" %ld %ld %ld %ld %ld\n", VERSION_RESPONSE,
            pCI->cDriverVersion,
            pCI->cReaderSerialNumber, 
            pCI->ulDigBrdCpuBootFirmwareVersion, 
            pCI->ulDigBrdApplicationFirmwareVersion, 
            pCI->ulDigBrdFPGA1FirmwareVersion, 
            pCI->ulDaughterBrdFPGA2FirmwareVersion,
            pCI->ulRfTransceiverFPGAFirmwareVersion ) ;
        vSendMaintPortText( pCI, sTemp ) ;
        
    }
    else if ( bCsStrMatch( REQUEST_FIRMWARE_DOWNLOAD_CMD, sCmd ) ) {
        FirmwareType eFirmwareType = Unknown_Firmware ;
        if ( pCI->pPStr->wNumTokens >= 2 ) {
            eFirmwareType = (FirmwareType) atoi( pCI->pPStr->sToken[ 1 ] ) ;
        }
        vRequestFirmwareDownload( pCI, eFirmwareType ) ;
    }
    else if ( bCsStrMatch( FIRMWARE_DATA_COMMAND, sCmd ) ) {
        vProcessSRecord( pCI, pCI->pPStr->sToken[ 1 ],  (UWORD) min( 64, strlen( pCI->pPStr->sToken[ 1 ] ) ) ) ;
    }
    else {
        vSendErrorMessage( pCI, "Unrecognized maintenance command." ) ;
                
        // TODO: Implement some mechanism to report errors back to the maintenance client.
        
    }
}
