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

#ifndef _mpi6000_systeminterface
#define _mpi6000_systeminterface


#include "mpi6000_msgs.h"

typedef enum {
    SIC_Identify                                        = 0x0000,
    SIC_SetCommBaudRate                                 = 0x0001,
    SIC_GetCommBaudRate                                 = 0x0002,
    SIC_SetTimeAndDate                                  = 0x0003,
    SIC_GetTimeAndDate                                  = 0x0004,
    SIC_CpuFirmwareDownload                             = 0x0005,
    SIC_ResetReader                                     = 0x0006,
    SIC_GetBufferedTagTransaction                       = 0x0007,
    SIC_GetNumberOfBufferedTagTransactions              = 0x0008,
    SIC_DeleteAllBufferedTagTransactions                = 0x0009,
    SIC_GetSystemStartupStatus                          = 0x000A,
    SIC_GetLcInterfaceStatus                            = 0x000B,
    SIC_GetSystemInterfaceStatus                        = 0x000C,
    SIC_GetDigBrdHdwrRemoteInventory                    = 0x000D,
    SIC_GetDigBrdCpuBootFmwrRemoteInventory             = 0x000E,
    SIC_GetDigBrdCpuApplFmwrRemoteInventory             = 0x000F,
    SIC_GetDigBrdFpgaUdpIpCoreFmwrRemoteInventory       = 0x0010,
    SIC_SetUdpIpAddressAndPortNumber                    = 0x0011,
    SIC_GetUdpIpAddressAndPortNumber                    = 0x0012,
    SIC_SetUdpIpAddress                                 = 0x0013,
    SIC_GetUdpIpAddress                                 = 0x0014,
    SIC_GetUdpIpPortNumber                              = 0x0015,
    SIC_SetBufferedTagTransactionMode                   = 0x0016,
    SIC_GetBufferedTagTransactionMode                   = 0x0017,
    SIC_SetDataAcknowledgeTimeoutPeriod                 = 0x0018,
    SIC_GetDataAcknowledgeTimeoutPeriod                 = 0x0019,
    SIC_SetSwitchBufferedTransactionModeEnable          = 0x001A,
    SIC_GetSwitchBufferedTransactionModeEnable          = 0x001B,
    SIC_FpgaFirmwareDownload                            = 0x001C,
    SIC_GetSystemSerialNumber                           = 0x001F,
    SIC_EraseEntireTagBufferSpace                       = 0x0020,
    SIC_GetFirmwareVersionNumbers                       = 0x0021,
    
    SIC_SetFpgaLoadValidBit                             = 0x0022,
    SIC_GetFpgaLoadValidBit                             = 0x0023,
    
    SIC_SetSecurityLevel                                = 0x0024,
    SIC_GetSecurityLevel                                = 0x0025
} SystemInterfaceCommand ;

typedef enum {
    SIR_SynchronousCommandComplete                      = 0x8800,
    SIR_SynchronousCommandInProgress                    = 0x8801,

    SIR_SynchronousQueuedMsgRateLowSetPointWarning      = 0x8400,
    SIR_SynchronousQueuedMsgRateHighSetPointWarning     = 0x8401,
    SIR_SynchronousInvalidControlWordError              = 0x820A,

    SIR_AsynchronousCommandComplete                     = 0x4800,
    SIR_AsynchronousCommandInProgress                   = 0x4801,
    SIR_AsynchronousFirmwareDownloadActive              = 0x4802,
    SIR_AsynchronousFirmwareDownloadComplete            = 0x4803,
    SIR_AsynchronousSRecordProcessed                    = 0x4804,

    SIR_AsynchronousApplicationCodeChecksumError        = 0x420C,
    SIR_AsynchronousSRecordChecksumError                = 0x420D,
    SIR_AsynchronousEraseFlashError                     = 0x420E,
    SIR_AsynchronousWriteFlashError                     = 0x420F,

    SIR_UnsolicitedSystemStartupOKReadyForConfig        = 0x2800,

    SIR_UnsolicitedSystemStartupError                   = 0x2200,
    SIR_UnsolicitedSystemRuntimeError                   = 0x2201,
} SystemInterfaceResponse ;


/**************************************************************************************************
 *
 * System Identify Response
 *
 **************************************************************************************************/

typedef struct {
    CHAR        cVendorName[ 15 ] ;
    CHAR        cVersionId[ 15 ] ;
    CHAR        cPartNumber[ 15 ] ;
    CHAR        cSerialNumber[ 15 ] ;
} SystemIdentifyResponse ;

