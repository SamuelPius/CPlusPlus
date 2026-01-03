#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_SystemInterface.c - MPI6000 System Interface Group functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains functions which communication with the System
*   Interface command group.
*
*+  Revision History:
*       12-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_groupinterface.h"
#include "mpi6000_events.h"
#include "mpi6000_console.h"
#include "mpi6000_systeminterface.h"
#include "mpi6000_modecommand.h"
#include "mpi6000_firmwaredownload.h"

CHAR *
sSystemInterfaceCommand(
    TemporaryMemory *pMemory,
    SystemInterfaceCommand eSIC
) {
    CS_VALUE_MAP_BEGIN( mapSystemInterfaceCommand )
        CS_VALUE_MAP( "Identify",                                           SIC_Identify ),
        CS_VALUE_MAP( "SetCommBaudRate",                                    SIC_SetCommBaudRate ),
        CS_VALUE_MAP( "GetCommBaudRate",                                    SIC_GetCommBaudRate ),
        CS_VALUE_MAP( "SetTimeAndDate",                                     SIC_SetTimeAndDate ),
        CS_VALUE_MAP( "GetTimeAndDate",                                     SIC_GetTimeAndDate ),
        CS_VALUE_MAP( "CpuFirmwareDownload",                                SIC_CpuFirmwareDownload ),
        CS_VALUE_MAP( "ResetReader",                                        SIC_ResetReader ),
        CS_VALUE_MAP( "GetBufferedTagTransaction",                          SIC_GetBufferedTagTransaction ),
        CS_VALUE_MAP( "GetNumberOfBufferedTagTransactions",                 SIC_GetNumberOfBufferedTagTransactions ),
        CS_VALUE_MAP( "DeleteAllBufferedTagTransactions",                   SIC_DeleteAllBufferedTagTransactions ),
        CS_VALUE_MAP( "GetSystemStartupStatus",                             SIC_GetSystemStartupStatus ),
        CS_VALUE_MAP( "GetLcInterfaceStatus",                               SIC_GetLcInterfaceStatus ),
        CS_VALUE_MAP( "GetSystemInterfaceStatus",                           SIC_GetSystemInterfaceStatus ),
        CS_VALUE_MAP( "GetDigBrdHdwrRemoteInventory",                       SIC_GetDigBrdHdwrRemoteInventory ),
        CS_VALUE_MAP( "GetDigBrdCpuBootFmwrRemoteInventory",                SIC_GetDigBrdCpuBootFmwrRemoteInventory ),
        CS_VALUE_MAP( "GetDigBrdCpuApplFmwrRemoteInventory",                SIC_GetDigBrdCpuApplFmwrRemoteInventory ),
        CS_VALUE_MAP( "GetDigBrdFpgaUdpIpCoreFmwrRemoteInventory",          SIC_GetDigBrdFpgaUdpIpCoreFmwrRemoteInventory ),        
        CS_VALUE_MAP( "SetUdpIpAddressAndPortNumber",                       SIC_SetUdpIpAddressAndPortNumber ),
        CS_VALUE_MAP( "GetUdpIpAddressAndPortNumber",                       SIC_GetUdpIpAddressAndPortNumber ),
        CS_VALUE_MAP( "SetUdpIpAddress",                                    SIC_SetUdpIpAddress ),
        CS_VALUE_MAP( "GetUdpIpAddress",                                    SIC_GetUdpIpAddress ),
        CS_VALUE_MAP( "GetUdpIpPortNumber",                                 SIC_GetUdpIpPortNumber ),
        CS_VALUE_MAP( "SetBufferedTagTransactionMode",                      SIC_SetBufferedTagTransactionMode ),
        CS_VALUE_MAP( "GetBufferedTagTransactionMode",                      SIC_GetBufferedTagTransactionMode ),
        CS_VALUE_MAP( "SetDataAcknowledgeTimeoutPeriod",                    SIC_SetDataAcknowledgeTimeoutPeriod ),
        CS_VALUE_MAP( "GetDataAcknowledgeTimeoutPeriod",                    SIC_GetDataAcknowledgeTimeoutPeriod ),
        CS_VALUE_MAP( "SetSwitchBufferedTransactionModeEnable",             SIC_SetSwitchBufferedTransactionModeEnable ),
        CS_VALUE_MAP( "GetSwitchBufferedTransactionModeEnable",             SIC_GetSwitchBufferedTransactionModeEnable ),
        CS_VALUE_MAP( "FpgaFirmwareDownload",                               SIC_FpgaFirmwareDownload ),
        CS_VALUE_MAP( "GetSystemSerialNumber",                              SIC_GetSystemSerialNumber ),
        CS_VALUE_MAP( "EraseEntireTagBufferSpace",                          SIC_EraseEntireTagBufferSpace ),
        CS_VALUE_MAP( "GetFirmwareVersionNumbers",                          SIC_GetFirmwareVersionNumbers ),
        CS_VALUE_MAP( "SetSecurityLevel",                                   SIC_SetSecurityLevel ),
        CS_VALUE_MAP( "GetSecurityLevel",                                   SIC_GetSecurityLevel ),
    CS_VALUE_MAP_END

    return( sFormatConstant( pMemory, mapSystemInterfaceCommand, (ULONGWORD) eSIC ) ) ;
}

CHAR *
sSystemInterfaceResponse(
    TemporaryMemory *pMemory,
    SystemInterfaceResponse eSIR
) {
    CS_VALUE_MAP_BEGIN( mapSystemInterfaceResponse )
        CS_VALUE_MAP( "AsynchronousCommandComplete",                        SIR_AsynchronousCommandComplete ),

        CS_VALUE_MAP( "SynchronousCommandComplete",                         SIR_SynchronousCommandComplete ),
        CS_VALUE_MAP( "AsynchronousFirmwareDownloadActive",                 SIR_AsynchronousFirmwareDownloadActive ),
        CS_VALUE_MAP( "AsynchronousFirmwareDownloadComplete",               SIR_AsynchronousFirmwareDownloadComplete ),
        CS_VALUE_MAP( "AsynchronousSRecordProcessed",                       SIR_AsynchronousSRecordProcessed ),
        
        CS_VALUE_MAP( "SynchronousQueuedMsgRateLowSetPointWarning",         SIR_SynchronousQueuedMsgRateLowSetPointWarning ),
        CS_VALUE_MAP( "SynchronousQueuedMsgRateHighSetPointWarning",        SIR_SynchronousQueuedMsgRateHighSetPointWarning ),
        CS_VALUE_MAP( "SynchronousInvalidControlWordError",                 SIR_SynchronousInvalidControlWordError ),

        CS_VALUE_MAP( "AsynchronousEraseFlashError",                        SIR_AsynchronousEraseFlashError ),
        CS_VALUE_MAP( "AsynchronousWriteFlashError",                        SIR_AsynchronousWriteFlashError ),
        CS_VALUE_MAP( "AsynchronousApplicationCodeChecksumError",           SIR_AsynchronousApplicationCodeChecksumError ),

        CS_VALUE_MAP( "UnsolicitedSystemStartupOKReadyForConfig",           SIR_UnsolicitedSystemStartupOKReadyForConfig ),
        CS_VALUE_MAP( "UnsolicitedSystemStartupError",                      SIR_UnsolicitedSystemStartupError ),
        CS_VALUE_MAP( "UnsolicitedSystemRuntimeError",                      SIR_UnsolicitedSystemRuntimeError ),
    CS_VALUE_MAP_END

    return( sFormatResponseCode( pMemory, mapSystemInterfaceResponse, (ULONGWORD) eSIR ) ) ;
}

