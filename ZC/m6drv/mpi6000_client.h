#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_client.h - MPI6000 driver client interface definitions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for functions implemented by the
*   MPI6000 driver client interface.
*
*+  Revision History:
*        8-Jun-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_client
#define _mpi6000_client


/*
 * This code expects message structures to be packed.
 */
#if defined( WIN32 )
#include "pshpack1.h"

#elif defined(__WATCOMC__)
#if __WATCOMC__ > 1000
#pragma pack(__push,1);
#else
#pragma pack(1);
#endif

#elif defined(__GNUC__)
#pragma pack(push,1)
#endif

/**************************************************************************************************
 *
 * Client Command TxIds
 *
 **************************************************************************************************/
/* 
 * TxId                                                                 Payload structure
 * ====================                                                 =================*/
#define AVI_SYNCHRONIZE_READER_TIME                     100             /* No payload */
#define AVI_DIAGNOSTIC                                  101             /* No payload */
#define AVI_DETAILED_DIAGNOSTIC                         102             /* No payload */
#define AVI_SET_TIME_AND_DATE                           103             /* AviTimeAndDate_Msg */
#define AVI_COMM_CHECK_REQUEST                          104             /* No payload */
#define AVI_MODE_REQUEST                                105             /* AviModeRequest_Msg */

#define AVI_ALLEGRO_WRITE_PAGE_10_W_GEN_ACK             106             /* AviAllegroWritePage10wGenAck_Msg */
#define AVI_SET_IAG_WRITE_DATA                          107             /* AviSetIagWriteData_Msg */
#define AVI_SET_SEGO_WRITE_DATA                         108             /* AviSetSeGoWriteData_Msg */

#define AVI_TRIGGER_ALLEGRO_CHECKTAG                    109             /* No payload */
#define AVI_TRIGGER_SEGO_CHECKTAG                       110             /* No payload */
#define AVI_TRIGGER_TITLE21_CHECKTAG                    111             /* No payload */
#define AVI_TRIGGER_ATA_CHECKTAG                        112             /* No payload */

#define AVI_RESET_READER                                113             /* No payload */

#define AVI_REQUEST_BUFFERED_TRANSACTIONS_REPORT        120             /* No payload */
#define AVI_REQUEST_BUFFERED_TRANSACTION                121             /* AviBufferedTransactionRequest_Msg */
#define AVI_DELETE_BUFFERED_TRANSACTIONS                122             /* No payload */
#define AVI_REQUEST_TRANSACTION_BUFFERING               123             /* No payload */
#define AVI_REQUEST_REALTIME_TRANSACTIONS               124             /* No payload */
#define AVI_ENABLE_BUFFERING_ON_COMM_FAILURE            125             /* No payload */
#define AVI_DISABLE_BUFFERING_ON_COMM_FAILURE           126             /* No payload */

#define AVI_REQUEST_FIRMWARE_VERSION_REPORT             132             /* No payload */
#define AVI_REQUEST_MODE_REPORT                         133             /* No payload */

#define AVI_SET_RF_PARAMETERS                           140             /* AviRfParameters_Msg */
#define AVI_GET_RF_PARAMETERS                           141             /* No payload */

#define AVI_SET_PROTOCOL_PARAMETERS                     142             /* AviProtocolParameters_Msg */
#define AVI_GET_PROTOCOL_PARAMETERS                     143             /* AviProtocolParameters_Msg */

#define AVI_SET_DRIVER_OPTIONS                          144             /* AviDriverOptions_Msg */
#define AVI_GET_DRIVER_OPTIONS                          145             /* AviDriverOptions_Msg */
#define AVI_SET_LOGGING_OPTIONS_TO_CONFIGURED_DEFAULTS  146             /* No payload */

#define AVI_TDP_COMMAND                                 190             /* AviTdp_Msg */

#define AVI_SHUTDOWN_REQUEST                            0xFFFF          /* No payload (same as CS_TX_SHUTDOWN) */