/**************************************************************************************************
 *
 * Set Communications Baud Rate
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucBaudRateCode ;
} SetCommunicationsBaudRateCommand ;

BS_BITSTREAM_INFO *pSetCommunicationsBaudRateCommand( void ) ;

typedef struct {
    UCHAR       ucBaudRateCode ;
} GetCommunicationsBaudRateResponse ;

BS_BITSTREAM_INFO *pGetCommunicationsBaudRateResponse( void ) ;


BS_BITSTREAM_INFO *pTimeAndDate( void ) ;

/**************************************************************************************************
 *
 * Set Time And Date Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucHour ;
    UCHAR       ucMinute ;
    UCHAR       ucSecond ;
    UCHAR       ucHundredths ;
    UCHAR       ucMonth ;
    UCHAR       ucDay ;
    UCHAR       ucYear ;
} SetTimeAndDateCommand ;

BS_BITSTREAM_INFO *pSetTimeAndDateCommand( void ) ;

/**************************************************************************************************
 *
 * Get Time And Date Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucHour ;
    UCHAR       ucMinute ;
    UCHAR       ucSecond ;
    UCHAR       ucHundredths ;
    UCHAR       ucMonth ;
    UCHAR       ucDay ;
    UCHAR       ucYear ;
} GetTimeAndDateResponse ;

BS_BITSTREAM_INFO *pGetTimeAndDateResponse( void ) ;

/**************************************************************************************************
 *
 * Reset Reader Command
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwControlWord ;
} ResetReaderCommand ;

BS_BITSTREAM_INFO *pResetReaderCommand( void ) ;

/**************************************************************************************************
 *
 * Get Buffered Tag Transaction Command
 *
 **************************************************************************************************/

typedef struct {
    ULONGWORD   ulMessageNumber ;
} GetBufferedTagTransactionCommand ;

BS_BITSTREAM_INFO *pGetBufferedTagTransactionCommand( void ) ;

typedef struct {
    ULONGWORD   ulMessageNumber ;
} GetBufferedTagTransactionResponse ;

BS_BITSTREAM_INFO *pGetBufferedTagTransactionResponse( void ) ;

/**************************************************************************************************
 *
 * Get Number Of Buffered Tag Transactions Response
 *
 **************************************************************************************************/

typedef struct {
    ULONGWORD   ulNumberOfMessages ;
} GetNumberOfBufferedTagTransactionsResponse ;

BS_BITSTREAM_INFO *pGetNumberOfBufferedTagTransactionsResponse( void ) ;

/**************************************************************************************************
 *
 * Delete Buffered Tag Transactions Command
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwControlWord ;
} DeleteBufferedTagTransactionsCommand ;

BS_BITSTREAM_INFO *pDeleteAllBufferedTagTransactionsCommand( void ) ;

/**************************************************************************************************
 *
 * Get System Startup Status Response
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwSystemStartupModuleNumber ;
    UWORD       uwTimerInitializationStatus ;
    UWORD       uwBMUInitializationStatus ;
    UWORD       uwSystemQueueCreateStatus ;
    UWORD       uwSystemTaskCreateStatus ;
} GetSystemStartupStatusResponse ;

BS_BITSTREAM_INFO *pGetSystemStartupStatusResponse( void ) ;

/**************************************************************************************************
 *
 * Get Lane Controller Interface Response
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwModuleNumber ;
    UWORD       uwErrorNumber ;
} GetLCInterfaceStatusResponse ;

BS_BITSTREAM_INFO *pGetLCInterfaceStatusResponse( void ) ;

/**************************************************************************************************
 *
 * Get System Interface Status Response
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwModuleNumber ;
    UWORD       uwErrorNumber ;
} GetSystemInterfaceStatusResponse ;

BS_BITSTREAM_INFO *pGetSystemInterfaceStatusResponse( void ) ;

/**************************************************************************************************
 *
 * Get DigBrd Hardware Inventory Response
 *
 **************************************************************************************************/

typedef struct {
    CHAR        cVendorName[ 15 ] ;
    CHAR        cVersionId[ 15 ] ;
    CHAR        cPartNumber[ 15 ] ;
    CHAR        cSerialNumber[ 15 ] ;
} GetDigBrdHardwareInventoryResponse ;

BS_BITSTREAM_INFO *pGetDigBrdHardwareInventoryResponse( void ) ;

/**************************************************************************************************
 *
 * Get DigBrd CPU Boot Firmware Inventory Response
 *
 **************************************************************************************************/

typedef struct {
    CHAR        cVendorName[ 15 ] ;
    CHAR        cVersionId[ 15 ] ;
    CHAR        cPartNumber[ 15 ] ;
} GetDigBrdCpuFirmwareInventoryResponse ;