/**************************************************************************************************
 *
 * System Identify Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSystemIdentifyResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSystemIdentifyResponse, 60 )
        BS_BITFIELD( SystemIdentifyResponse,                "Vendor Name",                          cVendorName,                    0,  15 * 8 ),
        BS_BITFIELD( SystemIdentifyResponse,                "Version ID",                           cVersionId,                15 * 8,  15 * 8 ),
        BS_BITFIELD( SystemIdentifyResponse,                "Part Number",                          cPartNumber,               30 * 8,  15 * 8 ),
        BS_BITFIELD( SystemIdentifyResponse,                "Serial Number",                        cSerialNumber,             45 * 8,  15 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSystemIdentifyResponse ) ;
}

/**************************************************************************************************
 *
 * Set Communications Baud Rate Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetCommunicationsBaudRateCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetCommunicationsBaudRateCommand, 1 )
        BS_BITFIELD( SetCommunicationsBaudRateCommand ,     "Baud Rate Code",               ucBaudRateCode,        0, -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetCommunicationsBaudRateCommand ) ;
}

/**************************************************************************************************
 *
 * Get Communications Baud Rate Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetCommunicationsBaudRateResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetCommunicationsBaudRateResponse, 1 )
        BS_BITFIELD( GetCommunicationsBaudRateResponse,     "Baud Rate Code",               ucBaudRateCode,        0, -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetCommunicationsBaudRateResponse ) ;
}

/**************************************************************************************************
 *
 * TimeAndDate - This structure is used to convey time data in several MPI6000 and client messages.
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pTimeAndDate( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamTimeAndDate, 7 )
        BS_BITFIELD( TimeAndDate,               "Hour",                     ucHour,                     0,  -8 ),
        BS_BITFIELD( TimeAndDate,               "Minute",                   ucMinute,                   8,  -8 ),
        BS_BITFIELD( TimeAndDate,               "Second",                   ucSecond,                  16,  -8 ),
        BS_BITFIELD( TimeAndDate,               "Hundredths",               ucHundredths,              24,  -8 ),
        BS_BITFIELD( TimeAndDate,               "Month",                    ucMonth,                   32,  -8 ),
        BS_BITFIELD( TimeAndDate,               "Day",                      ucDay,                     40,  -8 ),
        BS_BITFIELD( TimeAndDate,               "Year",                     ucYear,                    48,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamTimeAndDate ) ;
}

/**************************************************************************************************
 *
 * Set Time And Date Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetTimeAndDateCommand( void ) {
    return( pTimeAndDate() ) ;
}

void
vSendSetTimeCommand(
    CommandInterface        *pCI,
    TimeAndDate             *pTime
) {
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_SetTimeAndDate, pTime, pSetTimeAndDateCommand() ) ;
    pCI->ulLastResyncSeconds = ulGetCurrentTime() ;
}

/**************************************************************************************************
 *
 * Get Time And Date Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetTimeAndDateResponse( void ) {
    return( pTimeAndDate() ) ;
}

/**************************************************************************************************
 *
 * Reset Reader Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pResetReaderCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamResetReaderCommand, 2 )
        BS_BITFIELD( ResetReaderCommand,                    "Control Word",                 uwControlWord,         0,  -16 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamResetReaderCommand ) ;
}

void
vSendReaderResetCommand(
    CommandInterface        *pCI
) {
    ResetReaderCommand cmd ;
    cmd.uwControlWord = 0xA5A5 ;
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_ResetReader, &cmd, pResetReaderCommand() ) ;
}

void
vSendReaderReset(
    CommandInterface        *pCI
) {
    if ( pCI->pCfg->bSendHardResetCommand ) {
        /*
         * Note that the hard reset function is not supported by
         * all firmware versions.  Causes reader death.
         */
        vSendReaderResetHardCommand( pCI ) ;
    }
    else {
        /* 
         * Soft Reset
         */
        vBsClear( pCI->pbsCommandBuilder ) ;
        vBsSetBigEndian( pCI->pbsCommandBuilder ) ;
        vBsAppendByte( pCI->pbsCommandBuilder, pCI->ucOutMsgSeqNum ) ;
        vSerialize_CommandWord( pCI->pbsCommandBuilder, SCT_CommandRequest, CGI_SystemInterface ) ;
        vBsAppendByte( pCI->pbsCommandBuilder, 0 ) ;  // Command Sequence Number
        vBsAppendInt16( pCI->pbsCommandBuilder, SIC_ResetReader ) ;
        vBsAppendInt16( pCI->pbsCommandBuilder, 0xA5A5 ) ;
        vSendMessage( pCI, pCI->pbsCommandBuilder ) ;
        /*
        * Send the command again, in case the reader did not hear,
        * or rejected the messages based on the sequence number.
        */
        vBsClear( pCI->pbsCommandBuilder ) ;
        vBsSetBigEndian( pCI->pbsCommandBuilder ) ;
        vBsAppendByte( pCI->pbsCommandBuilder, pCI->ucOutMsgSeqNum + 1 ) ;
        vSerialize_CommandWord( pCI->pbsCommandBuilder, SCT_CommandRequest, CGI_SystemInterface ) ;
        vBsAppendByte( pCI->pbsCommandBuilder, 1 ) ;  // Command Sequence Number
        vBsAppendInt16( pCI->pbsCommandBuilder, SIC_ResetReader ) ;
        vBsAppendInt16( pCI->pbsCommandBuilder, 0xA5A5 ) ;
        vSendMessage( pCI, pCI->pbsCommandBuilder ) ;
    }
}