/**************************************************************************************************
 *
 * Client response TxIds
 *
 **************************************************************************************************/

#define AVI_TAG_DATA_ALLEGRO                            202             /* AviAllegroTagData_Msg */
#define AVI_ALLEGRO_WRITE_PAGE_10_RESPONSE              203             /* AviAllegroTagData_Msg */
#define AVI_ALLEGRO_WRITE_PAGE_10_ERROR_RESPONSE        204             /* AviAllegroTagData_Msg */
#define AVI_ALLEGRO_WRITE_TIMEOUT_RESPONSE              205             /* AviAllegroTagData_Msg */
#define AVI_ALLEGRO_SEEN_FRAME_COUNTER_REPORT           206             /* AviSeenFrameCounterReport_Msg */
#define AVI_ALLEGRO_SEEN_FRAME_COUNTER_ERROR_REPORT     207             /* AviSeenFrameCounterReport_Msg */
#define AVI_ALLEGRO_NAK_RESPONSE                        208             /* AviAllegroTagData_Msg */

#define AVI_SEGO_STREAMLINED_READ_RESPONSE              210             /* AviSeGoTagData_Msg */
#define AVI_SEGO_STREAMLINED_WRITE_RESPONSE             211             /* AviSeGoTagData_Msg */
#define AVI_SEGO_READ_VERIFY_PAGE_RESPONSE              212             /* AviSeGoTagData_Msg */
#define AVI_SEGO_STREAMLINED_WRITE_TIMEOUT_RESPONSE     213             /* AviSeGoTagData_Msg */
#define AVI_SEGO_SEEN_FRAME_COUNTER_REPORT              214             /* AviSeenFrameCounterReport_Msg */
#define AVI_SEGO_SEEN_FRAME_COUNTER_ERROR_REPORT        215             /* AviSeenFrameCounterReport_Msg */
#define AVI_SEGO_EXTENDED_SEEN_FRAME_COUNTER_REPORT     216             /* AviSeenFrameCounterReportRaw_Msg */
#define AVI_SEGO_GROUP_SELECT_EQUAL_RESPONSE            217             /* AviSeGoTagData_Msg */

#define AVI_CVISN_READ_RESPONSE                         220             /* AviCvisnTagData_Msg */
#define AVI_CVISN_SEEN_FRAME_COUNTER_REPORT             221             /* AviSeenFrameCounterReport_Msg */

#define AVI_IAG_READ_WRITE_ATTEMPT_RESPONSE             230             /* AviIagTransaction_Msg */
#define AVI_IAG_ADJACENT_LANE_WRITE_FAILED_RESPONSE     231             /* AviIagTransaction_Msg */
#define AVI_IAG_TAG_ALREADY_PROGRAMMED_RESPONSE         232             /* AviIagTransaction_Msg */
#define AVI_IAG_SEEN_FRAME_COUNTER_REPORT               233             /* AviSeenFrameCounterReport_Msg */
#define AVI_IAG_ORT_ADJACENT_LANE_WRITE_FAILED_RESPONSE 234             /* AviIagTransaction_Msg */

#define AVI_TITLE21_READ_RESPONSE                       240             /* AviTitle21TagData_Msg */

#define AVI_ATA_HALF_FRAME_RESPONSE                     245             /* AviAtaTagData_Msg */
#define AVI_ATA_FULL_FRAME_RESPONSE                     246             /* AviAtaTagData_Msg */
#define AVI_ATA_SEEN_FRAME_COUNTER_REPORT               247             /* AviSeenFrameCounterReport_Msg */

