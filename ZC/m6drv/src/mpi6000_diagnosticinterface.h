#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_systeminterface.h - MPI6000 external definitions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for symbols exported by the
*   mpi6000_systeminterface.c module.
*
*+  Revision History:
*       12-Oct-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_diagnosticinterface
#define _mpi6000_diagnosticinterface

#include "mpi6000_msgs.h"

typedef enum {
    DIC_GetDiagnosticStatus                             = 0x0001,
    DIC_GetDiagnosticInterfaceStatus                    = 0x0002,
    DIC_GetErrorLog                                     = 0x0003,
    DIC_GetNumberOfErrorLogs                            = 0x0004,
    DIC_ClearErrorLogs                                  = 0x0005,
    DIC_GetLCICommunicationStatistics                   = 0x0006,
    DIC_GetUdpIpCoreCommunicationStatistics             = 0x0007
} DiagnosticInterfaceCommand ;

typedef enum {
    DIR_AsynchronousCommandComplete                     = 0x4800,
    DIR_DiagnosticStatusChangeOK                        = 0x2810,
    DIR_DiagnosticStatusChangeWarning                   = 0x2410,
    DIR_DiagnosticStatusChangeError                     = 0x2210
} DiagnosticInterfaceResponse ;

typedef enum {
    MPI6000SystemInterface_Module                       = 0x0000,
    LaneControllerInterface_Module                      = 0x0001,
    SystemInterface_Module                              = 0x0002,
    ModeInterface_Module                                = 0x0003,
    TagInterface_Module                                 = 0x0004,
    Tdm_Module                                          = 0x0005,
    Gps_Module                                          = 0x0006,
    RfTransceiverInterface_Module                       = 0x0007,
    Diagnostic_Module                                   = 0x0008,
    Timer_Module                                        = 0x0009,
    TagBuffer_Module                                    = 0x000A
} ReaderModule ;

/**************************************************************************************************
 *
 * Get Diagnostic Status Response
 *
 **************************************************************************************************/

typedef struct {
    BOOLEAN     bFRamFault ;
    BOOLEAN     bFRamDataStorageFault ;
    
    BOOLEAN     bFpga1Fault ;
    BOOLEAN     bFpga2Fault ;
    
    BOOLEAN     bPowerSupplyFault ;

    BOOLEAN     bDigBrdOverVoltageFault ;
    BOOLEAN     bDigBrdUnderVoltageFault ;
    
    BOOLEAN     bRfTransceiverAdcMaxFault ;
    BOOLEAN     bRfTransceiverAdcMinFault ;
    BOOLEAN     bRfTransceiverAttnDac1MaxFault ;
    BOOLEAN     bRfTransceiverAttnDac1MinFault ;
    BOOLEAN     bRfTransceiverAttnDac2MaxFault ;
    BOOLEAN     bRfTransceiverAttnDac2MinFault ;
    BOOLEAN     bRfTransceiverDomDacMaxFault ;
    BOOLEAN     bRfTransceiverDomDacMinFault ;
    BOOLEAN     bRfTransceiverSource1PllFault ;
    BOOLEAN     bRfTransceiverSource2PllFault ;
    BOOLEAN     bRfTransceiverUncalibratedFault ;
    BOOLEAN     bRfTransceiver5VOverVoltageFault ;
    BOOLEAN     bRfTransceiver5VUnderVoltageFault ;
   
    BOOLEAN     bGpsAutoSurveyFault ;
    BOOLEAN     bGpsTraimAlarmSetFault ;
    BOOLEAN     bGpsSelfTestFault ;
    BOOLEAN     bGpsPowerOnFault ;
    BOOLEAN     bTdmTwoMastersFault ;
    BOOLEAN     bTdmMasterSlaveFault ;
    BOOLEAN     bTdmClockFault ;
    BOOLEAN     bGpsWindowFault ;
    BOOLEAN     bGpsOnePpsFault ;
    BOOLEAN     bGpsCommLinkFault ;
    BOOLEAN     bSerialCommLinkFault ;
    BOOLEAN     bUdpIpCommLinkFault ;
    BOOLEAN     bSerialDebugCommLinkFault ;
    BOOLEAN     bRfTransceiverCommLinkFault ;
    
    UCHAR       ucResetCount ;
    
    BOOLEAN     bCpuFirmwareFault ;

    BOOLEAN     bBufferedTagTransactionsExist ;
    BOOLEAN     bErrorLogEntriesExist ;
} GetDiagnosticStatusResponse ;