BS_BITSTREAM_INFO *pGetDigBrdCpuFirmwareInventoryResponse( void ) ;

/**************************************************************************************************
 *
 * Get DigBrd CPU Application Firmware Inventory Response
 *
 **************************************************************************************************/

typedef struct {
    CHAR        cVendorName[ 15 ] ;
    CHAR        cVersionId[ 15 ] ;
    CHAR        cPartNumber[ 15 ] ;
} GetDigBrdApplicationInventoryResponse ;

BS_BITSTREAM_INFO *pGetDigBrdApplicationInventoryResponse( void ) ;

/**************************************************************************************************
 *
 * Get DigBrd FPGA UDP/IP Core Firmware Inventory Response
 *
 **************************************************************************************************/

typedef struct {
    CHAR        cVendorName[ 15 ] ;
    CHAR        cVersionId[ 15 ] ;
    CHAR        cPartNumber[ 15 ] ;
} GetDigBrdFpgaUdpIpInventoryResponse ;

BS_BITSTREAM_INFO *pGetDigBrdFpgaUdpIpInventoryResponse( void ) ;

/**************************************************************************************************
 *
 * Set UDP/IP Address And Port Number Command
 *
 **************************************************************************************************/

typedef struct {
    ULONGWORD   ulIpAddress ;
    UWORD       uwPortNumber ;
} SetUdpIpAddressAndPortNumberCommand ;

BS_BITSTREAM_INFO *pSetUdpIpAddressAndPortNumberCommand( void ) ;
   
/**************************************************************************************************
 *
 * Get UDP/IP Address and Port Number Response
 *
 **************************************************************************************************/

typedef struct {
    ULONGWORD   ulIpAddress ;
    UWORD       uwPortNumber ;
} GetUdpIpAddressAndPortNumberResponse ;

BS_BITSTREAM_INFO *pSetUdpIpAddressAndPortNumberResponse( void ) ;

/**************************************************************************************************
 *
 * Set UDP/IP Address Command
 *
 **************************************************************************************************/

typedef struct {
    ULONGWORD   ulIpAddress ;
} SetUdpIpAddressCommand ;

BS_BITSTREAM_INFO *pSetUdpIpAddressCommand( void ) ;

/**************************************************************************************************
 *
 * Get UDP/IP Address Response
 *
 **************************************************************************************************/

typedef struct {
    ULONGWORD   ulIpAddress ;
} GetUdpIpAddressResponse ;

BS_BITSTREAM_INFO *pSetUdpIpAddressResponse( void ) ;

/**************************************************************************************************
 *
 * Get UDP/IP Port Number
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwPortNumber ;
} GetUdpIpPortNumberResponse ;

BS_BITSTREAM_INFO *pGetUdpIpPortNumberResponse( void ) ;

/**************************************************************************************************
 *
 * Set Buffered Tag Transaction Mode Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucMode ;
} SetBufferedTagTransactionModeCommand ;

BS_BITSTREAM_INFO *pSetBufferedTagTransactionModeCommand( void ) ;

/**************************************************************************************************
 *
 * Get Buffered Tag Transaction Mode Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucMode ;
} GetBufferedTagTransactionModeResponse ;

BS_BITSTREAM_INFO *pGetBufferedTagTransactionModeResponse( void ) ;

/**************************************************************************************************
 *
 * Set Data Acknowledge Timeout Period Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucCommProtocol ;
    UWORD       uwTimeoutPeriod ;
} SetDataAcknowledgeTimeoutPeriodCommand ;

BS_BITSTREAM_INFO *pSetDataAcknowledgeTimeoutPeriodCommand( void ) ;

/**************************************************************************************************
 *
 * Get Data Acknowledge Timeout Period Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucCommProtocol ;
} GetDataAcknowledgeTimeoutPeriodCommand ;

BS_BITSTREAM_INFO *pGetDataAcknowledgeTimeoutPeriodCommand( void ) ;

/**************************************************************************************************
 *
 * Get Data Acknowledge Timeout Period Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucCommProtocol ;
    UWORD       uwTimeoutPeriod ;
} GetDataAcknowledgeTimeoutPeriodResponse ;

BS_BITSTREAM_INFO *pGetDataAcknowledgeTimeoutPeriodResponse( void ) ;

/**************************************************************************************************
 *
 * Get Firmware Version Numbers Response
 *
 **************************************************************************************************/

typedef struct {
    ULONGWORD   ulDigBrdCpuBootFirmwareVersion ;
    ULONGWORD   ulDigBrdApplicationFirmwareVersion ;
    ULONGWORD   ulDigBrdFPGA1FirmwareVersion ;
    ULONGWORD   ulDaughterBrdFPGA2FirmwareVersion ;
    ULONGWORD   ulRfTransceiverFPGAFirmwareVersion ;
} GetFirmwareVersionNumbersResponse ;