#define AVI_ALLEGRO_TAG_DATA_BUFFERED                   250             /* AviAllegroTagData_Msg */
#define AVI_SEGO_STREAMLINED_READ_RESPONSE_BUFFERED     251             /* AviSeGoTagData_Msg */
#define AVI_SEGO_STREAMLINED_WRITE_RESPONSE_BUFFERED    252             /* AviSeGoTagData_Msg */
#define AVI_CVISN_READ_RESPONSE_BUFFERED                253             /* AviCvisnTagData_Msg */
#define AVI_IAG_READ_WRITE_ATTEMPT_RESPONSE_BUFFERED    254             /* AviIagTransaction_Msg */
#define AVI_TITLE21_READ_RESPONSE_BUFFERED              255             /* AviTitle21TagData_Msg */
#define AVI_IAG_ADJACENT_LANE_WRITE_FAILED_BUFFERED     256             /* AviIagTransaction_Msg */
#define AVI_IAG_ORT_ADJACENT_LANE_WRITE_FAILED_BUFFERED 257             /* AviIagTransaction_Msg */
#define AVI_ATA_HALF_FRAME_RESPONSE_BUFFERED            258             /* AviAtaTagData_Msg */
#define AVI_ATA_FULL_FRAME_RESPONSE_BUFFERED            259             /* AviAtaTagData_Msg */

#define AVI_LIGHT_CURTAIN_RESPONSE                      280             /* AviLightCurtain_Msg */

#define AVI_COMM_CHECK_RESPONSE                         300             /* AviTimeAndDate_Msg */
#define AVI_TIME_AND_DATE                               302             /* AviTimeAndDate_Msg */
#define AVI_DEVICE_STATUS                               303             /* AviDeviceStatus_Msg */
#define AVI_DETAILED_DEVICE_STATUS                      304             /* AviDetailedDeviceStatus_Msg */
#define AVI_MODE_CHANGED                                305             /* AviModeReport_Msg */
#define AVI_FIRMWARE_VERSION_REPORT                     306             /* AviFirmwareVersionReport_Msg */
#define AVI_MODE_REPORT                                 307             /* AviModeReport_Msg */

#define AVI_BUFFERED_TRANSACTIONS_REPORT                320             /* AviBufferedTransactionReport_Msg */

#define AVI_COMMAND_FAILURE_REPORT                      330             /* AviCommandFailureReport_Msg */

#define AVI_GET_RF_PARAMETERS_RESPONSE                  340             /* AviRfParameters_Msg */
#define AVI_GET_PROTOCOL_PARAMETERS_RESPONSE            341             /* AviProtocolParameters_Msg */
#define AVI_GET_DRIVER_OPTIONS_RESPONSE                 342             /* AviDriverOptions_Msg */

#define AVI_TDP_RESPONSE                                350             /* AviTdp_Msg */


/**************************************************************************************************
 *
 * Transponder Protocols
 *
 **************************************************************************************************/

#define AVI_PROTOCOL_ALLEGRO                            0
#define AVI_PROTOCOL_SEGO                               1
#define AVI_PROTOCOL_IAG                                2
#define AVI_PROTOCOL_CVISN                              3
#define AVI_PROTOCOL_TITLE21                            4
#define AVI_PROTOCOL_ATA                                5


/**************************************************************************************************
 *
 * Client Command Messages
 *
 **************************************************************************************************/

/*
 * This message is used by the client for TxId-only commands.
 */
typedef struct {
    UWORD           uwTxId ;
} AviGeneric_Msg ;

/*
 * This message is used by the client to request the appropriate mode.
 *
 * The TxId is AVI_MODE_REQUEST.
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwRequestedMode ;
} AviModeRequest_Msg  ;

/*
 * This message is used to specify the data and options for the Allegro Page 10
 * write with Gen Ack.
 *
 * The TxId is AVI_ALLEGRO_WRITE_PAGE_10_W_GEN_ACK.
 */
typedef struct {
    UWORD           uwTxId ;
    ULONGWORD       ulTagID ;
    UCHAR           ucPageData[ 16 ] ;
    BOOLEAN         bGenAckEnable ;
    BOOLEAN         bWritePage10Enable ;
    UCHAR           ucOptions ;
    UWORD           uwPageNumber ;
    UCHAR           ucAVOptions ;
    UCHAR           ucTagSquelchTimeout ;
    UCHAR           ucConditionCode ;
    UCHAR           ucLcdMessagePagePointer ;
} AviAllegroWritePage10wGenAck_Msg ;

