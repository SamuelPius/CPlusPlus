#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_Diagnostic.c - MPI6000 Diagnostic Group functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains functions which implement the Diagnostic group.
*
*+  Revision History:
*       25-Jul-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_groupinterface.h"
#include "mpi6000_events.h"

#include "mpi6000_systeminterface.h"
#include "mpi6000_diagnosticinterface.h"

CHAR *
sDiagnosticInterfaceCommand(
    TemporaryMemory *pMemory,
    DiagnosticInterfaceCommand eDIC
) {
    CS_VALUE_MAP_BEGIN( mapDiagnosticInterfaceCommand )
        CS_VALUE_MAP( "GetDiagnosticStatus",                            DIC_GetDiagnosticStatus ),
        CS_VALUE_MAP( "GetDiagnosticInterfaceStatus",                   DIC_GetDiagnosticInterfaceStatus ),
        CS_VALUE_MAP( "GetErrorLog",                                    DIC_GetErrorLog ),
        CS_VALUE_MAP( "GetNumberOfErrorLogs",                           DIC_GetNumberOfErrorLogs ),
        CS_VALUE_MAP( "ClearErrorLogs",                                 DIC_ClearErrorLogs ),
        CS_VALUE_MAP( "GetLCICommunicationStatistics",                  DIC_GetLCICommunicationStatistics ),
        CS_VALUE_MAP( "GetUdpIpCoreCommunicationStatistics",            DIC_GetUdpIpCoreCommunicationStatistics ),        
    CS_VALUE_MAP_END
    
    return( sFormatConstant( pMemory, mapDiagnosticInterfaceCommand, (ULONGWORD) eDIC ) ) ;
}

CHAR *
sDiagnosticInterfaceResponse(
    TemporaryMemory *pMemory,
    DiagnosticInterfaceResponse eDIR
) {
    CS_VALUE_MAP_BEGIN( mapDiagnosticInterfaceResponse )
        CS_VALUE_MAP( "AsynchronousCommandComplete",                    DIR_AsynchronousCommandComplete ),
        CS_VALUE_MAP( "DiagnosticStatusChangeOK",                       DIR_DiagnosticStatusChangeOK ),
        CS_VALUE_MAP( "DiagnosticStatusChangeWarning",                  DIR_DiagnosticStatusChangeWarning ),
        CS_VALUE_MAP( "DiagnosticStatusChangeError",                    DIR_DiagnosticStatusChangeError ),
    CS_VALUE_MAP_END

    return( sFormatResponseCode( pMemory, mapDiagnosticInterfaceResponse, (ULONGWORD) eDIR ) ) ;
}