/**************************************************************************************************
 *
 * Get Buffered Tag Transaction
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetBufferedTagTransactionCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetBufferedTagTransactionCommand, 4 )
        BS_BITFIELD( GetBufferedTagTransactionCommand,      "Message Number",               ulMessageNumber,        0, -32 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetBufferedTagTransactionCommand ) ;
}

BS_BITSTREAM_INFO *
pGetBufferedTagTransactionResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetBufferedTagTransactionResponse, 4 )
        BS_BITFIELD( GetBufferedTagTransactionResponse,     "Message Number",               ulMessageNumber,        0, -32 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetBufferedTagTransactionResponse ) ;
}

void
vSendGetBufferedTagTransactionCommand(
    CommandInterface    *pCI,
    ULONGWORD           ulTransactionNumber
) {
    GetBufferedTagTransactionCommand cmd ;
    cmd.ulMessageNumber = ulTransactionNumber ;
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_GetBufferedTagTransaction, &cmd, pGetBufferedTagTransactionCommand() ) ;
}

/**************************************************************************************************
 *
 * Get Number Of Stored Tag Response Messages
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetNumberOfBufferedTagTransactionsResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetNumberOfBufferedTagTransactionsResponse, 4 )
        BS_BITFIELD( GetNumberOfBufferedTagTransactionsResponse,    "Number Of Messages",     ulNumberOfMessages,     0, -32 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetNumberOfBufferedTagTransactionsResponse ) ;
}

/**************************************************************************************************
 *
 * Delete Buffered Tag Transactions
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pDeleteAllBufferedTagTransactionsCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamDeleteBufferedTagTransactionsCommand, 2 )
        BS_BITFIELD( DeleteBufferedTagTransactionsCommand,          "Control Word",             uwControlWord,          0,  -16 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamDeleteBufferedTagTransactionsCommand ) ;
}

void
vSendDeleteAllBufferedTagTransactionsCommand(
    CommandInterface        *pCI
) {
    DeleteBufferedTagTransactionsCommand cmd ;
    cmd.uwControlWord = 0xA5A5 ;
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_DeleteAllBufferedTagTransactions, &cmd, pDeleteAllBufferedTagTransactionsCommand() ) ;
}


/**************************************************************************************************
 *
 * Get System Startup Status Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetSystemStartupStatusResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetSystemStartupStatusResponse, 10 )
        BS_BITFIELD( GetSystemStartupStatusResponse,    "Startup Module Number",            uwSystemStartupModuleNumber,    0,  -16 ),
        BS_BITFIELD( GetSystemStartupStatusResponse,    "Timer Initialization Status",      uwTimerInitializationStatus,   16,  -16 ),
        BS_BITFIELD( GetSystemStartupStatusResponse,    "BMU Initialization Status",        uwBMUInitializationStatus,     32,  -16 ),
        BS_BITFIELD( GetSystemStartupStatusResponse,    "Queue Create Status",              uwSystemQueueCreateStatus,     48,  -16 ),
        BS_BITFIELD( GetSystemStartupStatusResponse,    "Task Create Status",               uwSystemTaskCreateStatus,      64,  -16 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetSystemStartupStatusResponse ) ;
}

/**************************************************************************************************
 *
 * Get Lane Controller Interface Status Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetLCInterfaceStatusResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetLCInterfaceStatusResponse, 4 )
        BS_BITFIELD( GetLCInterfaceStatusResponse,      "Module Number",                    uwModuleNumber,                 0,  -16 ),
        BS_BITFIELD( GetLCInterfaceStatusResponse,      "Error Number",                     uwErrorNumber,                 16,  -16 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetLCInterfaceStatusResponse ) ;
}

/**************************************************************************************************
 *
 * Get System Interface Status Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetSystemInterfaceStatusResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetSystemInterfaceStatusResponse, 4 )
        BS_BITFIELD( GetSystemInterfaceStatusResponse,  "Module Number",                    uwModuleNumber,                 0,  -16 ),
        BS_BITFIELD( GetSystemInterfaceStatusResponse,  "Error Number",                     uwErrorNumber,                 16,  -16 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetSystemInterfaceStatusResponse ) ;
}

/**************************************************************************************************
 *
 * Get DigBrd Hardware Remote Inventory Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetDigBrdHardwareInventoryResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetDigBrdHardwareInventoryResponse, 60 )
        BS_BITFIELD( GetDigBrdHardwareInventoryResponse,    "Vendor Name",                  cVendorName,                    0,  15 * 8 ),
        BS_BITFIELD( GetDigBrdHardwareInventoryResponse,    "Version ID",                   cVersionId,                15 * 8,  15 * 8 ),
        BS_BITFIELD( GetDigBrdHardwareInventoryResponse,    "Part Number",                  cPartNumber,               30 * 8,  15 * 8 ),
        BS_BITFIELD( GetDigBrdHardwareInventoryResponse,    "Serial Number",                cSerialNumber,             45 * 8,  15 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetDigBrdHardwareInventoryResponse ) ;
}

/**************************************************************************************************
 *
 * Get DigBrd CPU Boot Firmware Inventory Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetDigBrdCpuFirmwareInventoryResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetDigBrdCpuFirmwareInventoryResponse, 45 )
        BS_BITFIELD( GetDigBrdCpuFirmwareInventoryResponse, "Vendor Name",                  cVendorName,                    0,  15 * 8 ),
        BS_BITFIELD( GetDigBrdCpuFirmwareInventoryResponse, "Version ID",                   cVersionId,                15 * 8,  15 * 8 ),
        BS_BITFIELD( GetDigBrdCpuFirmwareInventoryResponse, "Part Number",                  cPartNumber,               30 * 8,  15 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetDigBrdCpuFirmwareInventoryResponse ) ;
}

/**************************************************************************************************
 *
 * Get DigBrd Application Firmware Inventory Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetDigBrdApplicationInventoryResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetDigBrdApplicationInventoryResponse, 45 )
        BS_BITFIELD( GetDigBrdApplicationInventoryResponse, "Vendor Name",                  cVendorName,                    0,  15 * 8 ),
        BS_BITFIELD( GetDigBrdApplicationInventoryResponse, "Version ID",                   cVersionId,                15 * 8,  15 * 8 ),
        BS_BITFIELD( GetDigBrdApplicationInventoryResponse, "Part Number",                  cPartNumber,               30 * 8,  15 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetDigBrdApplicationInventoryResponse ) ;
}

/**************************************************************************************************
 *
 * Get DigBrd FPGA UDP/IP Inventory Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetDigBrdFpgaUdpIpInventoryResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetDigBrdFpgaUdpIpInventoryResponse, 45 )
        BS_BITFIELD( GetDigBrdFpgaUdpIpInventoryResponse,   "Vendor Name",                  cVendorName,                    0,  15 * 8 ),
        BS_BITFIELD( GetDigBrdFpgaUdpIpInventoryResponse,   "Version ID",                   cVersionId,                15 * 8,  15 * 8 ),
        BS_BITFIELD( GetDigBrdFpgaUdpIpInventoryResponse,   "Part Number",                  cPartNumber,               30 * 8,  15 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetDigBrdFpgaUdpIpInventoryResponse ) ;
}

/**************************************************************************************************
 *
 * Set UDP/IP Address and Port Number Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetUdpIpAddressAndPortNumberCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetUdpIpAddressAndPortNumberCommand, 6 )
        BS_BITFIELD( SetUdpIpAddressAndPortNumberCommand,   "IP Address",                   ulIpAddress,               0,  -32 ),
        BS_BITFIELD( SetUdpIpAddressAndPortNumberCommand,   "Port Number",                  uwPortNumber,             32,  -16 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetUdpIpAddressAndPortNumberCommand ) ;
}

/**************************************************************************************************
 *
 * Get UDP/IP Address And Port Number Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetUdpIpAddressAndPortNumberResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetUdpIpAddressAndPortNumberResponse, 6 )
        BS_BITFIELD( GetUdpIpAddressAndPortNumberResponse,  "IP Address",                   ulIpAddress,               0,  -32 ),
        BS_BITFIELD( GetUdpIpAddressAndPortNumberResponse,  "Port Number",                  uwPortNumber,             32,  -16 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetUdpIpAddressAndPortNumberResponse ) ;
}

/**************************************************************************************************
 *
 * Set UDP/IP IP Address Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetUdpIpAddressCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetUdpIpAddressCommand, 4 )
        BS_BITFIELD( SetUdpIpAddressCommand,                "IP Address",                   ulIpAddress,               0,  -32 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetUdpIpAddressCommand ) ;
}


PRIVATE UCHAR
ucHexValue(
    CHAR c
) {
    if ( ( c >= '0' ) && ( c <= '9' ) ) {
        return( (UCHAR) ( c - '0' ) ) ;
    }
    else if ( ( c >= 'A' ) && ( c <= 'F' ) ) {
        return( (UCHAR) ( c - 'A' + 10 ) ) ;
    }
    else if ( ( c >= 'a' ) && ( c <= 'f' ) ) {
        return( (UCHAR) ( c - 'a' + 10 ) ) ;
    }
    return( 0 ) ;    
}

PRIVATE ULONGWORD
ulParseIpAddress(
    CHAR        *sIpAddress
) {
    ULONGWORD ulResult = 0 ;
    ULONGWORD ulQuad = 0 ;
    CHAR c ;
    while ( ( c = *sIpAddress++ ) != 0 ) {
        if ( c == '.' ) {
            ulResult = ( ulResult << 8 ) + ulQuad ;
            ulQuad = 0 ;
        }
        else {
            ulQuad = ( ulQuad * 10 ) + ucHexValue( c ) ;
        }
    }
    ulResult = ( ulResult << 8 ) + ulQuad ;
    return( ulResult ) ;
}

CHAR *
sFormatIpAddress(
    TemporaryMemory *pMemory,
    ULONGWORD       ulIpAddress
) {
    CHAR *sBuffer = pcAllocateTemporaryMemory( pMemory, 20 ) ;
    sprintf( sBuffer, "%ld.%ld.%ld.%ld",
        ( ( ulIpAddress >> 24 ) & 0xFF ),
        ( ( ulIpAddress >> 16 ) & 0xFF ),
        ( ( ulIpAddress >>  8 ) & 0xFF ),
        ( ( ulIpAddress       ) & 0xFF ) ) ;
    return( sBuffer ) ;
}

void
vSetIpAddress(
    CommandInterface        *pCI
) {
    SetUdpIpAddressAndPortNumberCommand cmd ;
    cmd.ulIpAddress = ulParseIpAddress( pCI->pCfg->sIpAddress ) ;
    cmd.uwPortNumber = pCI->pCfg->uwUdpPortNumber ;
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_SetUdpIpAddressAndPortNumber, &cmd, pSetUdpIpAddressAndPortNumberCommand() ) ;
}

/**************************************************************************************************
 *
 * Get UDP/IP IP Address Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetUdpIpAddressResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetUdpIpAddressResponse, 4 )
        BS_BITFIELD( GetUdpIpAddressResponse,               "IP Address",                   ulIpAddress,               0,  -32 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetUdpIpAddressResponse ) ;
}

void
vGetIpAddress(
    CommandInterface        *pCI
) {
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_GetUdpIpAddressAndPortNumber, NULL, NULL ) ;
}

/**************************************************************************************************
 *
 * Get UDP/IP Port Number Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetUdpIpPortNumberResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetUdpIpPortNumberResponse, 2 )
        BS_BITFIELD( GetUdpIpPortNumberResponse,           "Port Number",                   uwPortNumber,               0,  -16 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetUdpIpPortNumberResponse ) ;
}

/**************************************************************************************************
 *
 * Set Buffered Tag Transaction Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetBufferedTagTransactionModeCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetBufferedTagTransactionModeCommand, 1 )
        BS_BITFIELD( SetBufferedTagTransactionModeCommand,  "Mode",                         ucMode,                 0,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetBufferedTagTransactionModeCommand ) ;
}

void
vSendSetBufferedTagTransactionMode(
    CommandInterface        *pCI,
    UCHAR                   ucMode
) {
    SetBufferedTagTransactionModeCommand cmd ;
    cmd.ucMode = ucMode ;
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_SetBufferedTagTransactionMode, &cmd, pSetBufferedTagTransactionModeCommand() ) ;
}

/**************************************************************************************************
 *
 * Get Buffered Tag Transaction Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetBufferedTagTransactionModeResponse( void ) {
    return( pSetBufferedTagTransactionModeCommand() ) ;
}

/**************************************************************************************************
 *
 * Set Data Acknowledge Timeout Period Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetDataAcknowledgeTimeoutPeriodCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetDataAcknowledgeTimeoutPeriodCommand, 3 )
        BS_BITFIELD( SetDataAcknowledgeTimeoutPeriodCommand,    "Communication Protocol",   ucCommProtocol,         0,  -8 ),
        BS_BITFIELD( SetDataAcknowledgeTimeoutPeriodCommand,    "Timeout Period",           uwTimeoutPeriod,        8,  -16 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetDataAcknowledgeTimeoutPeriodCommand ) ;
}

void
vSetDataAcknowledgeTimeoutPeriod(
    CommandInterface        *pCI,
    UWORD                   uwTimeoutPeriod
) {
    SetDataAcknowledgeTimeoutPeriodCommand cmd ;
    cmd.ucCommProtocol = 0 ;
    cmd.uwTimeoutPeriod = uwTimeoutPeriod ;
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_SetDataAcknowledgeTimeoutPeriod, &cmd, pSetDataAcknowledgeTimeoutPeriodCommand() ) ;
}

/**************************************************************************************************
 *
 * Get Data Acknowledge Timeout Period Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetDataAcknowledgeTimeoutPeriodCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetDataAcknowledgeTimeoutPeriodCommand, 1 )
        BS_BITFIELD( GetDataAcknowledgeTimeoutPeriodCommand,    "Communication Protocol",   ucCommProtocol,         0,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetDataAcknowledgeTimeoutPeriodCommand ) ;
}

/**************************************************************************************************
 *
 * Get Firmware Version Numbers Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetFirmwareVersionNumbersResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetFirmwareVersionNumbersResponse, 20 )
        BS_BITFIELD( GetFirmwareVersionNumbersResponse, "DigBrd CPU Boot Firmware",         ulDigBrdCpuBootFirmwareVersion,       0,  -32 ),
        BS_BITFIELD( GetFirmwareVersionNumbersResponse, "DigBrd CPU Application Firmware",  ulDigBrdApplicationFirmwareVersion,  32,  -32 ),
        BS_BITFIELD( GetFirmwareVersionNumbersResponse, "DigBrd FPGA1 Firmware",            ulDigBrdFPGA1FirmwareVersion,        64,  -32 ),
        BS_BITFIELD( GetFirmwareVersionNumbersResponse, "Daughter Board FPGA2 Firmware",    ulDaughterBrdFPGA2FirmwareVersion,   96,  -32 ),
        BS_BITFIELD( GetFirmwareVersionNumbersResponse, "RF Transceiver FPGA Firmware",     ulRfTransceiverFPGAFirmwareVersion, 128,  -32 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetFirmwareVersionNumbersResponse ) ;
}

/**************************************************************************************************
 *
 * Set Switch Buffered Transaction Mode Enable Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetSwitchBufferedTransactionModeEnableCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetSwitchBufferedTransactionModeEnableCommand, 1 )
        BS_BITFIELD( SetSwitchBufferedTransactionModeEnableCommand, "Enable",               ucEnable,                           0,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetSwitchBufferedTransactionModeEnableCommand ) ;
}

void
vSendSetSwitchBufferedTransactionModeEnableCommand(
    CommandInterface    *pCI,
    UCHAR               ucEnable
) {
    SetSwitchBufferedTransactionModeEnableCommand cmd ;
    cmd.ucEnable = ucEnable ;
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_SetSwitchBufferedTransactionModeEnable, &cmd, pSetSwitchBufferedTransactionModeEnableCommand() ) ;
}


/**************************************************************************************************
 *
 * Get Switch Buffered Transaction Mode Enable Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetSwitchBufferedTransactionModeEnableResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetSwitchBufferedTransactionModeEnableResponse, 1 )
        BS_BITFIELD( GetSwitchBufferedTransactionModeEnableResponse, "Enable",               ucEnable,                           0,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetSwitchBufferedTransactionModeEnableResponse ) ;
}

/**************************************************************************************************
 *
 * Get System Serial Number Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetSystemSerialNumberResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetSystemSerialNumberResponse, 15 )
        BS_BITFIELD( GetSystemSerialNumberResponse,     "Serial Number",                    ucSerialNumber,                        0,  8 * 15 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetSystemSerialNumberResponse ) ;
}

/**************************************************************************************************
 *
 * Get Security Level Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetSecurityLevelResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetSecurityLevelResponse, 17 )
        BS_BITFIELD( GetSecurityLevelResponse,          "Password",                         cPassword,                        0,  -8 * 16 ),
        BS_BITFIELD( GetSecurityLevelResponse,          "Command",                          ucCommand,                   8 * 16,   8 * 1 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetSecurityLevelResponse ) ;
}

/**************************************************************************************************
 *
 * Command Request Functions
 *
 **************************************************************************************************/