/*
 * This messages is used to specify SeGo write data.
 *
 * The TxId is AVI_SET_SEGO_WRITE_DATA.
 */
typedef struct {
    UWORD           uwTxId ;
    UCHAR           ucAddress ;
    UCHAR           ucByteData ;
    UCHAR           ucStartingAddress ;
    UCHAR           ucPageData[ 8 ] ; 
} AviSetSeGoWriteData_Msg ;

/*
 * This message is used to specify IAG write data.
 *
 * The TxId is AVI_SET_IAG_WRITE_DATA.
 */
typedef struct {
    UWORD           uwTxId ;
    UCHAR           ucAgencyId ;
    UCHAR           ucPlazaId ;
    UCHAR           ucLaneId ;
} AviSetIagWriteData_Msg ;

/*
 * This message is used to send firmware update data to the driver in
 * response to a firmware data segment request.
 *
 * The TxId is AVI_FIRMWARE_DATA.
 */
typedef struct {
    UWORD           uwTxId ;
    UCHAR           ucDataLength ;
    UCHAR           ucFirmwareData[ 64 ] ;
} AviFirmwareData_Msg ;

/*
 * This message is used to request buffered transactions.
 *
 * The TxId is AVI_REQUEST_BUFFERED_TRANSACTION.
 */
typedef struct {
    UWORD           uwTxId ;
    ULONGWORD       ulTransactionNumber ;
} AviBufferedTransactionRequest_Msg ;

/*
 * This message is used to convey RF parameters common to
 * all transponder protocols.
 *
 * The TxId is:
 *      AVI_SET_RF_PARAMETERS
 *      AVI_GET_RF_PARAMETERS_RESPONSE
 */
#define FREQUENCY_STRING_LENGTH 8
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    BOOLEAN         bChangesPending ;
    
    CHAR            cDownlinkFrequency[ FREQUENCY_STRING_LENGTH ] ;
    CHAR            cUplinkFrequency[ FREQUENCY_STRING_LENGTH ] ;

    UCHAR           ucLineLoss ;
    
    BOOLEAN         bTdmMasterEnable ;
    BOOLEAN         bTdmSlaveEnable ;
    BOOLEAN         bTdmGpsMasterEnable ;
    BOOLEAN         bTdmGpsSlaveEnable ;
    
    UWORD           uwTdmSynchronizationPeriod ;
    UWORD           uwTdmTransactionDuration ;
    UWORD           uwTdmTransactionDelay ;
    UCHAR           ucTdmSlaveSelectCount ;
} AviRfParameters_Msg ;

/*
 * This message is used to convey RF parameters for each
 * supported protocol.
 *
 * The TxId is:
 *      AVI_SET_PROTOCOL_PARAMETERS
 *      AVI_GET_PROTOCOL_PARAMETERS_RESPONSE
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    BOOLEAN         bChangesPending ;
    
    UCHAR           ucProtocol ;
    UCHAR           ucDownlinkAttenuation ;
    UCHAR           ucUplinkAttenuation ;
    UCHAR           ucDataDetectValue ;
    UWORD           uwSeenCount ;
    UWORD           uwUniquenessCount ;
    UWORD           uwLocalWindowTimeout ;
    UCHAR           ucDownlinkSlot ;
    UCHAR           ucRetryCount ;
    UWORD           uwNeoSeenCount ;
} AviProtocolParameters_Msg ;

/*
 * This message is used to get and set the driver's various logging
 * and debugging features.
 *
 * The TxId is:
 *      AVI_SET_DRIVER_OPTIONS
 *      AVI_GET_DRIVER_OPTIONS_RESPONSE
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    
    BOOLEAN         bLogActivity ;
    
    BOOLEAN         bLogReaderMessageActivity ;
    BOOLEAN         bLogReaderMessageDetail ;
    BOOLEAN         bLogReaderMessageBinary ;
    
    BOOLEAN         bLogClientMessageActivity ;
    BOOLEAN         bLogClientMessageDetail ;
    BOOLEAN         bLogClientMessageBinary ;
} AviDriverOptions_Msg ;

/*
 * This message is used to convey Trace/Debug protcol messages
 * both to and from the client.
 *
 * The TxId is:
 *      AVI_TDP_COMMAND
 *      AVI_TDP_RESPONSE
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    
    UWORD           uwDataLength ;
    UCHAR           ucTdpData[ 128 ] ;
} AviTdp_Msg ;
  

/**************************************************************************************************
 *
 * Client Response Messages
 *
 **************************************************************************************************/