BS_BITSTREAM_INFO *pGetDiagnosticStatusResponse( void ) ;

/**************************************************************************************************
 *
 * Get Diagnostic Interface Status Response
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwModuleNumber ;
    UWORD       uwErrorNumber ;
} GetDiagnosticInterfaceStatusResponse ;

BS_BITSTREAM_INFO *pGetDiagnosticStatusResponse( void ) ;

/**************************************************************************************************
 *
 * Get Error Log Command
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwErrorLogNumber ;
} GetErrorLogCommand ;

BS_BITSTREAM_INFO *pGetErrorLogCommand( void ) ;

/**************************************************************************************************
 *
 * Get Error Log Response
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwErrorLogNumber ;
    UWORD       uwModuleNumber ;
    UWORD       uwErrorNumber ;
    UCHAR       ucHour ;
    UCHAR       ucMinute ;
    UCHAR       ucSecond ;
    UCHAR       ucHundredths ;
    UCHAR       ucMonth ;
    UCHAR       ucDay ;
    UCHAR       ucYear ;
} GetErrorLogResponse ;

BS_BITSTREAM_INFO *pGetErrorLogResponse( void ) ;

/**************************************************************************************************
 *
 * Get Number Of Error Logs Response
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwNumberOfErrorLogs ;
} GetNumberOfErrorLogsResponse ;

BS_BITSTREAM_INFO *pGetNumberOfErrorLogsResponse( void ) ;

/**************************************************************************************************
 *
 * Clear Error Logs Command
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwControlWord ;
} ClearErrorLogsCommand ;

BS_BITSTREAM_INFO *pClearErrorLogsCommand( void ) ;

/**************************************************************************************************
 *
 * Get LCI Communication Statistics Response
 *
 **************************************************************************************************/

typedef struct {
    ULONGWORD   ulTotalRxUdpPacketInterrupts ;
    ULONGWORD   ulTotalRxUdpPacketsDequeued ;
    ULONGWORD   ulTotalRxSerialMessages ;
    ULONGWORD   ulTotalRxMessages ;
    ULONGWORD   ulTotalTxMessages ;
    ULONGWORD   ulTotalRxDataAckMessages ;
    ULONGWORD   ulTotalTxDataAckMessages ;
    ULONGWORD   ulTotalRetransmitMessages ;
    ULONGWORD   ulTotalRetransmitTimeouts ;
} GetLCICommStatisticsResponse ;

BS_BITSTREAM_INFO *pGetLCICommStatisticsResponse( void ) ;

//
///**************************************************************************************************
// *
// * Get Serial Communication Statistics Response
// *
// **************************************************************************************************/
//
//typedef struct _GetSerialCommunicationStatisticsResponse {
//    ULONGWORD   ulTotalSerialRxMessages ;
//    ULONGWORD   ulTotalSerialRxCrcErrors ;
//    ULONGWORD   ulTotalSerialTxMessages ;
//    ULONGWORD   ulTotalSerialTxCrcErrors ;
//    ULONGWORD   ulTotalSerialHeartbeats ;
//    ULONGWORD   ulTotalSerialHeartbeatErrors ;
//} GetSerialCommunicationStatisticsResponse ;
//
//BS_BITSTREAM_INFO *pGetSerialCommunicationStatisticsResponse( void ) ;