void
vSendSystemIdentifyCommand(
    CommandInterface        *pCI
) {
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_Identify, NULL, NULL ) ;
}

void
vSendGetTimeAndDateCommand(
    CommandInterface        *pCI
) {
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_GetTimeAndDate, NULL, NULL ) ;
}
void
vRequestSystemStartupStatus(
    CommandInterface    *pCI
) {
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_GetSystemStartupStatus, NULL, NULL ) ;
}

void
vRequestLcInterfaceStatus(
    CommandInterface    *pCI
) {
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_GetLcInterfaceStatus, NULL, NULL ) ;
}

void
vRequestSystemInterfaceStatus(
    CommandInterface    *pCI
) {
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_GetSystemInterfaceStatus, NULL, NULL ) ;
}

void
vSendGetNumberOfBufferedTransactionsCommand(
    CommandInterface    *pCI
) {
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_GetNumberOfBufferedTagTransactions, NULL, NULL ) ;
}

void
vSendGetBufferedTagTransactionModeCommand(
    CommandInterface    *pCI
) {
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_GetBufferedTagTransactionMode, NULL, NULL ) ;
}

void
vSendGetFirmwareVersionNumbersCommand(
    CommandInterface    *pCI
) {
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_GetFirmwareVersionNumbers, NULL, NULL ) ;
}