/*
 * This structure is used to convey times and dates.
 */
typedef struct {
    UCHAR           ucHour ;
    UCHAR           ucMinute ;
    UCHAR           ucSecond ;
    UCHAR           ucHundredths ;
    UCHAR           ucMonth ;
    UCHAR           ucDay ;
    UCHAR           ucYear ;
} TimeAndDate ;

/*
 * This structure is used for:
 *
 *      AVI_COMM_CHECK_RESPONSE 
 *      AVI_TIME_AND_DATE
 *      AVI_SET_TIME_AND_DATE
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    TimeAndDate     Time ;
} AviTimeAndDate_Msg ;

/*
 * This structure is used to convey device status.
 *
 * The TxId is AVI_DEVICE_STATUS.
 *
 * The definitions for the status and reasons codes are below.
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    ULONGWORD       Time ;

    UCHAR           ucStatus ;
    UCHAR           ucState ;
    UCHAR           ucReason ;
} AviDeviceStatus_Msg ;

/*
 * This structure is used to convey reader status without interpretation.
 *
 * The TxId is AVI_DETAILED_DEVICE_STATUS.
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    ULONGWORD       Time ;

    UCHAR           ucReaderStatus[ 8 ] ;
} AviDetailedDeviceStatus_Msg ;

/*
 * This message is used to notify the client that
 * the reader mode has changed.
 *
 * The TxId is:
 *
 *      AVI_MODE_CHANGED
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    
    UWORD           uwMode ;
} AviModeReport_Msg  ;

/*
 * This message is used by the driver to deliver Allegro Tag Data 
 * to clients for all transponder pages.
 *
 * The TxId are:
 *
 *      AVI_TAG_DATA_ALLEGRO (for reading pages 7, 9, 10)
 *      AVI_ALLEGRO_WRITE_PAGE_10_RESPONSE,
 *      AVI_ALLEGRO_WRITE_PAGE_10_ERROR_RESPONSE,
 *      AVI_ALLEGRO_WRITE_TIMEOUT_RESPONSE
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    TimeAndDate     TimeStamp ;

    UCHAR           ucOptions ;
    ULONGWORD       ulTagId ;
    UWORD           uwPageNumber ;
    UCHAR           ucPageData[ 16 ] ;
    UWORD           uwECC ;
    UCHAR           ucAntiPlaybackCode ;
    UCHAR           ucBISTCode ;
    UCHAR           ucPageDataLength ;
} AviAllegroTagData_Msg ;

/*
 * This message is used to report SeGo events.
 *
 * The TxIds are:
 *
 *      AVI_SEGO_STREAMLINED_READ_RESPONSE
 *      AVI_SEGO_STREAMLINED_WRITE_RESPONSE
 *      AVI_SEGO_READ_VERIFY_PAGE_RESPONSE
 *      AVI_SEGO_WRITE_TIMEOUT_RESPONSE
 *      AVI_SEGO_GROUP_SELECT_EQUAL_RESPONSE
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    TimeAndDate     TimeStamp ;
    
    UCHAR           ucTagId[ 8 ] ;
    UCHAR           ucTagData[ 8 ] ;
    UWORD           uwCRC ;
    UCHAR           ucResponseCode ;

    UCHAR           ucAddress ;
    UCHAR           ucByteData ;
    UCHAR           ucStartingAddress ;
} AviSeGoTagData_Msg ;

/*
 * This message is used to report CVISN tag reads.
 *
 * The TxId is AVI_CVISN_READ_RESPONSE
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    TimeAndDate     TimeStamp ;
    
    ULONGWORD       ulTransponderId ;
    UWORD           uwMessage ;
    UWORD           uwCRC ;
} AviCvisnTagData_Msg ;

/*
 * This message is used to report Title 21 tag reads.
 *
 * The TxId is AVI_TITLE21_READ_RESPONSE
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    TimeAndDate     TimeStamp ;

    ULONGWORD       ulTransponderId ;
    UWORD           uwCRC ;
} AviTitle21TagData_Msg ;

/*
 * This message is used to report Seen Frame Counts.
 *
 * The TxIds are:
 * 
 *      AVI_ALLEGRO_SEEN_FRAME_COUNTER_REPORT
 *      AVI_ALLEGRO_SEEN_FRAME_COUNTER_ERROR_REPORT
 *      AVI_SEGO_SEEN_FRAME_COUNTER_REPORT
 *      AVI_SEGO_SEEN_FRAME_COUNTER_ERROR_REPORT
 *      AVI_CVISN_SEEN_FRAME_COUNTER_REPORT
 *      IAG_SEEN_FRAME_COUNTER_REPORT
 *      ATA_SEEN_FRAME_COUNTER_REPORT
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    TimeAndDate     TimeStamp ;
    
    UWORD           uwSeenCount ;

    ULONGWORD       ulTagId ;
    UWORD           uwAgencyId ;
} AviSeenFrameCounterReport_Msg ;

/*
 * This message is used to report IAG tag related events.
 *
 * The TxIds are:
 *
 *      AVI_IAG_READ_WRITE_ATTEMPT_RESPONSE
 *      AVI_IAG_ADJACENT_LANE_WRITE_FAILED_RESPONSE
 *      AVI_IAG_TAG_ALREADY_PROGRAMMED_RESPONSE
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    TimeAndDate     TimeStamp ;

    UCHAR           ucReadOnlyData[ 12 ] ;
    UCHAR           ucPreWriteData[ 20 ] ;
    UCHAR           ucPostWriteData[ 20 ] ;
} AviIagTransaction_Msg ;

#define MAX_SEEN_COUNTS 8

typedef struct  {
    ULONGWORD       ulTagId ;
    UWORD           uwAgencyId ;
    UWORD           uwSeenCount ;
} SeenCount ;

typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    TimeAndDate     TimeStamp ;

    UWORD           uwNumSeenCounts ;
    SeenCount       SeenCounts[MAX_SEEN_COUNTS] ;
    UCHAR           ucSeGoId[ 8 ] ;
} AviSeenFrameCounterReportRaw_Msg ;

/*
 * This message is use to report ATA transaction events.
 *
 * The TxIds are:
 *      AVI_ATA_HALF_FRAME_RESPONSE
 *      AVI_ATA_FULL_FRAME_RESPONSE
 *
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    TimeAndDate     TimeStamp ;

    UCHAR           ucAntenna ;
    UCHAR           ucResponseData[ 16 ] ;
} AviAtaTagData_Msg ;

/*
 * This message is used to report that buffered transactions exist.
 *
 * The TxId is:
 *      AVI_BUFFERED_TRANSACTIONS_REPORT
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    ULONGWORD       ulNumberOfTransactions ;
    BOOLEAN         bBufferingOnCommFailureEnabled ;
    BOOLEAN         bBufferingInProgress ;
} AviBufferedTransactionsReport_Msg ;

/*
 * This message is used to convey reader serial number 
 * and firmware version numbers.
 *
 * The TxId is AVI_FIRMWARE_VERSION_REPORT.
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    
    ULONGWORD       ulCpuBootFirmwareVersion ;
    ULONGWORD       ulCpuApplicationFirmwareVersion ;
    ULONGWORD       ulFPGA1FirmwareVersion ;
    ULONGWORD       ulFPGA2FirmwareVersion ;
    ULONGWORD       ulRfTransceiverFPGAFirmwareVersion ;
    CHAR            cSerialNumber[ 16 ] ;
    CHAR            cVendorName[ 16 ] ;
    CHAR            cVersionNumber[ 16 ] ;
    CHAR            cPartNumber[ 16 ] ;
    CHAR            cSerialNumber2[ 16 ] ;     
    CHAR            cDriverVersion[ 32 ] ;
} AviFirmwareVersionReport_Msg ;

/*
 * This message is used to convey Light Curtain events.
 *
 * The TxId is AVI_LIGHT_CURTAIN_RESPONSE.
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    TimeAndDate     TimeStamp ;
 
 #define AVI_LIGHT_CURTAIN_TIMEOUT                          0x01
 #define AVI_LIGHT_CURTAIN_EXIT                             0x02
 #define AVI_LIGHT_CURTAIN_ENTRY                            0x04
 #define AVI_LIGHT_CURTAIN_NO_TAG_READ                      0x08
 #define AVI_LIGHT_CURTAIN_SECOND_CAR_ENTRY                 0x10   
    UCHAR           ucEvent ;
} AviLightCurtain_Msg ;

/*
 * This message is used to report client command errors.
 *
 * The TxId is AVI_COMMAND_FAILURE_REPORT.
 */