/**************************************************************************************************
 *
 * Get Diagnostic Status Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetDiagnosticStatusResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetDiagnosticStatusResponse, 8 )
        BS_BITFIELD( GetDiagnosticStatusResponse,   "FRAM Fault",                           bFRamFault,                         5,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "FRAM Data Storage Fault",              bFRamDataStorageFault,              6,  -1 ),
   
        BS_BITFIELD( GetDiagnosticStatusResponse,   "FPGA 1 Fault",                         bFpga1Fault,                       13,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "FPGA 2 Fault",                         bFpga2Fault,                       14,  -1 ),
 
        BS_BITFIELD( GetDiagnosticStatusResponse,   "Power Supply Fault",                   bPowerSupplyFault,                 15,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "DigBrd Over-Voltage Fault",            bDigBrdOverVoltageFault,           16,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "DigBrd Under-Voltage Fault",           bDigBrdUnderVoltageFault,          17,  -1 ),
        
        BS_BITFIELD( GetDiagnosticStatusResponse,   "RF ADC Max Fault",                     bRfTransceiverAdcMaxFault,         20,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "RF ADC Min Fault",                     bRfTransceiverAdcMinFault,         21,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "RF Attn DAC 1 Max Fault",              bRfTransceiverAttnDac1MaxFault,    22,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "RF Attn DAC 1 Min Fault",              bRfTransceiverAttnDac1MinFault,    23,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "RF Attn DAC 2 Max Fault",              bRfTransceiverAttnDac2MaxFault,    24,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "RF Attn DAC 2 Min Fault",              bRfTransceiverAttnDac2MinFault,    25,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "RF DOM DAC Max Fault",                 bRfTransceiverDomDacMaxFault,      26,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "RF DOM DAC Min Fault",                 bRfTransceiverDomDacMinFault,      27,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "RF Source 1 PLL Fault",                bRfTransceiverSource1PllFault,     28,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "RF Source 2 PLL Fault",                bRfTransceiverSource2PllFault,     29,  -1 ),

        BS_BITFIELD( GetDiagnosticStatusResponse,   "RF Uncalibrated Fault",                bRfTransceiverUncalibratedFault,   30,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "RF 5VDC Over-Voltage Fault",           bRfTransceiver5VOverVoltageFault,  31,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "RF 5VDC Under-Voltage Fault",          bRfTransceiver5VUnderVoltageFault, 32,  -1 ),
        
        BS_BITFIELD( GetDiagnosticStatusResponse,   "GPS Auto-Survey Fault",                bGpsAutoSurveyFault,               40,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "GPS T-RAIM Alarm Set",                 bGpsTraimAlarmSetFault,            41,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "GPS Self Test Fault",                  bGpsSelfTestFault,                 42,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "GPS Power-On Fault",                   bGpsPowerOnFault,                  43,  -1 ), 

        BS_BITFIELD( GetDiagnosticStatusResponse,   "TDM Two Masters Fault",                bTdmTwoMastersFault,               44,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "TDM Master Slave Fault",               bTdmMasterSlaveFault,              45,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "TDM Clock Fault",                      bTdmClockFault,                    46,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "GPS Window Fault",                     bGpsWindowFault,                   47,  -1 ),

        BS_BITFIELD( GetDiagnosticStatusResponse,   "GPS One PPS Fault",                    bGpsOnePpsFault,                   48,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "GPS Comm Link Fault",                  bGpsCommLinkFault,                 49,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "Serial Comm Link Fault",               bSerialCommLinkFault,              50,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "UDP/IP Comm Link Fault",               bUdpIpCommLinkFault,               51,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "Serial Debug Comm Link Fault",         bSerialDebugCommLinkFault,         52,  -1 ),
        
        BS_BITFIELD( GetDiagnosticStatusResponse,   "RF Transceiver Comm Link Fault",       bRfTransceiverCommLinkFault,       53,  -1 ),

        BS_BITFIELD( GetDiagnosticStatusResponse,   "Reset Count",                          ucResetCount,                      56,  -4 ),

        BS_BITFIELD( GetDiagnosticStatusResponse,   "CPU Firmware Fault",                   bCpuFirmwareFault,                 60,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "Buffered Tag Transactions Exist",      bBufferedTagTransactionsExist,     62,  -1 ),
        BS_BITFIELD( GetDiagnosticStatusResponse,   "Error Log Entries Exist",              bErrorLogEntriesExist,             63,  -1 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetDiagnosticStatusResponse ) ;
}

/**************************************************************************************************
 *
 * Get Diagnostic Interface Status Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetDiagnosticInterfaceStatusResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetDiagnosticInterfaceStatusResponse, 4 )
        BS_BITFIELD( GetDiagnosticInterfaceStatusResponse,  "Module Number",                uwModuleNumber,                     0,  -16 ),
        BS_BITFIELD( GetDiagnosticInterfaceStatusResponse,  "Error Number",                 uwErrorNumber,                     16,  -16 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetDiagnosticInterfaceStatusResponse ) ;
}

/**************************************************************************************************
 *
 * Clear Error Logs Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pClearErrorLogsCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamClearErrorLogsCommand, 2 )
        BS_BITFIELD( ClearErrorLogsCommand,                 "Control Word",                 uwControlWord,                      0,  -16 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamClearErrorLogsCommand ) ;
}

/**************************************************************************************************
 *
 * Get Error Log Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetErrorLogCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetErrorLogCommand, 2 )
        BS_BITFIELD( GetErrorLogCommand,                "Error Log Number",                 uwErrorLogNumber,                     0,  -16 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetErrorLogCommand ) ;
}

/**************************************************************************************************
 *
 * Get Error Log Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetErrorLogResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetErrorLogResponse, 13 )
        BS_BITFIELD( GetErrorLogResponse,               "Error Log Number",                 uwErrorLogNumber,                   0,  -16 ),
        BS_BITFIELD( GetErrorLogResponse,               "Module Number",                    uwModuleNumber,                    16,  -16 ),
        BS_BITFIELD( GetErrorLogResponse,               "Error Number",                     uwErrorNumber,                     32,  -16 ),
        BS_BITFIELD( GetErrorLogResponse,               "Hour",                             ucHour,                            48,  -8 ),
        BS_BITFIELD( GetErrorLogResponse,               "Minute",                           ucMinute,                          56,  -8 ),
        BS_BITFIELD( GetErrorLogResponse,               "Second",                           ucSecond,                          64,  -8 ),
        BS_BITFIELD( GetErrorLogResponse,               "Hundredths Of Seconds",            ucHundredths,                      72,  -8 ),
        BS_BITFIELD( GetErrorLogResponse,               "Month",                            ucMonth,                           80,  -8 ),
        BS_BITFIELD( GetErrorLogResponse,               "Day",                              ucDay,                             88,  -8 ),
        BS_BITFIELD( GetErrorLogResponse,               "Year",                             ucYear,                            96,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetErrorLogResponse ) ;
}

/**************************************************************************************************
 *
 * Get Number Of Error Logs Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetNumberOfErrorLogsResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetNumberOfErrorLogsResponse, 2 )
        BS_BITFIELD( GetNumberOfErrorLogsResponse,      "Number Of Error Logs",             uwNumberOfErrorLogs,    0,  -16 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetNumberOfErrorLogsResponse ) ;
}

/**************************************************************************************************
 *
 * Get UDP/IP Communication Statistics Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetUdpIpCommunicationStatisticsResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetUdpIpCommunicationStatisticsResponse, 36 )
        BS_BITFIELD( GetUdpIpCoreNetworkStatisticsResponse,     "Total Tx Packets",                         ulTotalUdpIpCoreTxPackets,                          0,  -32 ),
        BS_BITFIELD( GetUdpIpCoreNetworkStatisticsResponse,     "Total High Priority Rx Packets",           ulTotalUdpIpCoreHighPriorityRxPackets,             32,  -32 ),
        BS_BITFIELD( GetUdpIpCoreNetworkStatisticsResponse,     "Total Low Priority Rx Packets",            ulTotalUdpIpCoreLowPriorityRxPackets,              64,  -32 ),
        BS_BITFIELD( GetUdpIpCoreNetworkStatisticsResponse,     "Total High Priority Rx Corrupted Packets", ulTotalUdpIpCoreHighPriorityRxCorruptedPackets,    96,  -32 ),
        BS_BITFIELD( GetUdpIpCoreNetworkStatisticsResponse,     "Total Low Priority Rx Corrupted Packets",  ulTotalUdpIpCoreLowPriorityRxCorruptedPackets,    128,  -32 ),
        BS_BITFIELD( GetUdpIpCoreNetworkStatisticsResponse,     "Total Rx Checksum Errors",                 uwTotalUdpIpCoreRxChecksumErrors,                 160,  -16 ),
        BS_BITFIELD( GetUdpIpCoreNetworkStatisticsResponse,     "Total Rx Length Errors",                   uwTotalUdpIpCoreRxLengthErrors,                   176,  -16 ),
        BS_BITFIELD( GetUdpIpCoreNetworkStatisticsResponse,     "Total No Tx Buffer Available Errors",      ulTotalUdpIpCoreNoTxBufferAvailableSendRejects,   192,  -32 ),
        BS_BITFIELD( GetUdpIpCoreNetworkStatisticsResponse,     "Total ARP Rx Timeouts",                    ulTotalUdpIpCoreArpRxTimeouts,                    224,  -32 ),
        BS_BITFIELD( GetUdpIpCoreNetworkStatisticsResponse,     "Total ARP Rx Successful",                  ulTotalUdpIpCoreArpRxSuccessful,                  256,  -32 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetUdpIpCommunicationStatisticsResponse ) ;
}

/**************************************************************************************************
 *
 * Get LCI Communication Statistics Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetLCICommStatisticsResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetLCICommStatisticsResponse, 36 )
        BS_BITFIELD( GetLCICommStatisticsResponse,      "Total Rx UDP Packet Interrupts",       ulTotalRxUdpPacketInterrupts,   0,  -32 ),
        BS_BITFIELD( GetLCICommStatisticsResponse,      "Total Rx UDP Packets Dequeued",        ulTotalRxUdpPacketsDequeued,   32,  -32 ),
        BS_BITFIELD( GetLCICommStatisticsResponse,      "Total Rx Serial Messages",             ulTotalRxSerialMessages,       64,  -32 ),
        BS_BITFIELD( GetLCICommStatisticsResponse,      "Total Rx Messages",                    ulTotalRxMessages,             96,  -32 ),
        BS_BITFIELD( GetLCICommStatisticsResponse,      "Total Tx Messages",                    ulTotalTxMessages,            128,  -32 ),
        BS_BITFIELD( GetLCICommStatisticsResponse,      "Total Rx Data Ack Messages",           ulTotalRxDataAckMessages,     160,  -32 ),
        BS_BITFIELD( GetLCICommStatisticsResponse,      "Total Tx Data Ack Messages",           ulTotalTxDataAckMessages,     192,  -32 ),
        BS_BITFIELD( GetLCICommStatisticsResponse,      "Total Retransmitted Messages",         ulTotalRetransmitMessages,    224,  -32 ),
        BS_BITFIELD( GetLCICommStatisticsResponse,      "Total Retransmit Timeouts",            ulTotalRetransmitTimeouts,    256,  -32 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetLCICommStatisticsResponse ) ;
}

void
vRequestDiagnosticInterfaceStatus(
    CommandInterface        *pCI
) {
    vPackAndSendCommand( pCI, CGI_Diagnostic, DIC_GetDiagnosticInterfaceStatus, NULL, NULL ) ;
}

void
vRequestDiagnosticStatus(
    CommandInterface        *pCI
) {
    vPackAndSendCommand( pCI, CGI_Diagnostic, DIC_GetDiagnosticStatus, NULL, NULL ) ;
}

void
vSendGetNumberOfErrorLogsCommand(
    CommandInterface        *pCI
) {
    vPackAndSendCommand( pCI, CGI_Diagnostic, DIC_GetNumberOfErrorLogs, NULL, NULL ) ;
}

void
vSendClearErrorLogsCommand(
    CommandInterface        *pCI
) {
    ClearErrorLogsCommand msg ;
    msg.uwControlWord = 0xA5A5 ;
    vPackAndSendCommand( pCI, CGI_Diagnostic, DIC_ClearErrorLogs, &msg, pClearErrorLogsCommand() ) ;
}

void
vSendGetErrorLogCommand(
    CommandInterface        *pCI,
    UWORD                   uwErrorLogNumber
) {
    GetErrorLogCommand cmd ;
    cmd.uwErrorLogNumber = uwErrorLogNumber ;
    vPackAndSendCommand( pCI, CGI_Diagnostic, DIC_GetErrorLog, &cmd, pGetErrorLogCommand() ) ;
}

void
vInterpretTestResults(
    CommandInterface        *pCI,
    HardwareComponent       *pComponent,
    BOOLEAN                 bFaultExists 
) {
    pCI = pCI ;
    if ( bFaultExists ) {
        vDeclareFault( pComponent ) ;
    }
    else {
        vClearFault( pComponent ) ;
    }
}

CHAR *
sModuleName(
    CommandInterface        *pCI,
    UWORD                   uwModuleNumber
) {
    CS_VALUE_MAP_BEGIN( mapModuleNames )
        CS_VALUE_MAP( "System Interface",                               DIC_GetDiagnosticStatus ),
        CS_VALUE_MAP( "GetDiagnosticInterfaceStatus",                   DIC_GetDiagnosticInterfaceStatus ),
        CS_VALUE_MAP( "GetErrorLog",                                    DIC_GetErrorLog ),
        CS_VALUE_MAP( "GetNumberOfErrorLogs",                           DIC_GetNumberOfErrorLogs ),
        CS_VALUE_MAP( "ClearErrorLogs",                                 DIC_ClearErrorLogs ),
        CS_VALUE_MAP( "GetLCICommunicationStatistics",                  DIC_GetLCICommunicationStatistics ),
        CS_VALUE_MAP( "GetUdpIpCoreCommunicationStatistics",            DIC_GetUdpIpCoreCommunicationStatistics ),        
    CS_VALUE_MAP_END

    return( sFormatConstant( pCI->pMemory, mapModuleNames, (ULONGWORD) uwModuleNumber ) ) ;
}

CHAR *
sFormatTimeAndDate(
    CommandInterface        *pCI,
    TimeAndDate             *pTime
){
    CHAR    *sTimeAndDate = pcAllocateTemporaryMemory( pCI->pMemory, 32 ) ;
    sprintf( sTimeAndDate, "%4d/%02d/%02d %02d:%02d:%02d.%02d0",
        pTime->ucYear + 2000, pTime->ucMonth, pTime->ucDay, 
        pTime->ucHour, pTime->ucMinute, pTime->ucSecond, pTime->ucHundredths ) ;
     return( sTimeAndDate ) ;
}

CHAR *
sFormatErrorLogEntry(
    CommandInterface        *pCI,
    GetErrorLogResponse     *pLog
){
    CHAR    *sErrorLog = pcAllocateTemporaryMemory( pCI->pMemory, 128 ) ;
    sprintf( sErrorLog, "%s Module %s, Error #%u",
        sFormatTimeAndDate( pCI, (TimeAndDate*) &pLog->ucHour ),
        sModuleName( pCI, pLog->uwModuleNumber ),
        pLog->uwErrorNumber ) ;
    return( sErrorLog ) ;
}

BOOLEAN
bReaderHasBeenInitialized(
    CommandInterface    *pCI
) {
    if ( ( pCI->eOpState == OpState_Ready ) || ( pCI->eOpState == OpState_Reading ) ) {
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

UWORD
uwDiagnosticInterfaceGroupHandler(
    void                    *pvCGI,
    CommandMessageHeader    *pHdr,
    ByteString              *pbsData
) {
    CommandGroupInterface *pCGI = pvCGI ;
    CommandInterface *pCI = pCGI->pvCommandInterface ;
    UWORD uwCommandCode ;
    UWORD uwResponseCode ;
    UWORD uwResponseFlags = 0 ;
    pHdr = pHdr ;
    /*
     * All responses from this group use a 16 bit response code.
     */
    uwResponseCode = uwBsGetNextInt16( pbsData ) ;
    switch( uwResponseCode ) {
        case DIR_AsynchronousCommandComplete : {                
            uwCommandCode = uwBsGetNextInt16( pbsData ) ;
            if ( pCI->bLogActivity ) {
                CS_LPRINTF( "Received response for CommandCode %s.\n", sDiagnosticInterfaceCommand( pCI->pMemory, uwCommandCode ) ) ;
            }
            vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
            switch ( uwCommandCode ) {   
                case DIC_GetDiagnosticStatus : {
                    GetDiagnosticStatusResponse response ;
                    
                    /*
                     * Save a pointer to the status bits portion of the message
                     * in case the client has requested forwarding of the status
                     * bits.
                     *
                     * However, process the status bits internally before forwarding
                     * them to the client.
                     */
                    UCHAR *pucStatusBits = pucBsIndex( pbsData ) ;
                    
                    if ( bUnpackGroupMessageBitStream( pCI, pGetDiagnosticStatusResponse(), pbsData, &response, sizeof response ) ) {
                        vInterpretTestResults( pCI, pCI->pFRam,                         response.bFRamFault ) ;
                        vInterpretTestResults( pCI, pCI->pFRamDataStorage,              response.bFRamDataStorageFault ) ;
                        
                        vInterpretTestResults( pCI, pCI->pFpga1,                        response.bFpga1Fault ) ;
                        vInterpretTestResults( pCI, pCI->pFpga2,                        response.bFpga2Fault ) ;

                        vInterpretTestResults( pCI, pCI->pPowerSupply,                  response.bPowerSupplyFault ) ;
                        vInterpretTestResults( pCI, pCI->pDigBrdOverVoltage,            response.bDigBrdOverVoltageFault ) ;
                        vInterpretTestResults( pCI, pCI->pDigBrdUnderVoltage,           response.bDigBrdUnderVoltageFault ) ;

                        //vInterpretTestResults( pCI, pCI->pRfTransceiverAdcMax,          response.bRfTransceiverAdcMaxFault ) ;
                        //vInterpretTestResults( pCI, pCI->pRfTransceiverAdcMin,          response.bRfTransceiverAdcMinFault ) ;
                        //vInterpretTestResults( pCI, pCI->pRfTransceiverAttnDac1Max,     response.bRfTransceiverAttnDac1MaxFault ) ;
                        //vInterpretTestResults( pCI, pCI->pRfTransceiverAttnDac1Min,     response.bRfTransceiverAttnDac1MinFault ) ;
                        //vInterpretTestResults( pCI, pCI->pRfTransceiverAttnDac2Max,     response.bRfTransceiverAttnDac2MaxFault ) ;
                        //vInterpretTestResults( pCI, pCI->pRfTransceiverAttnDac2Min,     response.bRfTransceiverAttnDac2MinFault ) ;
                        //vInterpretTestResults( pCI, pCI->pRfTransceiverDomDacMax,       response.bRfTransceiverDomDacMaxFault ) ;
                        //vInterpretTestResults( pCI, pCI->pRfTransceiverDomDacMin,       response.bRfTransceiverDomDacMinFault ) ;
                        vInterpretTestResults( pCI, pCI->pRfTransceiverSource1Pll,      response.bRfTransceiverSource1PllFault ) ;
                        vInterpretTestResults( pCI, pCI->pRfTransceiverSource2Pll,      response.bRfTransceiverSource2PllFault ) ;
                        vInterpretTestResults( pCI, pCI->pRfTransceiverUncalibrated,    response.bRfTransceiverUncalibratedFault ) ;
                        //vInterpretTestResults( pCI, pCI->pRfTransceiver5VOverVoltage,   response.bRfTransceiver5VOverVoltageFault ) ;
                        //vInterpretTestResults( pCI, pCI->pRfTransceiver5VUnderVoltage,  response.bRfTransceiver5VUnderVoltageFault ) ;

                        if ( pCI->pCfg->bReaderSupportsGps ) {
                            vInterpretTestResults( pCI, pCI->pGpsAutoSurveyFault,           response.bGpsAutoSurveyFault ) ;
                            vInterpretTestResults( pCI, pCI->pGpsTraimAlarmSetFault,        response.bGpsTraimAlarmSetFault ) ;
                            vInterpretTestResults( pCI, pCI->pGpsSelfTestFault,             response.bGpsSelfTestFault ) ;
                            vInterpretTestResults( pCI, pCI->pGpsPowerOnFault,              response.bGpsPowerOnFault ) ;
                        }
                        
                        vInterpretTestResults( pCI, pCI->pTdmTwoMasters,                response.bTdmTwoMastersFault ) ;
                        vInterpretTestResults( pCI, pCI->pTdmMasterSlave,               response.bTdmMasterSlaveFault ) ;
                        vInterpretTestResults( pCI, pCI->pTdmClock,                     response.bTdmClockFault ) ;

                        if ( pCI->pCfg->bReaderSupportsGps ) {
                            vInterpretTestResults( pCI, pCI->pGpsWindow,                    response.bGpsWindowFault ) ;
                            vInterpretTestResults( pCI, pCI->pGpsOnePps,                    response.bGpsOnePpsFault ) ;
                            vInterpretTestResults( pCI, pCI->pGpsCommLink,                  response.bGpsCommLinkFault ) ;
                        }
                        vInterpretTestResults( pCI, pCI->pSerialCommLink,               response.bSerialCommLinkFault ) ;
                        vInterpretTestResults( pCI, pCI->pUdpIpCommLink,                response.bUdpIpCommLinkFault ) ;
                        vInterpretTestResults( pCI, pCI->pSerialDebugCommLink,          response.bSerialDebugCommLinkFault ) ;
                        vInterpretTestResults( pCI, pCI->pRfTransceiverCommLink,        response.bRfTransceiverCommLinkFault ) ;
                        
                        /*
                         * One-time processing during reader initialization.
                         */
                        if ( pCI->eOpState == OpState_AwaitingDiagnosticStatus ) {
                            /*
                             * Save reset count reported by reader so that future unsolicited
                             * reader resets can be detected.
                             */
                            pCI->ucResetCount = response.ucResetCount ;
                            /*
                             * If there are buffered transactions, then get the number of
                             * transactions once during initialization.
                             */
                            if ( response.bBufferedTagTransactionsExist ) {
                                vReportBufferedTransactionsExist( pCI ) ;
                            }            
                            /*
                             * Initialization processing completed for Diagnostic group.
                             */
                            vDeclareOperationalEvent( pCI, OpEvent_DiagnosticStatusReported ) ;
                        }
                        else {
                            /*
                             * If driver believes that the reader is initialized,
                             * check to make sure that the reset count has not changed.
                             *
                             * Any change indicates that the reader has been reset.
                             */
                            if ( bReaderHasBeenInitialized( pCI ) ) {
                                if ( pCI->ucResetCount != response.ucResetCount ) {
                                    CS_LPRINTF( "Reader reset count has changed from %u to %u, re-initializing reader.\n",
                                        pCI->ucResetCount, response.ucResetCount ) ;
                                    vDeclareOperationalEvent( pCI, OpEvent_Reset ) ;    
                                }
                            }
                        }
                        
                        if ( ( response.bErrorLogEntriesExist ) && ( pCI->pCfg->bUploadReaderErrorLog ) ) {
                            /*
                             * If so configured, start fetching all of the
                             * errors that the reader has logged.
                             */
                            if ( pCI->eErrorLogFetchState == ErrorLogFetch_Idle ) {
                                pCI->eErrorLogFetchState = ErrorLogFetch_GettingCount ;
                                vSendGetNumberOfErrorLogsCommand( pCI ) ;
                            }
                        }                        
                    }                    

                    /*
                     * If the client has requested to be keep apprised of the reader state
                     * then forward the status bits.
                     */
                    if ( pCI->pCfg->bForwardDeviceStatus ) {
                        vReportDiagnosticStatusToClient( pCI, pucStatusBits ) ;
                    }
                    
                    break ;
                }                
                case DIC_GetDiagnosticInterfaceStatus : {
                    GetDiagnosticInterfaceStatusResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetDiagnosticInterfaceStatusResponse(), pbsData, &response, sizeof response ) ) {
                    }
                    break ;
                }
                case DIC_GetErrorLog : {
                    GetErrorLogResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetErrorLogResponse(), pbsData, &response, sizeof response ) ) {
                        
                        CS_LPRINTF( "Reader Error Log: %s.\n", sFormatErrorLogEntry( pCI, &response ) ) ;
                        
                        if ( response.uwErrorLogNumber == pCI->uwCurrentErrorLog ) {
                            if ( pCI->eErrorLogFetchState == ErrorLogFetch_Active ) {
                                if ( pCI->uwCurrentErrorLog < pCI->uwErrorLogCount ) {
                                    pCI->uwCurrentErrorLog = (UWORD) ( pCI->uwCurrentErrorLog + 1 ) ;
                                    vSendGetErrorLogCommand( pCI, pCI->uwCurrentErrorLog ) ;
                                }
                                else {
                                    pCI->eErrorLogFetchState = ErrorLogFetch_VerifyCount ;
                                    vSendGetNumberOfErrorLogsCommand( pCI ) ;
                                }
                            }
                        }
                    }
                    break ;
                }
                case DIC_GetNumberOfErrorLogs : {
                    GetNumberOfErrorLogsResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetNumberOfErrorLogsResponse(), pbsData, &response, sizeof response ) ) {
                    
                        if ( pCI->eErrorLogFetchState == ErrorLogFetch_GettingCount ) {
                            
                            pCI->uwErrorLogCount = response.uwNumberOfErrorLogs ;
                            
                            if ( pCI->uwErrorLogCount > 0 ) {
                                pCI->uwCurrentErrorLog = 1 ;
                                pCI->eErrorLogFetchState = ErrorLogFetch_Active ;
                                vSendGetErrorLogCommand( pCI, pCI->uwCurrentErrorLog ) ;
                            }
                            else {
                                pCI->eErrorLogFetchState = ErrorLogFetch_Idle ;
                            }
                        }
                        else if ( pCI->eErrorLogFetchState == ErrorLogFetch_VerifyCount ) {
                            if ( response.uwNumberOfErrorLogs <= pCI->uwErrorLogCount ) {
                                vSendClearErrorLogsCommand( pCI ) ;
                                pCI->eErrorLogFetchState = ErrorLogFetch_Idle ;
                            }
                            else {
                                pCI->uwErrorLogCount = response.uwNumberOfErrorLogs ;
                                pCI->eErrorLogFetchState = ErrorLogFetch_Active ;
                                vSendGetErrorLogCommand( pCI, pCI->uwCurrentErrorLog ) ;
                            }
                        }
                    }
                    break ;
                }
                case DIC_ClearErrorLogs : {
                    pCI->uwErrorLogCount = 0 ;
                    break ;
                }
                case DIC_GetLCICommunicationStatistics : {
                    GetLCICommStatisticsResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetLCICommStatisticsResponse(), pbsData, &response, sizeof response ) ) {
                    }
                    break ;
                }
                case DIC_GetUdpIpCoreCommunicationStatistics : {
                    break ;
                }
                default : {
                    vLogNoCommandResponseHandler( pCI, pCGI, uwResponseCode, uwCommandCode ) ;
                    break ;
                }
            }
            break ;
        }
        case DIR_DiagnosticStatusChangeOK :
        case DIR_DiagnosticStatusChangeWarning :
        case DIR_DiagnosticStatusChangeError : {
            /*
             * Unsolicited Diagnostic Status Report. Doesn't include a payload, so
             * there is not much we can do with it other than just requesting
             * diagnostic status from the reader. The DIC_GetDiagnosticStatus
             * response will be interpreted as above.
             */
            vRequestDiagnosticStatus( pCI ) ;
            break ;
        }
        default : {
            uwResponseFlags = uwHandleCommonResponses( pCI, pCGI, uwResponseCode, pbsData ) ;
            break ;
        }
    }
    return( uwResponseFlags ) ;
}