void
vSendGetSystemSerialNumberCommand(
    CommandInterface    *pCI
) {
    vPackAndSendCommand( pCI, CGI_SystemInterface, SIC_GetSystemSerialNumber, NULL, NULL ) ;
}


/**************************************************************************************************
 *
 * Buffered Transaction Functions
 *
 **************************************************************************************************/

void
vPurgeBufferedTransactions(
    CommandInterface        *pCI
) {
    if ( pCI->bLogActivity ) {
        CS_LPRINTF( "Purging buffered transactions.\n" ) ;
    }
    vSendDeleteAllBufferedTagTransactionsCommand( pCI ) ;
    vUpdateNumberOfBufferedTransactions( pCI, 0 ) ;
}

void
vProcessBufferedTransaction(
    CommandInterface        *pCI,
    UWORD                   uwResponseCode,
    ByteString              *pbsData
) {
    vProcessModeCommandAsynchronousResponse( pCI, uwResponseCode, pbsData, TRUE ) ;
    pCI->bClientBufferedFetchInProgress = FALSE ;
}

void
vReportBufferedTransactionsExist(
    CommandInterface        *pCI
) {
    vRequestNumberOfBufferedTransactions( pCI ) ;
}

void
vReportBufferedTransactionMode(
    CommandInterface        *pCI,
    UCHAR                   ucMode
) {
    if ( ucMode != pCI->ucBufferedTransactionMode ) {
        pCI->ucBufferedTransactionMode = ucMode ;
        vReportBufferedTransactionCountToClient( pCI ) ;
        if ( ucMode == 0 ) {
            if ( pCI->bLogActivity ) {
                CS_LPRINTF( "Buffered Transaction mode has been disabled.\n" ) ;
            }
        }
        else {
            if ( pCI->bLogActivity ) {
                CS_LPRINTF( "Buffered Transaction mode has been enabled.\n" ) ;
            }
        }
    }
}

void
vReportBufferedTransactionModeTransitionCompleted(
    CommandInterface        *pCI
) {
    /*
     * Set Buffered Mode completed, do a get buffered mode to
     * make sure that the current mode matches the requested mode.
     */
    vSendGetBufferedTagTransactionModeCommand( pCI ) ;
}


void
vRequestNumberOfBufferedTransactions( 
    CommandInterface        *pCI
) {
    vSendGetNumberOfBufferedTransactionsCommand( pCI ) ;
}

void
vRequestBufferedTagTransaction(
    CommandInterface    *pCI,
    ULONGWORD           ulTransactionNumber
) {
    pCI->bClientBufferedFetchInProgress = TRUE ;
    vSendGetBufferedTagTransactionCommand( pCI, ulTransactionNumber ) ;
}

void
vUpdateNumberOfBufferedTransactions(
    CommandInterface        *pCI,
    ULONGWORD               ulNumberOfMessages
) {
    if ( pCI->ulBufferedTransactions != ulNumberOfMessages ) {
        pCI->ulBufferedTransactions = ulNumberOfMessages ; 
        /*
        * Inform client, if applicable, of the existence of buffered transactions.
        */
        if ( pCI->pCfg->bClientSupportsBufferedTags ) {
            /*
             * Report new number of buffered transactions.
             */
            vReportBufferedTransactionCountToClient( pCI ) ;
        }
    }
}

ULONGWORD ulBCD(
    ULONGWORD ulBcd
) {
    ULONGWORD ulResult = 0 ;
    ULONGWORD ulDecade = 1 ;
    int i ;
    for ( i = 0 ; i < 8 ; i++ ) {
        ULONGWORD ulDigit ;
        if ( ulBcd == 0 ) break ;
        ulDigit = ulBcd & 0xF ;
        ulResult = ( ( ulResult + ( ulDigit * ulDecade ) ) ) ;
        ulBcd = ulBcd >> 4 ;
        ulDecade = ulDecade * 10 ;
    }
    return( ulResult ) ;
}