typedef struct {
    UWORD           uwTxId ;
    UWORD           uwDeviceId ;
    UWORD           uwFailureReason ;
    UWORD           uwFailedTxId ;
#define AVI_COMMAND_FAILURE_READER_NOT_READY                1
#define AVI_COMMAND_FAILURE_FEATURE_NOT_SUPPORTED           2
#define AVI_COMMAND_FAILURE_FEATURE_NOT_CONFIGURED          3
#define AVI_COMMAND_FAILURE_PROTOCOL_NOT_SUPPORTED          4
#define AVI_COMMAND_FAILURE_PARAMETER_OUT_OF_RANGE          5
#define AVI_COMMAND_FAILURE_FREQUENCY_NOT_SUPPORTED         6
#define AVI_COMMAND_FAILURE_CONFIGURATION_INCOMPLETE        7
#define AVI_COMMAND_FAILURE_UNKNOWN_COMMAND                 8
    UWORD           uwMessageByteCount ;
    UCHAR           ucMessageBody[ 100 ] ;
} AviCommandFailureReport_Msg ;

/******************************************************************************
 *
 * Status Codes
 *
 *****************************************************************************/ 

#define AVI_DEVICE_STATUS_WARN                              0x01
#define AVI_DEVICE_STATUS_CONFIGURED                        0x02
#define AVI_DEVICE_STATUS_PASS                              0x03
#define AVI_DEVICE_STATUS_FAIL                              0xFF