BS_BITSTREAM_INFO *pGetFirmwareVersionNumbersResponse( void ) ;

/**************************************************************************************************
 *
 * Set Switch Buffered Transaction Mode Enable Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucEnable ;
} SetSwitchBufferedTransactionModeEnableCommand ;

BS_BITSTREAM_INFO *pSetSwitchBufferedTransactionModeEnableCommand( void ) ;

void vSendSetSwitchBufferedTransactionModeEnableCommand(
    CommandInterface    *pCI,
    UCHAR               ucEnable
) ;

/**************************************************************************************************
 *
 * Get Switch Buffered Transaction Mode Enable Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucEnable ;
} GetSwitchBufferedTransactionModeEnableResponse ;

BS_BITSTREAM_INFO *pGetSwitchBufferedTransactionModeEnableResponse( void ) ;

/**************************************************************************************************
 *
 * Get System Serial Number Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSerialNumber[ 15 ] ;
} GetSystemSerialNumberResponse ;

BS_BITSTREAM_INFO *pGetSwitchBufferedTransactionModeEnableResponse( void ) ;

/**************************************************************************************************
 *
 * Get Security Level Response
 *
 **************************************************************************************************/

#define SECURITY_LEVEL_NONE         0
#define SECURITY_LEVEL_E5           1
#define SECURITY_LEVEL_E6           2

typedef struct {
    CHAR        cPassword[ 16 ] ;
    UCHAR       ucCommand ;
} GetSecurityLevelResponse ;

BS_BITSTREAM_INFO *pGetSecurityLevelResponse( void ) ;

/*
 * Exported prototypes
 */

CHAR * sSystemInterfaceCommand(
    TemporaryMemory         *pMemory,
    SystemInterfaceCommand  eSIC
) ;

CHAR *sSystemInterfaceResponse(
    TemporaryMemory         *pMemory,
    SystemInterfaceResponse eSIR
) ;

void vSetIpAddress(
    CommandInterface        *pCI
) ;

void vGetIpAddress(
    CommandInterface        *pCI
) ;

void vRequestReaderReset(
    CommandInterface        *pCI
) ;

void vSendReaderReset(
    CommandInterface        *pCI
) ;

void vSetDataAcknowledgeTimeoutPeriod(
    CommandInterface        *pCI,
    UWORD                   uwTimeoutPeriod
) ;

void vRequestSystemStartupStatus(
    CommandInterface    *pCI
) ;

void vRequestLcInterfaceStatus(
    CommandInterface        *pCI
) ;

void vRequestSystemInterfaceStatus(
    CommandInterface    *pCI
) ;

void vSendSetTimeCommand(
    CommandInterface        *pCI,
    TimeAndDate             *pTime
) ;

void vSendGetFirmwareVersionNumbersCommand(
    CommandInterface    *pCI
) ;

void vSendGetSystemSerialNumberCommand(
    CommandInterface    *pCI
) ;

void vSetReaderToCurrentSystemTime(
    CommandInterface        *pCI
) ;

void vSendSystemIdentifyCommand(
    CommandInterface        *pCI
) ;

void vSendGetTimeAndDateCommand(
    CommandInterface        *pCI
) ;

void vReportTimeToClient(
    CommandInterface        *pCI,
    TimeAndDate             *pReaderTime
) ;

/*
 * Buffered Transaction support
 */

void vReportBufferedTransactionsExist(
    CommandInterface        *pCI
) ;

void
vSendGetBufferedTagTransactionModeCommand(
    CommandInterface    *pCI
) ;

void vReportBufferedTransactionMode(
    CommandInterface        *pCI,
    UCHAR                   ucMode
) ;

void vRequestNumberOfBufferedTransactions( 
    CommandInterface        *pCI
) ;

void vReportNumberOfBufferedTransactions(
    CommandInterface        *pCI,
    ULONGWORD               ulNumberOfMessages
) ;

void vRequestBufferedTagTransaction(
    CommandInterface    *pCI,
    ULONGWORD           ulTransactionNumber
) ;

void vPurgeBufferedTransactions(
    CommandInterface        *pCI
) ;

void
vSendSetBufferedTagTransactionMode(
    CommandInterface        *pCI,
    UCHAR                   ucMode
) ;

void
vUpdateNumberOfBufferedTransactions(
    CommandInterface        *pCI,
    ULONGWORD               ulNumberOfMessages
) ;

#endif