CHAR *
sVersionNumber(
    CommandInterface        *pCI,
    ULONGWORD               ulVersionNumber
) {
    CHAR        *sResult = pcAllocateTemporaryMemory( pCI->pMemory, 64 ) ;
    
    ULONGWORD   ulMinorVersion =    ulBCD(   ulVersionNumber         & 0xFF ) ;
    ULONGWORD   ulMajorVersion =    ulBCD( ( ulVersionNumber >> 8 )  & 0xFF ) ;
    ULONGWORD   ulPrototypeFlag =   ulBCD( ( ulVersionNumber >> 16 ) & 0x0F ) ;
    ULONGWORD   ulFirmwareType =    ulBCD( ( ulVersionNumber >> 20 ) & 0x0F ) ;
    ULONGWORD   ulApplicationFlag = ulBCD( ( ulVersionNumber >> 24 ) & 0xFF ) ;    
    sprintf( sResult, "%02lu.%lu.%lu.%02lu.%02lu", ulApplicationFlag, 
        ulFirmwareType, ulPrototypeFlag, ulMajorVersion, ulMinorVersion ) ;
    return( sResult ) ;
}


PRIVATE UWORD
uwSystemInterfaceGroupHandler(
    void                    *pvCGI,
    CommandMessageHeader    *pHdr,
    ByteString              *pbsData
) {
    CommandGroupInterface *pCGI = pvCGI ;
    CommandInterface *pCI = pCGI->pvCommandInterface ;
    UWORD uwCommandCode ;
    UWORD uwResponseCode ;
    UWORD uwResponseFlags = 0 ;

    uwResponseCode = uwBsGetNextInt16( pbsData ) ;
    /*
     * Unsolicited Status 
     */
    if ( pHdr->eCommandType & SCT_UnsolicitedStatus ) {
        switch ( uwResponseCode ) {
            case SIR_UnsolicitedSystemRuntimeError : {
                vDeclareFault( pCI->pSystemTasks ) ;
                break ;
            }
            case SIR_AsynchronousFirmwareDownloadActive : {
                if ( pCI->bFirmwareDownloadInProgress ) {
                    /*
                     * Reader is acknowledging our request to download new firmware and should now be ready
                     */
                    vDeclareOperationalEvent( pCI, OpEvent_FirmwareDownloadStarting ) ;
                    /*
                     * Send first S-record to reader, if one is available
                     */
                    vSendNextFirmwareRecordToReader( pCI ) ;
                }
                else {
                    /*
                     * Reader has started up and was either in the process of downloading
                     * new firmware when it was interrupted or it is otherwise unhappy 
                     * with the current application firmware.
                     *
                     * Declare a fault to notify the client that the reader can not be used
                     * at this time - until new firmware is downloaded.
                     */
                    if ( bGetFaultState( pCI->pApplicationFirmwareChecksumFault ) ) {
                        CS_LPRINTF( "Reader reports unexpected firmware download active state.\n" ) ;
                        vDeclareFault( pCI->pApplicationFirmwareChecksumFault ) ;
                    }
                }
                break ;
            }            
            default : {
                vHandleCommonUnsolicitedResponses( pCI, pCGI, uwResponseCode, pbsData ) ;
                break ;
            }
        }
    }
    else {
        /*
         * Response to a previously issued command.
         */
        switch( uwResponseCode ) {
            case SIR_SynchronousCommandComplete :
            case SIR_AsynchronousCommandComplete : {
                vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                uwCommandCode = uwBsGetNextInt16( pbsData ) ;
                vLogCommandResponse( pCI, pCGI, uwResponseCode, uwCommandCode ) ;
                switch ( uwCommandCode ) {   
                    case SIC_Identify : {
                        SystemIdentifyResponse msg ;
                        if ( bUnpackGroupMessageBitStream( pCI,  pSystemIdentifyResponse(), pbsData, &msg, sizeof msg ) ) {
                            
                            memcpy( pCI->cVendorName, msg.cVendorName, min( sizeof msg.cVendorName, sizeof pCI->cVendorName ) ) ;
                            pCI->cVendorName[ ( sizeof pCI->cVendorName ) - 1 ] = 0 ;
                        
                            memcpy( pCI->cVersionNumber, msg.cVersionId, min( sizeof msg.cVersionId, sizeof pCI->cVersionNumber ) ) ;
                            pCI->cVersionNumber[ ( sizeof pCI->cVersionNumber ) - 1 ] = 0 ;
                        
                            memcpy( pCI->cPartNumber, msg.cPartNumber, min( sizeof msg.cPartNumber, sizeof pCI->cPartNumber ) ) ;
                            pCI->cPartNumber[ ( sizeof pCI->cPartNumber ) - 1 ] = 0 ;
                        
                            memcpy( pCI->cReaderSerialNumber2, msg.cSerialNumber, min( sizeof msg.cSerialNumber, sizeof pCI->cReaderSerialNumber2 ) ) ;
                            pCI->cReaderSerialNumber2[ ( sizeof pCI->cReaderSerialNumber2 ) - 1 ] = 0 ;
                        }
                        if ( pCI->eOpState == OpState_AwaitingCommunication ) {
                            vDeclareOperationalEvent( pCI, OpEvent_CommResponseReceived ) ;
                        }
                        break ;
                    }
                    case SIC_SetCommBaudRate : {
                        break ;
                    }
                    case SIC_GetCommBaudRate : {
                        GetCommunicationsBaudRateResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetCommunicationsBaudRateResponse(), pbsData, &response, sizeof response ) ) {
                        }
                        break ;
                    }
                    case SIC_SetTimeAndDate : {
                        break ;
                    }
                    case SIC_GetTimeAndDate : {
                        /*
                         * Provide a test of the readers time keeping system.
                         */
                        if ( pCI->pCfg->uwStatusMask & 0x0100 ) {
                            GetTimeAndDateResponse msg ;
                            if ( bUnpackGroupMessageBitStream( pCI, pGetTimeAndDateResponse(), pbsData, &msg, sizeof msg ) ) {
                                TimeAndDate time ;
                                time.ucYear = msg.ucYear ;
                                time.ucMonth = msg.ucMonth ;
                                time.ucDay = msg.ucDay ;
                                time.ucHour = msg.ucHour ;
                                time.ucMinute = msg.ucMinute ;
                                time.ucSecond = msg.ucSecond ;
                                if ( pCI->pCfg->uwStatusMask & 0x0200 ) {
                                    time.ucHundredths = 0 ;
                                }
                                else {
                                    time.ucHundredths = 99 ;
                                }
                                vSendSetTimeCommand( pCI, &time ) ;
                            }
                        }
                        break ;
                    }
                    case SIC_CpuFirmwareDownload : {
                        /*
                         * The reader does not ordinarily report completion for this command.
                         * 
                         * See the processing for SIR_AsynchronousFirmwareDownloadActive.
                         */
                        break ;
                    }
                    case SIC_ResetReader : {
                        break ;
                    }
                    case SIC_GetBufferedTagTransaction : {
                        pCI->ulMostRecentUnbufferedTransaction = ulBsGetNextInt32( pbsData ) ;
                        uwResponseCode = uwBsGetNextInt16( pbsData ) ;
                        vProcessBufferedTransaction( pCI, uwResponseCode, pbsData ) ;
                        break ;
                    }
                    case SIC_GetNumberOfBufferedTagTransactions : {
                        GetNumberOfBufferedTagTransactionsResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetNumberOfBufferedTagTransactionsResponse(), pbsData, &response, sizeof response ) ) {
                            vUpdateNumberOfBufferedTransactions( pCI, response.ulNumberOfMessages ) ;
                        }
                        break ;
                    }
                    case SIC_DeleteAllBufferedTagTransactions : {
                        /*
                         * Stored transactions deleted.
                         */
                        vUpdateNumberOfBufferedTransactions( pCI, 0 ) ;
                        break ;
                    }
                    case SIC_GetSystemStartupStatus : {
                        GetSystemStartupStatusResponse msg ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetSystemStartupStatusResponse(), pbsData, &msg, sizeof msg ) ) {
                            vSetFaultState( pCI->pSystemTimers,     (BOOLEAN) ( msg.uwTimerInitializationStatus != 0 ) ) ;
                            vSetFaultState( pCI->pBMU,              (BOOLEAN) ( msg.uwBMUInitializationStatus != 0 ) ) ;
                            vSetFaultState( pCI->pSystemQueues,     (BOOLEAN) ( msg.uwSystemQueueCreateStatus != 0 ) ) ;
                            vSetFaultState( pCI->pSystemTasks,      (BOOLEAN) ( msg.uwSystemTaskCreateStatus != 0 ) ) ;
                        }                        
                        vDeclareOperationalEvent( pCI, OpEvent_SystemStartupStatusReported ) ;
                        break ;
                    }
                    case SIC_GetLcInterfaceStatus : {
                        GetLCInterfaceStatusResponse msg ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetLCInterfaceStatusResponse(), pbsData, &msg, sizeof msg ) ) {
                            pCI->pLcInterface->ulState = msg.uwErrorNumber ;
                            if ( msg.uwErrorNumber != 0 ) {
                                vDeclareFault( pCI->pLcInterface ) ;
                            }
                            else {
                                vClearFault( pCI->pLcInterface ) ;                                                                
                            }
                            vDeclareOperationalEvent( pCI, OpEvent_LcInterfaceStatusReported ) ;                            
                        }
                        break ;
                    }
                    case SIC_GetSystemInterfaceStatus : {
                        GetSystemInterfaceStatusResponse msg ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetSystemInterfaceStatusResponse(), pbsData, &msg, sizeof msg ) ) {
                            vDeclareOperationalEvent( pCI, OpEvent_SystemInterfaceStatusReported ) ;
                        }
                        break ;
                    }
                    case SIC_GetDigBrdHdwrRemoteInventory : {
                        GetDigBrdHardwareInventoryResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetDigBrdHardwareInventoryResponse(), pbsData, &response, sizeof response ) ) {
                        }
                        break ;
                    }
                    case SIC_GetDigBrdCpuBootFmwrRemoteInventory : {
                        GetDigBrdCpuFirmwareInventoryResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetDigBrdCpuFirmwareInventoryResponse(), pbsData, &response, sizeof response ) ) {
                        }
                        break ;
                    }
                    case SIC_GetDigBrdCpuApplFmwrRemoteInventory : {
                        GetDigBrdApplicationInventoryResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetDigBrdApplicationInventoryResponse(), pbsData, &response, sizeof response ) ) {
                        }
                        break ;
                    }
                    case SIC_GetDigBrdFpgaUdpIpCoreFmwrRemoteInventory : {
                        GetDigBrdFpgaUdpIpInventoryResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetDigBrdApplicationInventoryResponse(), pbsData, &response, sizeof response ) ) {
                        }
                        break ;
                    }
                    case SIC_SetUdpIpAddressAndPortNumber : {
                        if ( ( pCI->eOpState == OpState_AwaitingSetIpAddressCommandCompletion ) ||
                             ( pCI->eOpState == OpState_AwaitingSetIpAddressCommandCompletion2 ) ) {
                            vDeclareOperationalEvent( pCI, OpEvent_SetIpAddressCommandCompleted ) ;
                        }
                        break ;
                    }
                    case SIC_GetUdpIpAddressAndPortNumber : {
                        GetUdpIpAddressAndPortNumberResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetUdpIpAddressAndPortNumberResponse(), pbsData, &response, sizeof response ) ) {
                            if ( pCI->pCfg->sIpAddress ) {
                                if ( response.ulIpAddress != ulParseIpAddress( pCI->pCfg->sIpAddress ) ) {
                                    CS_LPRINTF( "IP Address does not match configured value, reported = %s, configured = %s.\n",
                                        sFormatIpAddress( pCI->pMemory, response.ulIpAddress ), pCI->pCfg->sIpAddress ) ;
                                }
                                if ( response.uwPortNumber != pCI->pCfg->uwUdpPortNumber ) {
                                    CS_LPRINTF( "UDP Port Number does not match configured value, reported = %d, configured = %d.\n",
                                        response.uwPortNumber, pCI->pCfg->uwUdpPortNumber ) ;
                                }
                                if ( ( response.ulIpAddress == ulParseIpAddress( pCI->pCfg->sIpAddress ) ) &&
                                     ( response.uwPortNumber != pCI->pCfg->uwUdpPortNumber ) ) {
                                    CS_LPRINTF( "IP Address confirmed.\n" ) ;
                                
                                }
                            }
                            else {
                                CS_LPRINTF( "Reported IP Address = %s, UDP Port Number = %d.\n",
                                    sFormatIpAddress( pCI->pMemory, response.ulIpAddress ), response.uwPortNumber ) ;
                            }
                        }
                        vDeclareOperationalEvent( pCI, OpEvent_SetIpAddressCommandCompleted ) ;
                        break ;
                    }
                    case SIC_SetUdpIpAddress : {
                        break ;
                    }
                    case SIC_GetUdpIpAddress : {
                        GetUdpIpAddressResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetUdpIpAddressResponse(), pbsData, &response, sizeof response ) ) {
                        }
                        break ;
                    }
                    case SIC_GetUdpIpPortNumber : {
                        GetUdpIpPortNumberResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetUdpIpPortNumberResponse(), pbsData, &response, sizeof response ) ) {
                        }
                        break ;
                    }                    
                    case SIC_SetBufferedTagTransactionMode : {
                        vReportBufferedTransactionModeTransitionCompleted( pCI ) ;
                        break ;
                    }
                    case SIC_GetBufferedTagTransactionMode : {
                        GetBufferedTagTransactionModeResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetBufferedTagTransactionModeResponse(), pbsData, &response, sizeof response ) ) {
                            vReportBufferedTransactionMode( pCI, response.ucMode ) ;
                        }
                        break ;
                    }
                    case SIC_SetDataAcknowledgeTimeoutPeriod : {
                        break ;
                    }
                    case SIC_GetDataAcknowledgeTimeoutPeriod : {
                        break ;
                    }
                    case SIC_SetSwitchBufferedTransactionModeEnable : {
                        break ;
                    }
                    case SIC_GetSwitchBufferedTransactionModeEnable : {
                        break ;
                    }
                    case SIC_FpgaFirmwareDownload : {
                        break ;
                    }
                    case SIC_GetSystemSerialNumber : {
                        GetSystemSerialNumberResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetSystemSerialNumberResponse(), pbsData, &response, sizeof response ) ) {
                            memcpy( pCI->cReaderSerialNumber, response.ucSerialNumber, min( sizeof response.ucSerialNumber, sizeof pCI->cReaderSerialNumber ) ) ;
                            pCI->cReaderSerialNumber[ ( sizeof pCI->cReaderSerialNumber ) - 1 ] = 0 ;
                        }
                        break ;
                    }
                    case SIC_EraseEntireTagBufferSpace : {
                        break ;
                    }
                    case SIC_GetFirmwareVersionNumbers : {
                        GetFirmwareVersionNumbersResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetFirmwareVersionNumbersResponse(), pbsData, &response, sizeof response ) ) {
                            pCI->ulDigBrdCpuBootFirmwareVersion = response.ulDigBrdCpuBootFirmwareVersion ;
                            pCI->ulDigBrdApplicationFirmwareVersion = response.ulDigBrdApplicationFirmwareVersion ;
                            pCI->ulDigBrdFPGA1FirmwareVersion = response.ulDigBrdFPGA1FirmwareVersion ;
                            pCI->ulDaughterBrdFPGA2FirmwareVersion = response.ulDaughterBrdFPGA2FirmwareVersion ;
                            pCI->ulRfTransceiverFPGAFirmwareVersion = response.ulRfTransceiverFPGAFirmwareVersion ;
                        
                            CS_LPRINTF( "%-32s: %s\n", "CPU Boot Firmware",             sVersionNumber( pCI, pCI->ulDigBrdCpuBootFirmwareVersion ) ) ;
                            CS_LPRINTF( "%-32s: %s\n", "CPU Application Firmware",      sVersionNumber( pCI, pCI->ulDigBrdApplicationFirmwareVersion ) ) ;
                            CS_LPRINTF( "%-32s: %s\n", "FPGA 1 Firmware",               sVersionNumber( pCI, pCI->ulDigBrdFPGA1FirmwareVersion ) ) ;
                            CS_LPRINTF( "%-32s: %s\n", "FPGA 2 Firmware",               sVersionNumber( pCI, pCI->ulDaughterBrdFPGA2FirmwareVersion ) ) ;
                            CS_LPRINTF( "%-32s: %s\n", "RF Transceiver FPGA Firmware",  sVersionNumber( pCI, pCI->ulRfTransceiverFPGAFirmwareVersion ) ) ;
                        
                            if ( !bGetFaultState( pCI->pApplicationFirmwareChecksumFault ) ) {
                                if ( ( pCI->ulDigBrdApplicationFirmwareVersion != 0 ) &&
                                     ( pCI->ulDigBrdFPGA1FirmwareVersion != 0 ) ) {
                                    vClearFault( pCI->pApplicationFirmwareChecksumFault ) ;
                                }
                            }
                        }
                        break ;
                    }
                    default : {
                        vLogNoCommandResponseHandler( pCI, pCGI, uwResponseCode, uwCommandCode ) ;
                        break ;
                    }
                } /* switch( uwCommandCode ) */
                break ;
            }   /* end case SIR_SynchronousCommandComplete */
            case SIR_SynchronousInvalidControlWordError : {
                /*
                 * Reset command did not have correct control word, retry command.
                 */
                break ;
            }
            case SIR_AsynchronousFirmwareDownloadActive : {
                /*
                 * Reader is acknowledging our request to download new firmware and should now be ready
                 */
                vDeclareOperationalEvent( pCI, OpEvent_FirmwareDownloadStarting ) ;
                /*
                 * Send first S-record to reader, if one is available
                 */
                vSendNextFirmwareRecordToReader( pCI ) ;
                break ;
            }
            case SIR_AsynchronousFirmwareDownloadComplete : {
                /*
                 * Send completion notification to download client
                 */
                vFirmwareDownloadComplete( pCI ) ;
                break ;
            }
            case SIR_AsynchronousSRecordProcessed : {
                /*
                 * Reader is ready for next S-Record
                 */
                vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                vSendNextFirmwareRecordToReader( pCI ) ;
                if ( pCI->eOpState != OpState_DownloadingFirmware ) {
                    CS_LPRINTF( "AsynchronousSRecordProcessed message received while not in DownloadingFirmware state.\n" ) ;
                }
                break ;
            }
            case SIR_AsynchronousApplicationCodeChecksumError : {
                vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                vDeclareFault( pCI->pApplicationFirmwareChecksumFault ) ;
                vFirmwareDownloadError( pCI, FIRMWARE_DOWNLOAD_STATUS_ERROR_BAD_CHECKSUM ) ;
                break ;
            }
            case SIR_AsynchronousSRecordChecksumError : {
                vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                vFirmwareDownloadError( pCI, FIRMWARE_DOWNLOAD_STATUS_ERROR_BAD_CHECKSUM ) ;
                break ;
            }
            case SIR_AsynchronousEraseFlashError : {
                vDeclareFault( pCI->pFlashEraser ) ;
                break ;
            }
            case SIR_AsynchronousWriteFlashError : {
                vDeclareFault( pCI->pFlashWriter ) ;
                break ;
            }
            default : {
                uwResponseFlags = uwHandleCommonResponses( pCI, pCGI, uwResponseCode, pbsData ) ;
                break ;
            }
        }
    }
    return( uwResponseFlags ) ;
}