/******************************************************************************
 *
 * Fault Reason Codes
 *
 ******************************************************************************/

#define AVI_REASON_NO_FAULTS                                0
#define AVI_REASON_SYSTEM_TIMER_FAULT                       1
#define AVI_REASON_BMU_INIT_FAULT                           2
#define AVI_REASON_SYSTEM_QUEUE_INIT_FAULT                  3
#define AVI_REASON_DATABASE_INIT_FAULT                      4
#define AVI_REASON_TASK_INIT_FAULT                          5
#define AVI_REASON_ERASE_FLASH_FAULT                        6
#define AVI_REASON_WRITE_FLASH_FAULT                        7
#define AVI_REASON_SYSTEM_INTERFACE_FAULT                   8
#define AVI_REASON_LC_INTERFACE_FAULT                       9

#define AVI_REASON_SYSTEM_INTERFACE_GROUP_FAULT             10
#define AVI_REASON_MODE_COMMAND_GROUP_FAULT                 11
#define AVI_REASON_RF_TRANSCEIVER_GROUP_FAULT               12
#define AVI_REASON_TAG_CONFIGURATION_GROUP_FAULT            13
#define AVI_REASON_TAG_TRANSACTION_GROUP_FAULT              14

#define AVI_REASON_DIAGNOSTIC_GROUP_FAULT                   16
#define AVI_REASON_INITIALIZATION_IN_PROGRESS               17
#define AVI_REASON_INITIALIZATION_FAILURE                   18
#define AVI_REASON_DEVICE_COMMUNICATIONS_FAILURE            19