UWORD
uwDiagnosticInterfaceGroupInitializer(
    CommandGroupInterface   *pCGI
) {
    CommandInterface        *pCI = (CommandInterface*) pCGI->pvCommandInterface ;
    pCGI->pHandler = uwDiagnosticInterfaceGroupHandler ;
    /*
     * The following "devices" are implied by the Diagnostic Status response
     */    
    pCI->pFRam =                        pAddHardwareComponent( pCI->pFaultManager, "FRAM",                          AVI_REASON_FRAM_FAULT,                      150 ) ;
    pCI->pFRamDataStorage =             pAddHardwareComponent( pCI->pFaultManager, "FRAM Data Storage",             AVI_REASON_FRAM_DATA_STORAGE_FAULT,         150 ) ;
    
    pCI->pFpga1 =                       pAddHardwareComponent( pCI->pFaultManager, "FPGA 1",                        AVI_REASON_FPGA1_FAULT,                     150 ) ;
    pCI->pFpga2 =                       pAddHardwareComponent( pCI->pFaultManager, "FPGA 2",                        AVI_REASON_FPGA2_FAULT,                     150 ) ;
    
    pCI->pPowerSupply =                 pAddHardwareComponent( pCI->pFaultManager, "Power Supply",                  AVI_REASON_POWER_SUPPLY_FAULT,              150 ) ;
    pCI->pDigBrdOverVoltage =           pAddHardwareComponent( pCI->pFaultManager, "DigBrd Over-Voltage",           AVI_REASON_DIGBRD_OVER_VOLTAGE_FAULT,       150 ) ;
    pCI->pDigBrdUnderVoltage =          pAddHardwareComponent( pCI->pFaultManager, "DigBrd Under-Voltage",          AVI_REASON_DIGBRD_UNDER_VOLTAGE_FAULT,      150 ) ;
    
    pCI->pRfTransceiverAdcMax =         pAddHardwareComponent( pCI->pFaultManager, "ADC Max",                       AVI_REASON_RF_ADC_MAX_FAULT,                50 ) ;
    pCI->pRfTransceiverAdcMin =         pAddHardwareComponent( pCI->pFaultManager, "ADC Min",                       AVI_REASON_RF_ADC_MIN_FAULT,                50 ) ;
    pCI->pRfTransceiverAttnDac1Max =    pAddHardwareComponent( pCI->pFaultManager, "Attenuator DAC 1 Min",          AVI_REASON_RF_DAC1_MAX_FAULT,               50 ) ;
    pCI->pRfTransceiverAttnDac1Min =    pAddHardwareComponent( pCI->pFaultManager, "Attenuator DAC 1 Max",          AVI_REASON_RF_DAC1_MIN_FAULT,               50 ) ;
    pCI->pRfTransceiverAttnDac2Max =    pAddHardwareComponent( pCI->pFaultManager, "Attenuator DAC 2 Max",          AVI_REASON_RF_DAC2_MAX_FAULT,               50 ) ;
    pCI->pRfTransceiverAttnDac2Min =    pAddHardwareComponent( pCI->pFaultManager, "Attenuator DAC 2 Min",          AVI_REASON_RF_DAC2_MIN_FAULT,               50 ) ;
    pCI->pRfTransceiverDomDacMax =      pAddHardwareComponent( pCI->pFaultManager, "DOM DAC Max",                   AVI_REASON_RF_DOM_DAC_MAX_FAULT,            60 ) ;
    pCI->pRfTransceiverDomDacMin =      pAddHardwareComponent( pCI->pFaultManager, "DOM DAC Min",                   AVI_REASON_RF_DOM_DAC_MIN_FAULT,            60 ) ;
    pCI->pRfTransceiverSource1Pll =     pAddHardwareComponent( pCI->pFaultManager, "Source 1 Unlocked",             AVI_REASON_RF_SOURCE1_UNLOCKED_FAULT,       70 ) ;
    pCI->pRfTransceiverSource2Pll =     pAddHardwareComponent( pCI->pFaultManager, "Source 2 Unlocked",             AVI_REASON_RF_SOURCE2_UNLOCKED_FAULT,       70 ) ;
    pCI->pRfTransceiverUncalibrated =   pAddHardwareComponent( pCI->pFaultManager, "Transceiver Uncalibrated",      AVI_REASON_RF_TRANSCEIVER_UNCALIBRATED_FAULT, 140 ) ;
    pCI->pRfTransceiver5VOverVoltage =  pAddHardwareComponent( pCI->pFaultManager, "Transceiver 5V Over-Voltage",   AVI_REASON_RF_TRANSCEIVER_5V_OVER_VOLTAGE_FAULT, 150 ) ;
    pCI->pRfTransceiver5VUnderVoltage = pAddHardwareComponent( pCI->pFaultManager, "Transceiver 5V Under-Voltage",  AVI_REASON_RF_TRANSCEIVER_5V_UNDER_VOLTAGE_FAULT, 150 ) ;

    pCI->pGpsAutoSurveyFault =          pAddHardwareComponent( pCI->pFaultManager, "GPS Auto-Survey",               AVI_REASON_GPS_AUTO_SURVEY_FAULT,           50 ) ;
    pCI->pGpsTraimAlarmSetFault =       pAddHardwareComponent( pCI->pFaultManager, "GPS T-RAIM Alarm Set",          AVI_REASON_GPS_TRAIM_ALARM_SET_FAULT,       50 ) ;
    pCI->pGpsSelfTestFault =            pAddHardwareComponent( pCI->pFaultManager, "GPS Self-Test",                 AVI_REASON_GPS_SELF_TEST_FAULT,             50 ) ;
    pCI->pGpsPowerOnFault =             pAddHardwareComponent( pCI->pFaultManager, "GPS Power On",                  AVI_REASON_GPS_POWER_ON_FAULT,              50 ) ;
    
    pCI->pTdmTwoMasters =               pAddHardwareComponent( pCI->pFaultManager, "TDM Two Masters",               AVI_REASON_TDM_TWO_MASTERS_FAULT,           150 ) ;
    pCI->pTdmMasterSlave =              pAddHardwareComponent( pCI->pFaultManager, "TDM Master/Slave",              AVI_REASON_TDM_MASTER_SLAVE_FAULT,          50 ) ;
    pCI->pTdmClock =                    pAddHardwareComponent( pCI->pFaultManager, "TDM Clock",                     AVI_REASON_TDM_CLOCK_FAULT,                 50 ) ;
    pCI->pGpsWindow =                   pAddHardwareComponent( pCI->pFaultManager, "GPS Window",                    AVI_REASON_GPS_WINDOW_FAULT,                50 ) ;
    pCI->pGpsOnePps =                   pAddHardwareComponent( pCI->pFaultManager, "GPS One PPS",                   AVI_REASON_GPS_ONE_PPS_FAULT,               50 ) ;
    pCI->pGpsCommLink =                 pAddHardwareComponent( pCI->pFaultManager, "GPS Comm Link",                 AVI_REASON_GPS_COMM_LINK_FAULT,             50 ) ;
    pCI->pSerialCommLink =              pAddHardwareComponent( pCI->pFaultManager, "Serial Comm Link",              AVI_REASON_SERIAL_COMM_LINK_FAULT,          50 ) ;
    pCI->pUdpIpCommLink =               pAddHardwareComponent( pCI->pFaultManager, "UDP/IP Comm Link",              AVI_REASON_UDP_IP_COMM_LINK_FAULT,          50 ) ;
    pCI->pSerialDebugCommLink =         pAddHardwareComponent( pCI->pFaultManager, "Serial Debug Comm Link",        AVI_REASON_SERIAL_DEBUG_COMM_LINK_FAULT,    50 ) ;
    pCI->pRfTransceiverCommLink =       pAddHardwareComponent( pCI->pFaultManager, "RF Transceiver Comm Link",      AVI_REASON_RF_TRANSCEIVER_COMM_LINK_FAULT,  150 ) ;

    return( 0 ) ;
}