/**************************************************************************************************
 *
 * Get UDP/IP Communication Statistics Response
 *
 **************************************************************************************************/

typedef struct _GetUdpIpCommunicationStatisticsResponse {
    ULONGWORD   ulTotalUdpIpRxMessages ;
    ULONGWORD   ulTotalUdpIpRxChecksumErrors ;
    ULONGWORD   ulTotalUdpIpTxMessages ;
    ULONGWORD   ulTotalUdpIpTxChecksumErrors ;
    ULONGWORD   ulTotalUdpIpHeartbeats ;
    ULONGWORD   ulTotalUdpIpHeartbeatErrors ;
} GetUdpIpCommunicationStatisticsResponse ;

BS_BITSTREAM_INFO *pGetUdpIpCommunicationStatisticsResponse( void ) ;

/**************************************************************************************************
 *
 * Get UDP/IP Core Network Statistics Response
 *
 **************************************************************************************************/

typedef struct _GetUdpIpCoreNetworkStatisticsResponse {
    ULONGWORD   ulTotalUdpIpCoreTxPackets ;
    ULONGWORD   ulTotalUdpIpCoreHighPriorityRxPackets ;
    ULONGWORD   ulTotalUdpIpCoreLowPriorityRxPackets ;
    ULONGWORD   ulTotalUdpIpCoreHighPriorityRxCorruptedPackets ;
    ULONGWORD   ulTotalUdpIpCoreLowPriorityRxCorruptedPackets ;
    UWORD       uwTotalUdpIpCoreRxChecksumErrors ;
    UWORD       uwTotalUdpIpCoreRxLengthErrors ;
    ULONGWORD   ulTotalUdpIpCoreNoTxBufferAvailableSendRejects ;
    ULONGWORD   ulTotalUdpIpCoreArpRxTimeouts ;
    ULONGWORD   ulTotalUdpIpCoreArpRxSuccessful ;
} GetUdpIpCoreNetworkStatisticsResponse ;

BS_BITSTREAM_INFO *pGetUdpIpCoreNetworkStatisticsResponse( void ) ;

/**************************************************************************************************
 *
 * Get System Communication Log Command
 *
 **************************************************************************************************/

typedef struct _GetSystemCommunicationLogCommand {
    UWORD       uwCommunicationLogNumber ;
} GetSystemCommunicationLogCommand ;

BS_BITSTREAM_INFO *pGetSystemCommunicationLogCommand( void ) ;   

/**************************************************************************************************
 *
 * Get System Communication Log Response
 *
 **************************************************************************************************/

typedef struct _GetSystemCommunicationLogResponse {     // TODO:
    UWORD       uwCommunicationLogNumber ;
    UCHAR       ucData[ 32 ] ;   // TODO: Data NOT DEFINED
} GetSystemCommunicationLogResponse ;

/**************************************************************************************************
 *
 * Get Number Of System Communication Logs Response
 *
 **************************************************************************************************/

typedef struct _GetNumberOfSystemCommunicationLogsResponse {
    UWORD       uwNumberOfSystemCommunicationLogs ;
} GetNumberOfSystemCommunicationLogsResponse ;

BS_BITSTREAM_INFO *pGetNumberOfSystemCommunicationLogsResponse( void ) ;

/*
 * Exported prototypes
 */

CHAR * sDiagnosticInterfaceCommand(
    TemporaryMemory             *pMemory,
    DiagnosticInterfaceCommand  eDIC
) ;

void vRequestDiagnosticPOSTStatus(
    CommandInterface        *pCI
) ;

void vRequestDiagnosticBISTStatus(
    CommandInterface        *pCI
) ;

CHAR *sDiagnosticInterfaceResponse(
    TemporaryMemory             *pMemory,
    DiagnosticInterfaceResponse eDIR
) ;

UWORD uwDiagnosticInterfaceGroupInitializer(
    CommandGroupInterface   *pCGI
) ;


#endif