UWORD
uwSystemInterfaceGroupInitializer(
    CommandGroupInterface   *pCGI
) {
    CommandInterface        *pCI = (CommandInterface*) pCGI->pvCommandInterface ;
    
    pCGI->pHandler = uwSystemInterfaceGroupHandler ;
    /*
     * System Interface Devices
     */
    pCI->pLcInterface =                 pAddHardwareComponent( pCI->pFaultManager, "LC Interface",          AVI_REASON_LC_INTERFACE_FAULT,          160 ) ;
    pCI->pSystemTimers =                pAddHardwareComponent( pCI->pFaultManager, "System Timers",         AVI_REASON_SYSTEM_TIMER_FAULT,          150 ) ;
    pCI->pBMU =                         pAddHardwareComponent( pCI->pFaultManager, "BMU",                   AVI_REASON_BMU_INIT_FAULT,              150 ) ;
    pCI->pSystemQueues =                pAddHardwareComponent( pCI->pFaultManager, "System Queues",         AVI_REASON_SYSTEM_QUEUE_INIT_FAULT,     150 ) ;
    pCI->pSystemTasks =                 pAddHardwareComponent( pCI->pFaultManager, "System Tasks",          AVI_REASON_TASK_INIT_FAULT,             150 ) ;

    pCI->pFlashEraser =                 pAddHardwareComponent( pCI->pFaultManager, "Flash Eraser",          AVI_REASON_ERASE_FLASH_FAULT,           195 ) ;
    pCI->pFlashWriter =                 pAddHardwareComponent( pCI->pFaultManager, "Flash Writer",          AVI_REASON_WRITE_FLASH_FAULT,           195 ) ;
    
    pCI->pReaderMaintenance =           pAddHardwareComponent( pCI->pFaultManager, "Reader Maintenance",    AVI_REASON_READER_MAINTENANCE_IN_PROGRESS, 220 ) ; 
    return( 0 ) ;
}