#define AVI_REASON_RF_ADC_MAX_FAULT                         20
#define AVI_REASON_RF_ADC_MIN_FAULT                         21
#define AVI_REASON_RF_DAC1_MAX_FAULT                        22
#define AVI_REASON_RF_DAC1_MIN_FAULT                        23
#define AVI_REASON_RF_DAC2_MAX_FAULT                        24
#define AVI_REASON_RF_DAC2_MIN_FAULT                        25
#define AVI_REASON_RF_DOM_DAC_MAX_FAULT                     26
#define AVI_REASON_RF_DOM_DAC_MIN_FAULT                     27
#define AVI_REASON_RF_SOURCE1_UNLOCKED_FAULT                28
#define AVI_REASON_RF_SOURCE2_UNLOCKED_FAULT                29
#define AVI_REASON_RF_TRANSCEIVER_UNCALIBRATED_FAULT        30
#define AVI_REASON_RF_TRANSCEIVER_5V_OVER_VOLTAGE_FAULT     31
#define AVI_REASON_RF_TRANSCEIVER_5V_UNDER_VOLTAGE_FAULT    32
#define AVI_REASON_GPS_POWER_ON_FAULT                       33

#define AVI_REASON_FRAM_FAULT                               40
#define AVI_REASON_FRAM_DATA_STORAGE_FAULT                  41
#define AVI_REASON_FPGA1_FAULT                              42
#define AVI_REASON_FPGA2_FAULT                              43
#define AVI_REASON_POWER_SUPPLY_FAULT                       44
#define AVI_REASON_DIGBRD_OVER_VOLTAGE_FAULT                45
#define AVI_REASON_DIGBRD_UNDER_VOLTAGE_FAULT               46
#define AVI_REASON_GPS_AUTO_SURVEY_FAULT                    47
#define AVI_REASON_GPS_TRAIM_ALARM_SET_FAULT                48
#define AVI_REASON_GPS_SELF_TEST_FAULT                      49
#define AVI_REASON_TDM_TWO_MASTERS_FAULT                    50
#define AVI_REASON_TDM_MASTER_SLAVE_FAULT                   51
#define AVI_REASON_TDM_CLOCK_FAULT                          52
#define AVI_REASON_GPS_WINDOW_FAULT                         53
#define AVI_REASON_GPS_ONE_PPS_FAULT                        54
#define AVI_REASON_GPS_COMM_LINK_FAULT                      55
#define AVI_REASON_SERIAL_COMM_LINK_FAULT                   56
#define AVI_REASON_UDP_IP_COMM_LINK_FAULT                   57
#define AVI_REASON_SERIAL_DEBUG_COMM_LINK_FAULT             58
#define AVI_REASON_RF_TRANSCEIVER_COMM_LINK_FAULT           59

#define AVI_REASON_DOWNLINK_FREQUENCY_CONFIG_FAULT          60
#define AVI_REASON_UPLINK_FREQUENCY_CONFIG_FAULT            61

#define AVI_REASON_READER_MAINTENANCE_IN_PROGRESS           62
#define AVI_REASON_APPLICATION_FIRMWARE_CHECKSUM_FAULT      63
#define AVI_REASON_READER_CONFIGURATION_FAULT               64


#if defined(__WATCOMC__)
#if __WATCOMC__ > 1000
#pragma pack(__pop);
#else
#pragma pack();
#endif

#elif defined( WIN32 )
#include "poppack.h"

#elif defined(__GNUC__)
#pragma pack(pop)
#endif

#endif
