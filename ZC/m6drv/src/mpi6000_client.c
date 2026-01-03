#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_client.c - MPI6000 driver client interface functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains functions which implement the client
*   interface supported by the MPI6000 driver.
*
*+  Revision History:
*        8-Jun-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "mpi6000_interface.h"
#include "mpi6000_groupinterface.h"
#include "mpi6000_systeminterface.h"
#include "mpi6000_modecommand.h"

#include "mpi6000_client.h"
#include "mpi6000_events.h"
#include "mpi6000_console.h"


PRIVATE CHAR *
sClientCommand(
    TemporaryMemory *pMemory,
    UWORD uwCommand
) {
    CS_VALUE_MAP_BEGIN( mapClientCommands )
        CS_VALUE_MAP( "AVI_SYNCHRONIZE_READER_TIME",                    AVI_SYNCHRONIZE_READER_TIME ),
        CS_VALUE_MAP( "AVI_DIAGNOSTIC",                                 AVI_DIAGNOSTIC ),
        CS_VALUE_MAP( "AVI_DETAILED_DIAGNOSTIC",                        AVI_DETAILED_DIAGNOSTIC ),
        CS_VALUE_MAP( "AVI_SET_TIME_AND_DATE",                          AVI_SET_TIME_AND_DATE ),
        CS_VALUE_MAP( "AVI_COMM_CHECK_REQUEST",                         AVI_COMM_CHECK_REQUEST ),        
        CS_VALUE_MAP( "AVI_MODE_REQUEST",                               AVI_MODE_REQUEST ),

        CS_VALUE_MAP( "AVI_ALLEGRO_WRITE_PAGE_10_W_GEN_ACK",            AVI_ALLEGRO_WRITE_PAGE_10_W_GEN_ACK ),
        CS_VALUE_MAP( "AVI_SET_SEGO_WRITE_DATA",                        AVI_SET_SEGO_WRITE_DATA ),
        CS_VALUE_MAP( "AVI_SET_IAG_WRITE_DATA",                         AVI_SET_IAG_WRITE_DATA ),

        CS_VALUE_MAP( "AVI_TRIGGER_ALLEGRO_CHECKTAG",                   AVI_TRIGGER_ALLEGRO_CHECKTAG ),
        CS_VALUE_MAP( "AVI_TRIGGER_SEGO_CHECKTAG",                      AVI_TRIGGER_SEGO_CHECKTAG ),
        CS_VALUE_MAP( "AVI_TRIGGER_TITLE21_CHECKTAG",                   AVI_TRIGGER_TITLE21_CHECKTAG ),
        CS_VALUE_MAP( "AVI_TRIGGER_ATA_CHECKTAG",                       AVI_TRIGGER_ATA_CHECKTAG ),
                
        CS_VALUE_MAP( "AVI_RESET_READER",                               AVI_RESET_READER ),
        
        CS_VALUE_MAP( "AVI_REQUEST_BUFFERED_TRANSACTIONS_REPORT",       AVI_REQUEST_BUFFERED_TRANSACTIONS_REPORT ),
        CS_VALUE_MAP( "AVI_REQUEST_BUFFERED_TRANSACTION",               AVI_REQUEST_BUFFERED_TRANSACTION ),
        CS_VALUE_MAP( "AVI_DELETE_BUFFERED_TRANSACTIONS",               AVI_DELETE_BUFFERED_TRANSACTIONS ),
        CS_VALUE_MAP( "AVI_REQUEST_TRANSACTION_BUFFERING",              AVI_REQUEST_TRANSACTION_BUFFERING ),
        CS_VALUE_MAP( "AVI_REQUEST_REALTIME_TRANSACTIONS",              AVI_REQUEST_REALTIME_TRANSACTIONS ),
        CS_VALUE_MAP( "AVI_ENABLE_BUFFERING_ON_COMM_FAILURE",           AVI_ENABLE_BUFFERING_ON_COMM_FAILURE ),
        CS_VALUE_MAP( "AVI_DISABLE_BUFFERING_ON_COMM_FAILURE",          AVI_DISABLE_BUFFERING_ON_COMM_FAILURE ),
                
        CS_VALUE_MAP( "AVI_REQUEST_FIRMWARE_VERSION_REPORT",            AVI_REQUEST_FIRMWARE_VERSION_REPORT ),
        CS_VALUE_MAP( "AVI_REQUEST_MODE_REPORT",                        AVI_REQUEST_MODE_REPORT ),
    
        CS_VALUE_MAP( "AVI_SET_RF_PARAMETERS",                          AVI_SET_RF_PARAMETERS ),
        CS_VALUE_MAP( "AVI_GET_RF_PARAMETERS",                          AVI_GET_RF_PARAMETERS ),
        
        CS_VALUE_MAP( "AVI_SET_PROTOCOL_PARAMETER",                     AVI_SET_PROTOCOL_PARAMETERS ),
        CS_VALUE_MAP( "AVI_GET_PROTOCOL_PARAMETERS",                    AVI_GET_PROTOCOL_PARAMETERS ),

        CS_VALUE_MAP( "AVI_GET_DRIVER_OPTIONS",                         AVI_GET_DRIVER_OPTIONS ),
        CS_VALUE_MAP( "AVI_SET_DRIVER_OPTIONS",                         AVI_SET_DRIVER_OPTIONS ),
        
        CS_VALUE_MAP( "AVI_SET_LOGGING_OPTIONS_TO_CONFIGURED_DEFAULTS", AVI_SET_LOGGING_OPTIONS_TO_CONFIGURED_DEFAULTS ),
        
        CS_VALUE_MAP( "AVI_TDP_COMMAND",                                AVI_TDP_COMMAND ),
        
        CS_VALUE_MAP( "AVI_SHUTDOWN_REQUEST",                           AVI_SHUTDOWN_REQUEST ),
    CS_VALUE_MAP_END

    return( sFormatMappedValue( mapClientCommands, (ULONGWORD) uwCommand, pMemory ) ) ;
}

PRIVATE CHAR *
sClientResponse(
    TemporaryMemory *pMemory,
    UWORD uwResponse
) {
    CS_VALUE_MAP_BEGIN( mapClientResponses )
        CS_VALUE_MAP( "AVI_COMM_CHECK_RESPONSE",                        AVI_COMM_CHECK_RESPONSE ),
        
        CS_VALUE_MAP( "AVI_TAG_DATA_ALLEGRO",                           AVI_TAG_DATA_ALLEGRO ),
        CS_VALUE_MAP( "AVI_ALLEGRO_WRITE_PAGE_10_RESPONSE",             AVI_ALLEGRO_WRITE_PAGE_10_RESPONSE ),
        CS_VALUE_MAP( "AVI_ALLEGRO_WRITE_PAGE_10_ERROR_RESPONSE",       AVI_ALLEGRO_WRITE_PAGE_10_ERROR_RESPONSE ),
        CS_VALUE_MAP( "AVI_ALLEGRO_WRITE_TIMEOUT_RESPONSE",             AVI_ALLEGRO_WRITE_TIMEOUT_RESPONSE ),
        CS_VALUE_MAP( "AVI_ALLEGRO_SEEN_FRAME_COUNTER_REPORT",          AVI_ALLEGRO_SEEN_FRAME_COUNTER_REPORT ),
        CS_VALUE_MAP( "AVI_ALLEGRO_SEEN_FRAME_COUNTER_ERROR_REPORT",    AVI_ALLEGRO_SEEN_FRAME_COUNTER_ERROR_REPORT ),
        CS_VALUE_MAP( "AVI_ALLEGRO_NAK_RESPONSE",                       AVI_ALLEGRO_NAK_RESPONSE ),

        CS_VALUE_MAP( "AVI_SEGO_STREAMLINED_READ_RESPONSE",             AVI_SEGO_STREAMLINED_READ_RESPONSE ),
        CS_VALUE_MAP( "AVI_SEGO_STREAMLINED_WRITE_RESPONSE",            AVI_SEGO_STREAMLINED_WRITE_RESPONSE ),
        CS_VALUE_MAP( "AVI_SEGO_READ_VERIFY_PAGE_RESPONSE",             AVI_SEGO_READ_VERIFY_PAGE_RESPONSE ),
        CS_VALUE_MAP( "AVI_SEGO_STREAMLINED_WRITE_TIMEOUT_RESPONSE",    AVI_SEGO_STREAMLINED_WRITE_TIMEOUT_RESPONSE ),
        CS_VALUE_MAP( "AVI_SEGO_SEEN_FRAME_COUNTER_REPORT",             AVI_SEGO_SEEN_FRAME_COUNTER_REPORT ),
        CS_VALUE_MAP( "AVI_SEGO_SEEN_FRAME_COUNTER_ERROR_REPORT",       AVI_SEGO_SEEN_FRAME_COUNTER_ERROR_REPORT ),
        CS_VALUE_MAP( "AVI_SEGO_EXTENDED_SEEN_FRAME_COUNTER_REPORT",    AVI_SEGO_EXTENDED_SEEN_FRAME_COUNTER_REPORT ),
        CS_VALUE_MAP( "AVI_SEGO_GROUP_SELECT_EQUAL_RESPONSE",           AVI_SEGO_GROUP_SELECT_EQUAL_RESPONSE ),

        CS_VALUE_MAP( "AVI_CVISN_READ_RESPONSE",                        AVI_CVISN_READ_RESPONSE ),
        CS_VALUE_MAP( "AVI_CVISN_SEEN_FRAME_COUNTER_REPORT",            AVI_CVISN_SEEN_FRAME_COUNTER_REPORT ),

        CS_VALUE_MAP( "AVI_IAG_READ_WRITE_ATTEMPT_RESPONSE",            AVI_IAG_READ_WRITE_ATTEMPT_RESPONSE ),
        CS_VALUE_MAP( "AVI_IAG_ADJACENT_LANE_WRITE_FAILED_RESPONSE",    AVI_IAG_ADJACENT_LANE_WRITE_FAILED_RESPONSE ),
        CS_VALUE_MAP( "AVI_IAG_TAG_ALREADY_PROGRAMMED_RESPONSE",        AVI_IAG_TAG_ALREADY_PROGRAMMED_RESPONSE ),
        CS_VALUE_MAP( "AVI_IAG_SEEN_FRAME_COUNTER_REPORT",              AVI_IAG_SEEN_FRAME_COUNTER_REPORT ),
        CS_VALUE_MAP( "AVI_IAG_ORT_ADJACENT_LANE_WRITE_FAILED_RESPONSE",AVI_IAG_ORT_ADJACENT_LANE_WRITE_FAILED_RESPONSE ),

        CS_VALUE_MAP( "AVI_TITLE21_READ_RESPONSE",                      AVI_TITLE21_READ_RESPONSE ),
        
        CS_VALUE_MAP( "AVI_ATA_HALF_FRAME_RESPONSE",                    AVI_ATA_HALF_FRAME_RESPONSE ),
        CS_VALUE_MAP( "AVI_ATA_FULL_FRAME_RESPONSE",                    AVI_ATA_FULL_FRAME_RESPONSE ),
        
        CS_VALUE_MAP( "AVI_ALLEGRO_TAG_DATA_BUFFERED",                  AVI_ALLEGRO_TAG_DATA_BUFFERED ),
        CS_VALUE_MAP( "AVI_SEGO_STREAMLINED_READ_RESPONSE_BUFFERED",    AVI_SEGO_STREAMLINED_READ_RESPONSE_BUFFERED ),
        CS_VALUE_MAP( "AVI_SEGO_STREAMLINED_WRITE_RESPONSE_BUFFERED",   AVI_SEGO_STREAMLINED_WRITE_RESPONSE_BUFFERED ),
        CS_VALUE_MAP( "AVI_CVISN_READ_RESPONSE_BUFFERED",               AVI_CVISN_READ_RESPONSE_BUFFERED ),
        CS_VALUE_MAP( "AVI_IAG_READ_WRITE_ATTEMPT_RESPONSE_BUFFERED",   AVI_IAG_READ_WRITE_ATTEMPT_RESPONSE_BUFFERED ),
        CS_VALUE_MAP( "AVI_TITLE21_READ_RESPONSE_BUFFERED",             AVI_TITLE21_READ_RESPONSE_BUFFERED ),
        CS_VALUE_MAP( "AVI_ATA_HALF_FRAME_RESPONSE_BUFFERED",           AVI_ATA_HALF_FRAME_RESPONSE_BUFFERED ),
        CS_VALUE_MAP( "AVI_ATA_FULL_FRAME_RESPONSE_BUFFERED",           AVI_ATA_FULL_FRAME_RESPONSE_BUFFERED ),
        
        CS_VALUE_MAP( "AVI_LIGHT_CURRENT_RESPONSE",                     AVI_LIGHT_CURTAIN_RESPONSE ),

        CS_VALUE_MAP( "AVI_TIME_AND_DATE",                              AVI_TIME_AND_DATE ),
        CS_VALUE_MAP( "AVI_DEVICE_STATUS",                              AVI_DEVICE_STATUS ),
        CS_VALUE_MAP( "AVI_DETAILED_DEVICE_STATUS",                     AVI_DETAILED_DEVICE_STATUS ),
        CS_VALUE_MAP( "AVI_MODE_CHANGED",                               AVI_MODE_CHANGED ),
        CS_VALUE_MAP( "AVI_FIRMWARE_VERSION_REPORT",                    AVI_FIRMWARE_VERSION_REPORT ),

        CS_VALUE_MAP( "AVI_BUFFERED_TRANSACTIONS_REPORT",               AVI_BUFFERED_TRANSACTIONS_REPORT ),
   
        CS_VALUE_MAP( "AVI_COMMAND_FAILURE_REPORT",                     AVI_COMMAND_FAILURE_REPORT ),
   
        CS_VALUE_MAP( "AVI_GET_RF_PARAMETERS_RESPONSE",                 AVI_GET_RF_PARAMETERS_RESPONSE ),
        CS_VALUE_MAP( "AVI_GET_PROTOCOL_PARAMETERS_RESPONSE",           AVI_GET_PROTOCOL_PARAMETERS_RESPONSE ),
        CS_VALUE_MAP( "AVI_GET_DRIVER_OPTIONS_RESPONSE",                AVI_GET_DRIVER_OPTIONS_RESPONSE ),
    
        CS_VALUE_MAP( "AVI_TDP_RESPONSE",                               AVI_TDP_RESPONSE ),
    CS_VALUE_MAP_END

    return( sFormatMappedValue( mapClientResponses, (ULONGWORD) uwResponse, pMemory ) ) ;
}

#if 0
// currently unused
PRIVATE CHAR *
sReasonCode(
    TemporaryMemory *pMemory,
    UWORD uwReasonCode
) {
    CS_VALUE_MAP_BEGIN( mapReasonCodes )
        CS_VALUE_MAP( "NO_FAULTS",                                      AVI_REASON_NO_FAULTS ),
        CS_VALUE_MAP( "SYSTEM_TIME_FAULT",                              AVI_REASON_SYSTEM_TIMER_FAULT ),
        CS_VALUE_MAP( "BMU_INIT_FAULT",                                 AVI_REASON_BMU_INIT_FAULT ),
        CS_VALUE_MAP( "SYSTEM_QUEUE_INIT_FAULT",                        AVI_REASON_SYSTEM_QUEUE_INIT_FAULT ),
        CS_VALUE_MAP( "DATABASE_INIT_FAULT",                            AVI_REASON_DATABASE_INIT_FAULT ),
        CS_VALUE_MAP( "TASK_INIT_FAULT",                                AVI_REASON_TASK_INIT_FAULT ),
        CS_VALUE_MAP( "ERASE_FLASH_FAULT",                              AVI_REASON_ERASE_FLASH_FAULT ),
        CS_VALUE_MAP( "WRITE_FLASH_FAULT",                              AVI_REASON_WRITE_FLASH_FAULT ),
        CS_VALUE_MAP( "SYSTEM_INTERFACE_FAULT",                         AVI_REASON_SYSTEM_INTERFACE_FAULT ),
        CS_VALUE_MAP( "LC_INTERFACE_FAULT",                             AVI_REASON_LC_INTERFACE_FAULT ),

        CS_VALUE_MAP( "SYSTEM_INTERFACE_GROUP_FAULT",                   AVI_REASON_SYSTEM_INTERFACE_GROUP_FAULT ),
        CS_VALUE_MAP( "MODE_COMMAND_GROUP_FAULT",                       AVI_REASON_MODE_COMMAND_GROUP_FAULT ),
        CS_VALUE_MAP( "RF_TRANSCEIVER_GROUP_FAULT",                     AVI_REASON_RF_TRANSCEIVER_GROUP_FAULT ),
        CS_VALUE_MAP( "TAG_CONFIGURATION_GROUP_FAULT",                  AVI_REASON_TAG_CONFIGURATION_GROUP_FAULT ),
        CS_VALUE_MAP( "TAG_TRANSACTION_GROUP_FAULT",                    AVI_REASON_TAG_TRANSACTION_GROUP_FAULT ),
        CS_VALUE_MAP( "DIAGNOSTIC_GROUP_FAULT",                         AVI_REASON_DIAGNOSTIC_GROUP_FAULT ),
        CS_VALUE_MAP( "INITIALIZATION_IN_PROGRESS",                     AVI_REASON_INITIALIZATION_IN_PROGRESS ),
        CS_VALUE_MAP( "INITIALIZATION_FAILURE",                         AVI_REASON_INITIALIZATION_FAILURE ),
        CS_VALUE_MAP( "DEVICE_COMMUNICATIONS_FAILURE",                  AVI_REASON_DEVICE_COMMUNICATIONS_FAILURE ),

        CS_VALUE_MAP( "RF_ADC_MAX_FAULT",                               AVI_REASON_RF_ADC_MAX_FAULT ),
        CS_VALUE_MAP( "RF_ADC_MIN_FAULT",                               AVI_REASON_RF_ADC_MIN_FAULT ),
        CS_VALUE_MAP( "RF_DAC1_MAX_FAULT",                              AVI_REASON_RF_DAC1_MAX_FAULT ),
        CS_VALUE_MAP( "RF_DAC1_MINH_FAULT",                             AVI_REASON_RF_DAC1_MIN_FAULT ),
        CS_VALUE_MAP( "RF_DAC2_MAX_FAULT",                              AVI_REASON_RF_DAC2_MAX_FAULT ),
        CS_VALUE_MAP( "RF_DAC2_MIN_FAULT",                              AVI_REASON_RF_DAC2_MIN_FAULT ),
        CS_VALUE_MAP( "RF_DOM_DAC_MAX_FAULT",                           AVI_REASON_RF_DOM_DAC_MAX_FAULT ),
        CS_VALUE_MAP( "RF_DOM_DAC_MIN_FAULT",                           AVI_REASON_RF_DOM_DAC_MIN_FAULT ),
        CS_VALUE_MAP( "RF_SOURCE1_UNLOCKED_FAULT",                      AVI_REASON_RF_SOURCE1_UNLOCKED_FAULT ),
        CS_VALUE_MAP( "RF_SOURCE2_UNLOCKED_FAULT",                      AVI_REASON_RF_SOURCE2_UNLOCKED_FAULT ),
        CS_VALUE_MAP( "RF_TRANSCEIVER_UNCALIBRATED_FAULT",              AVI_REASON_RF_TRANSCEIVER_UNCALIBRATED_FAULT ),
        CS_VALUE_MAP( "RF_TRANSCEIVER_5V_OVER_VOLTAGE_FAULT",           AVI_REASON_RF_TRANSCEIVER_5V_OVER_VOLTAGE_FAULT ),
        CS_VALUE_MAP( "RF_TRANSCEIVER_5V_UNDER_VOLTAGE_FAULT",          AVI_REASON_RF_TRANSCEIVER_5V_UNDER_VOLTAGE_FAULT ),
        CS_VALUE_MAP( "GPS_POWER_ON_FAULT",                             AVI_REASON_GPS_POWER_ON_FAULT ),

        CS_VALUE_MAP( "FRAM_FAULT",                                     AVI_REASON_FRAM_FAULT ),
        CS_VALUE_MAP( "FRAM_DATA_STORAGE_FAULT",                        AVI_REASON_FRAM_DATA_STORAGE_FAULT ),
        CS_VALUE_MAP( "FPGA1_FAULT",                                    AVI_REASON_FPGA1_FAULT ),
        CS_VALUE_MAP( "FPGA2_FAULT",                                    AVI_REASON_FPGA2_FAULT ),
        CS_VALUE_MAP( "POWER_SUPPLY_FAULT",                             AVI_REASON_POWER_SUPPLY_FAULT ),
        CS_VALUE_MAP( "DIGBRD_OVER_VOLTAGE_FAULT",                      AVI_REASON_DIGBRD_OVER_VOLTAGE_FAULT ),
        CS_VALUE_MAP( "DIGBRD_UNDER_VOLTAGE_FAULT",                     AVI_REASON_DIGBRD_UNDER_VOLTAGE_FAULT ),
        CS_VALUE_MAP( "GPS_AUTO_SURVEY_FAULT",                          AVI_REASON_GPS_AUTO_SURVEY_FAULT ),
        CS_VALUE_MAP( "GPS_TRAIM_ALARM_SET_FAULT",                      AVI_REASON_GPS_TRAIM_ALARM_SET_FAULT ),
        CS_VALUE_MAP( "GPS_SELF_TEST_FAULT",                            AVI_REASON_GPS_SELF_TEST_FAULT ),
        CS_VALUE_MAP( "GPS_TWO_MASTERS_FAULT",                          AVI_REASON_TDM_TWO_MASTERS_FAULT ),
        CS_VALUE_MAP( "TDM_MASTER_SLAVE_FAULT",                         AVI_REASON_TDM_MASTER_SLAVE_FAULT ),
        CS_VALUE_MAP( "TDM_CLOCK_FAULT",                                AVI_REASON_TDM_CLOCK_FAULT ),
        CS_VALUE_MAP( "GPS_WINDOW_FAULT",                               AVI_REASON_GPS_WINDOW_FAULT ),
        CS_VALUE_MAP( "GPS_ONE_PPS_FAULT",                              AVI_REASON_GPS_ONE_PPS_FAULT ),
        CS_VALUE_MAP( "GPS_COMM_FAULT",                                 AVI_REASON_GPS_COMM_LINK_FAULT ),
        CS_VALUE_MAP( "SERIAL_COMM_LINK_FAULT",                         AVI_REASON_SERIAL_COMM_LINK_FAULT ),
        CS_VALUE_MAP( "UDP_IP_COMM_LINK_FAULT",                         AVI_REASON_UDP_IP_COMM_LINK_FAULT ),
        CS_VALUE_MAP( "SERIAL_DEBUG_COMM_LINK_FAULT",                   AVI_REASON_SERIAL_DEBUG_COMM_LINK_FAULT ),
        CS_VALUE_MAP( "RF_TRANSCEIVER_COMM_LINK_FAULT",                 AVI_REASON_RF_TRANSCEIVER_COMM_LINK_FAULT ),
        CS_VALUE_MAP( "DOWNLINK_FREQUENCY_CONFIG_FAULT",                AVI_REASON_DOWNLINK_FREQUENCY_CONFIG_FAULT ),
        CS_VALUE_MAP( "UPLINK_FREQUENCY_CONFIG_FAULT",                  AVI_REASON_UPLINK_FREQUENCY_CONFIG_FAULT ),
        CS_VALUE_MAP( "READER_MAINTENANCE_IN_PROGRESS",                 AVI_REASON_READER_MAINTENANCE_IN_PROGRESS ),
        CS_VALUE_MAP( "APPLICATION_FIRMWARE_CHECKSUM_FAULT",            AVI_REASON_APPLICATION_FIRMWARE_CHECKSUM_FAULT ),
        CS_VALUE_MAP( "READER_CONFIGURATION_FAULT",                     AVI_REASON_READER_CONFIGURATION_FAULT ),
    CS_VALUE_MAP_END

    return( sFormatMappedValue( mapReasonCodes, (ULONGWORD) uwReasonCode, pMemory ) ) ;
}
#endif

/**************************************************************************************************
 *
 * AviModeRequest_Msg - AVI_MODE_REQUEST
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviModeRequest_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviModeRequest_Msg, sizeof( AviModeRequest_Msg ) )
        BS_BITFIELD( AviModeRequest_Msg,                "TxId",                 uwTxId,                     0,  16 ),
        BS_BITFIELD( AviModeRequest_Msg,                "Requested Mode",       uwRequestedMode,           16,  32 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviModeRequest_Msg ) ;
}

/**************************************************************************************************
 *
 * AviDeviceStatus_Msg - AVI_DEVICE_STATUS
 *
 **************************************************************************************************/

CHAR *
sFormatDeviceStatusCode(
    BS_BITSTREAM_INFO   *p,
    CHAR                *sName,
    ULONGWORD           ulValue,
    CHAR                *sFormatBuffer
) {
    p = p ;
    sprintf( sFormatBuffer, "    %-32s : %lu\n", sName, ulValue ) ;
    return( sFormatBuffer ) ;
}

BS_BITSTREAM_INFO *
pAviDeviceStatus_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviDeviceStatus_Msg, sizeof( AviDeviceStatus_Msg ) )
        BS_BITFIELD( AviDeviceStatus_Msg,               "TxId",                 uwTxId,                     0,  16 ),
        BS_BITFIELD( AviDeviceStatus_Msg,               "Device ID",            uwDeviceId,                16,  16 ),
        BS_BITFIELD( AviDeviceStatus_Msg,               "Time",                 Time,                      32,  32 ),
        BS_BITFIELD( AviDeviceStatus_Msg,               "Status",               ucStatus,                  64,  8 ),
        BS_BITFIELD( AviDeviceStatus_Msg,               "State",                ucState,                   72,  8 ),
        BS_BITFIELD( AviDeviceStatus_Msg,               "Reason",               ucReason,                  80,  8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviDeviceStatus_Msg ) ;
}

/**************************************************************************************************
 *
 * AviDetailedDeviceStatus_Msg - AVI_DETAILED_DEVICE_STATUS 
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviDetailedDeviceStatus_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviDetailedDeviceStatus_Msg, sizeof( AviDetailedDeviceStatus_Msg ) )
        BS_BITFIELD( AviDetailedDeviceStatus_Msg,       "TxId",                 uwTxId,                        0,   2 * 8 ),
        BS_BITFIELD( AviDetailedDeviceStatus_Msg,       "Device ID",            uwDeviceId,                2 * 8,   2 * 8 ),
        BS_BITFIELD( AviDetailedDeviceStatus_Msg,       "Time",                 Time,                      4 * 8,   4 * 8 ),
        BS_BITFIELD( AviDetailedDeviceStatus_Msg,       "Reader Status",        ucReaderStatus,            8 * 8,   8 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviDetailedDeviceStatus_Msg ) ;
}

/**************************************************************************************************
 *
 * AviModeChanged_Msg - AVI_MODE_CHANGED 
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviModeChanged_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviModeReport_Msg, sizeof( AviModeReport_Msg ) )
        BS_BITFIELD( AviModeReport_Msg,                 "TxId",                 uwTxId,                     0,  16 ),
        BS_BITFIELD( AviModeReport_Msg,                 "Device ID",            uwDeviceId,                16,  16 ),
        BS_BITFIELD( AviModeReport_Msg,                 "Mode",                 uwMode,                    32,  16 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviModeReport_Msg ) ;
}

/**************************************************************************************************
 *
 * AviTimeAndDate_Msg - AVI_TIME_AND_DATE
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviTimeAndDate_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviTimeAndDate_Msg, sizeof( AviTimeAndDate_Msg ) )
        BS_BITFIELD( AviTimeAndDate_Msg,                "TxId",                 uwTxId,                     0,  16 ),
        BS_BITFIELD( AviTimeAndDate_Msg,                "Device ID",            uwDeviceId,             2 * 8,  16 ),
        BS_BITFIELD( AviTimeAndDate_Msg,                "Hour",                 Time.ucHour,            4 * 8,   8 ),
        BS_BITFIELD( AviTimeAndDate_Msg,                "Minute",               Time.ucMinute,          5 * 8,   8 ),
        BS_BITFIELD( AviTimeAndDate_Msg,                "Second",               Time.ucSecond,          6 * 8,   8 ),
        BS_BITFIELD( AviTimeAndDate_Msg,                "Hundredths",           Time.ucHundredths,      7 * 8,   8 ),
        BS_BITFIELD( AviTimeAndDate_Msg,                "Month",                Time.ucMonth,           8 * 8,   8 ),
        BS_BITFIELD( AviTimeAndDate_Msg,                "Day",                  Time.ucDay,             9 * 8,   8 ),
        BS_BITFIELD( AviTimeAndDate_Msg,                "Year",                 Time.ucYear,           10 * 8,   8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviTimeAndDate_Msg ) ;
}

/**************************************************************************************************
 *
 * AviAllegroWritePage10wGenAck_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviAllegroWritePage10wGenAck_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviAllegroWritePage10wGenAck_Msg, sizeof( AviAllegroWritePage10wGenAck_Msg ) )
        BS_BITFIELD( AviAllegroWritePage10wGenAck_Msg,  "TxId",                 uwTxId,                     0,  2 * 8 ),
        BS_BITFIELD( AviAllegroWritePage10wGenAck_Msg,  "Tag ID",               ulTagID,                   16,  4 * 8 ),
        BS_BITFIELD( AviAllegroWritePage10wGenAck_Msg,  "Page Data",            ucPageData,                48, 16 * 8 ),
        BS_BITFIELD( AviAllegroWritePage10wGenAck_Msg,  "Gen Ack Enable",       bGenAckEnable,            176,      8 ),
        BS_BITFIELD( AviAllegroWritePage10wGenAck_Msg,  "Write Page 10 Enable", bWritePage10Enable,       184,      8 ),
        BS_BITFIELD( AviAllegroWritePage10wGenAck_Msg,  "Options",              ucOptions,                192,      8 ),
        BS_BITFIELD( AviAllegroWritePage10wGenAck_Msg,  "Page Number",          uwPageNumber,             200,  2 * 8 ),
        BS_BITFIELD( AviAllegroWritePage10wGenAck_Msg,  "A/V Options",          ucAVOptions,              216,      8 ),
        BS_BITFIELD( AviAllegroWritePage10wGenAck_Msg,  "Tag Squelch Timeout",  ucTagSquelchTimeout,      224,      8 ),
        BS_BITFIELD( AviAllegroWritePage10wGenAck_Msg,  "Condition Code",       ucConditionCode,          232,      8 ),
        BS_BITFIELD( AviAllegroWritePage10wGenAck_Msg,  "LCD Message Pointer",  ucLcdMessagePagePointer,  240,      8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviAllegroWritePage10wGenAck_Msg ) ;
}

/**************************************************************************************************
 *
 * AviSetSeGoWriteData_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviSetSeGoWriteData_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviSetSeGoWriteData_Msg, sizeof( AviSetSeGoWriteData_Msg) )
        BS_BITFIELD( AviSetSeGoWriteData_Msg,           "TxId",                 uwTxId,                     0,  2 * 8 ),
        BS_BITFIELD( AviSetSeGoWriteData_Msg,           "Address",              ucAddress,                 16,      8 ),
        BS_BITFIELD( AviSetSeGoWriteData_Msg,           "Byte Data",            ucByteData,                24,      8 ),
        BS_BITFIELD( AviSetSeGoWriteData_Msg,           "Starting Address",     ucStartingAddress,         32,      8 ),
        BS_BITFIELD( AviSetSeGoWriteData_Msg,           "Page Data",            ucPageData,                40,  8 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviSetSeGoWriteData_Msg ) ;
}

/**************************************************************************************************
 *
 * AviSetIagWriteData_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviSetIagWriteData_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviSetIagWriteData_Msg, sizeof( AviSetIagWriteData_Msg ) )
        BS_BITFIELD( AviSetIagWriteData_Msg,            "TxId",                 uwTxId,                     0,  2 * 8 ),
        BS_BITFIELD( AviSetIagWriteData_Msg,            "Agency ID",            ucAgencyId,                 2,  1 * 8 ),
        BS_BITFIELD( AviSetIagWriteData_Msg,            "Plaza ID",             ucPlazaId,                  3,  1 * 8 ),
        BS_BITFIELD( AviSetIagWriteData_Msg,            "Lane ID",              ucLaneId,                   4,  1 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviSetIagWriteData_Msg ) ;
}

/**************************************************************************************************
 *
 * AviFirmwareData_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviFirmwareData_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviFirmwareData_Msg, sizeof( AviFirmwareData_Msg ) )
        BS_BITFIELD( AviFirmwareData_Msg,               "TxId",                 uwTxId,                     0,  2 * 8 ),
        BS_BITFIELD( AviFirmwareData_Msg,               "Data Length",          ucDataLength,           2 * 8,  1 * 8 ),        
        BS_BITFIELD( AviFirmwareData_Msg,               "Firmware Record",      ucFirmwareData,         3 * 8, 64 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviFirmwareData_Msg ) ;
}

/**************************************************************************************************
 *
 * AviAllegroTagData_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviAllegroTagData_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviAllegroTagData_Msg, sizeof( AviAllegroTagData_Msg ) )
        BS_BITFIELD( AviAllegroTagData_Msg,             "TxId",                 uwTxId,                     0,  2 * 8 ),
        BS_BITFIELD( AviAllegroTagData_Msg,             "Device ID",            uwDeviceId,                16,  2 * 8 ),
        
        BS_BITFIELD( AviAllegroTagData_Msg,             "Hour",                 TimeStamp.ucHour,          32,      8 ),
        BS_BITFIELD( AviAllegroTagData_Msg,             "Minute",               TimeStamp.ucMinute,        40,      8 ),
        BS_BITFIELD( AviAllegroTagData_Msg,             "Second",               TimeStamp.ucSecond,        48,      8 ),
        BS_BITFIELD( AviAllegroTagData_Msg,             "Hundredths",           TimeStamp.ucHundredths,    56,      8 ),
        BS_BITFIELD( AviAllegroTagData_Msg,             "Month",                TimeStamp.ucMonth,         64,      8 ),
        BS_BITFIELD( AviAllegroTagData_Msg,             "Day",                  TimeStamp.ucDay,           72,      8 ),
        BS_BITFIELD( AviAllegroTagData_Msg,             "Year",                 TimeStamp.ucYear,          80,      8 ),
        
        BS_BITFIELD( AviAllegroTagData_Msg,             "Options",              ucOptions,                 88,      8 ),
        BS_BITFIELD( AviAllegroTagData_Msg,             "Tag ID",               ulTagId,                   96,  4 * 8 ),
        BS_BITFIELD( AviAllegroTagData_Msg,             "Page Number",          uwPageNumber,             128,  2 * 8 ),
        BS_BITFIELD( AviAllegroTagData_Msg,             "Page Data",            ucPageData,               136, 16 * 8 ),
        BS_BITFIELD( AviAllegroTagData_Msg,             "ECC",                  uwECC,                    264,  2 * 8 ),
        BS_BITFIELD( AviAllegroTagData_Msg,             "Anti-Playback Code",   ucAntiPlaybackCode,       280,      8 ),
        BS_BITFIELD( AviAllegroTagData_Msg,             "BIST Code",            ucBISTCode,               288,      8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviAllegroTagData_Msg ) ;
}

/**************************************************************************************************
 *
 * AviSeGoTagData_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviSeGoTagData_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviSeGoTagData_Msg, sizeof( AviSeGoTagData_Msg ) )
        BS_BITFIELD( AviSeGoTagData_Msg,                "TxId",                 uwTxId,                     0,  2 * 8 ),
        BS_BITFIELD( AviSeGoTagData_Msg,                "Device ID",            uwDeviceId,                16,  2 * 8 ),
        
        BS_BITFIELD( AviSeGoTagData_Msg,                "Hour",                 TimeStamp.ucHour,          32,      8 ),
        BS_BITFIELD( AviSeGoTagData_Msg,                "Minute",               TimeStamp.ucMinute,        40,      8 ),
        BS_BITFIELD( AviSeGoTagData_Msg,                "Second",               TimeStamp.ucSecond,        48,      8 ),
        BS_BITFIELD( AviSeGoTagData_Msg,                "Hundredths",           TimeStamp.ucHundredths,    56,      8 ),
        BS_BITFIELD( AviSeGoTagData_Msg,                "Month",                TimeStamp.ucMonth,         64,      8 ),
        BS_BITFIELD( AviSeGoTagData_Msg,                "Day",                  TimeStamp.ucDay,           72,      8 ),
        BS_BITFIELD( AviSeGoTagData_Msg,                "Year",                 TimeStamp.ucYear,          80,      8 ),
        
        BS_BITFIELD( AviSeGoTagData_Msg,                "Tag ID",               ucTagId,                   88,  8 * 8 ),
        BS_BITFIELD( AviSeGoTagData_Msg,                "Tag Data",             ucTagData,                152,  8 * 8 ),
        BS_BITFIELD( AviSeGoTagData_Msg,                "CRC",                  uwCRC,                    216,  2 * 8 ),
        BS_BITFIELD( AviSeGoTagData_Msg,                "Response Code",        ucResponseCode,           232,  1 * 8 ),
        
        BS_BITFIELD( AviSeGoTagData_Msg,                "Address",              ucAddress,                240,  1 * 8 ),
        BS_BITFIELD( AviSeGoTagData_Msg,                "Byte Data",            ucByteData,               248,  1 * 8 ),
        BS_BITFIELD( AviSeGoTagData_Msg,                "Starting Address",     ucStartingAddress,        256,  1 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviSeGoTagData_Msg ) ;
}

/**************************************************************************************************
 *
 * AviSeenFrameCounterReport_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviSeenFrameCounterReport_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviSeenFrameCounterReport_Msg, sizeof( AviSeenFrameCounterReport_Msg ) )
        BS_BITFIELD( AviSeenFrameCounterReport_Msg,     "TxId",                 uwTxId,                     0,  2 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReport_Msg,     "Device ID",            uwDeviceId,                16,  2 * 8 ),
        
        BS_BITFIELD( AviSeenFrameCounterReport_Msg,     "Hour",                 TimeStamp.ucHour,          32,      8 ),
        BS_BITFIELD( AviSeenFrameCounterReport_Msg,     "Minute",               TimeStamp.ucMinute,        40,      8 ),
        BS_BITFIELD( AviSeenFrameCounterReport_Msg,     "Second",               TimeStamp.ucSecond,        48,      8 ),
        BS_BITFIELD( AviSeenFrameCounterReport_Msg,     "Hundredths",           TimeStamp.ucHundredths,    56,      8 ),
        BS_BITFIELD( AviSeenFrameCounterReport_Msg,     "Month",                TimeStamp.ucMonth,         64,      8 ),
        BS_BITFIELD( AviSeenFrameCounterReport_Msg,     "Day",                  TimeStamp.ucDay,           72,      8 ),
        BS_BITFIELD( AviSeenFrameCounterReport_Msg,     "Year",                 TimeStamp.ucYear,          80,      8 ),
        
        BS_BITFIELD( AviSeenFrameCounterReport_Msg,     "Seen Count",           uwSeenCount,               88,  2 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviSeenFrameCounterReport_Msg ) ;
}

/**************************************************************************************************
 *
 * AviCvisnTagData_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviCvisnTagData_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviCvisnTagData_Msg, sizeof( AviCvisnTagData_Msg ) )
        BS_BITFIELD( AviCvisnTagData_Msg,               "TxId",                 uwTxId,                     0,      2 * 8 ),
        BS_BITFIELD( AviCvisnTagData_Msg,               "Device ID",            uwDeviceId,                 2 * 8,  2 * 8 ),
        
        BS_BITFIELD( AviCvisnTagData_Msg,               "Hour",                 TimeStamp.ucHour,           4 * 8,      8 ),
        BS_BITFIELD( AviCvisnTagData_Msg,               "Minute",               TimeStamp.ucMinute,         5 * 8,      8 ),
        BS_BITFIELD( AviCvisnTagData_Msg,               "Second",               TimeStamp.ucSecond,         6 * 8,      8 ),
        BS_BITFIELD( AviCvisnTagData_Msg,               "Hundredths",           TimeStamp.ucHundredths,     7 * 8,      8 ),
        BS_BITFIELD( AviCvisnTagData_Msg,               "Month",                TimeStamp.ucMonth,          8 * 8,      8 ),
        BS_BITFIELD( AviCvisnTagData_Msg,               "Day",                  TimeStamp.ucDay,            9 * 8,      8 ),
        BS_BITFIELD( AviCvisnTagData_Msg,               "Year",                 TimeStamp.ucYear,          10 * 8,      8 ),
        
        BS_BITFIELD( AviCvisnTagData_Msg,               "Transponder ID",       ulTransponderId,           11 * 8,  4 * 8 ),
        BS_BITFIELD( AviCvisnTagData_Msg,               "Message",              uwMessage,                 15 * 8,  2 * 8 ),
        BS_BITFIELD( AviCvisnTagData_Msg,               "CRC",                  uwCRC,                     17 * 8,  2 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviCvisnTagData_Msg ) ;
}

/**************************************************************************************************
 *
 * AviIagTransaction_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviIagTransaction_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviIagTransaction_Msg, sizeof( AviIagTransaction_Msg ) )
        BS_BITFIELD( AviIagTransaction_Msg,             "TxId",                 uwTxId,                     0,      2 * 8 ),
        BS_BITFIELD( AviIagTransaction_Msg,             "Device ID",            uwDeviceId,                 2 * 8,  2 * 8 ),
        
        BS_BITFIELD( AviIagTransaction_Msg,             "Hour",                 TimeStamp.ucHour,           4 * 8,      8 ),
        BS_BITFIELD( AviIagTransaction_Msg,             "Minute",               TimeStamp.ucMinute,         5 * 8,      8 ),
        BS_BITFIELD( AviIagTransaction_Msg,             "Second",               TimeStamp.ucSecond,         6 * 8,      8 ),
        BS_BITFIELD( AviIagTransaction_Msg,             "Hundredths",           TimeStamp.ucHundredths,     7 * 8,      8 ),
        BS_BITFIELD( AviIagTransaction_Msg,             "Month",                TimeStamp.ucMonth,          8 * 8,      8 ),
        BS_BITFIELD( AviIagTransaction_Msg,             "Day",                  TimeStamp.ucDay,            9 * 8,      8 ),
        BS_BITFIELD( AviIagTransaction_Msg,             "Year",                 TimeStamp.ucYear,          10 * 8,      8 ),
        
        BS_BITFIELD( AviIagTransaction_Msg,             "Read Only Data",       ucReadOnlyData,            11 * 8, 12 * 8 ),
        BS_BITFIELD( AviIagTransaction_Msg,             "Pre-Write Data",       ucPreWriteData,            23 * 8, 20 * 8 ),
        BS_BITFIELD( AviIagTransaction_Msg,             "Post-Write Data",      ucPostWriteData,           43 * 8, 20 * 8 ),

    BS_BITSTREAM_TABLE_END

    return( bitstreamAviIagTransaction_Msg ) ;
}

/**************************************************************************************************
 *
 * AviTitle21TagData_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviTitle21TagData_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviTitle21TagData_Msg, sizeof( AviTitle21TagData_Msg ) )
        BS_BITFIELD( AviTitle21TagData_Msg,             "TxId",                 uwTxId,                         0,  2 * 8 ),
        BS_BITFIELD( AviTitle21TagData_Msg,             "Device ID",            uwDeviceId,                 2 * 8,  2 * 8 ),
        
        BS_BITFIELD( AviTitle21TagData_Msg,             "Hour",                 TimeStamp.ucHour,           4 * 8,      8 ),
        BS_BITFIELD( AviTitle21TagData_Msg,             "Minute",               TimeStamp.ucMinute,         5 * 8,      8 ),
        BS_BITFIELD( AviTitle21TagData_Msg,             "Second",               TimeStamp.ucSecond,         6 * 8,      8 ),
        BS_BITFIELD( AviTitle21TagData_Msg,             "Hundredths",           TimeStamp.ucHundredths,     7 * 8,      8 ),
        BS_BITFIELD( AviTitle21TagData_Msg,             "Month",                TimeStamp.ucMonth,          8 * 8,      8 ),
        BS_BITFIELD( AviTitle21TagData_Msg,             "Day",                  TimeStamp.ucDay,            9 * 8,      8 ),
        BS_BITFIELD( AviTitle21TagData_Msg,             "Year",                 TimeStamp.ucYear,          10 * 8,      8 ),
        
        BS_BITFIELD( AviTitle21TagData_Msg,             "Transponder ID",       ulTransponderId,           11 * 8,  4 * 8 ),
        BS_BITFIELD( AviTitle21TagData_Msg,             "CRC",                  uwCRC,                     15 * 8,  2 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviTitle21TagData_Msg ) ;
}

/**************************************************************************************************
 *
 * AviAtaTransaction_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviAtaTagData_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviAtaTagData_Msg, sizeof( AviAtaTagData_Msg ) )
        BS_BITFIELD( AviAtaTagData_Msg,                 "TxId",                 uwTxId,                         0,  2 * 8 ),
        BS_BITFIELD( AviAtaTagData_Msg,                 "Device ID",            uwDeviceId,                 2 * 8,  2 * 8 ),
        
        BS_BITFIELD( AviAtaTagData_Msg,                 "Hour",                 TimeStamp.ucHour,           4 * 8,      8 ),
        BS_BITFIELD( AviAtaTagData_Msg,                 "Minute",               TimeStamp.ucMinute,         5 * 8,      8 ),
        BS_BITFIELD( AviAtaTagData_Msg,                 "Second",               TimeStamp.ucSecond,         6 * 8,      8 ),
        BS_BITFIELD( AviAtaTagData_Msg,                 "Hundredths",           TimeStamp.ucHundredths,     7 * 8,      8 ),
        BS_BITFIELD( AviAtaTagData_Msg,                 "Month",                TimeStamp.ucMonth,          8 * 8,      8 ),
        BS_BITFIELD( AviAtaTagData_Msg,                 "Day",                  TimeStamp.ucDay,            9 * 8,      8 ),
        BS_BITFIELD( AviAtaTagData_Msg,                 "Year",                 TimeStamp.ucYear,          10 * 8,      8 ),
        
        BS_BITFIELD( AviAtaTagData_Msg,                 "Antenna",              ucAntenna,                 11 * 8,      8 ),
        BS_BITFIELD( AviAtaTagData_Msg,                 "Data",                 ucResponseData,            12 * 8, 16 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviAtaTagData_Msg ) ;
}

/**************************************************************************************************
 *
 * AviSeenFrameCounterReportRaw_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviSeenFrameCounterReportRaw_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviSeenFrameCounterReportRaw_Msg, sizeof( AviSeenFrameCounterReportRaw_Msg ) )
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "TxId",                 uwTxId,                              0,  2 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Device ID",            uwDeviceId,                      2 * 8,  2 * 8 ),
        
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Hour",                 TimeStamp.ucHour,                4 * 8,      8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Minute",               TimeStamp.ucMinute,              5 * 8,      8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Second",               TimeStamp.ucSecond,              6 * 8,      8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Hundredths",           TimeStamp.ucHundredths,          7 * 8,      8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Month",                TimeStamp.ucMonth,               8 * 8,      8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Day",                  TimeStamp.ucDay,                 9 * 8,      8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Year",                 TimeStamp.ucYear,               10 * 8,      8 ),
        
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Seen Counts",          uwNumSeenCounts,                11 * 8,  2 * 8 ),
        
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Tag ID 1",             SeenCounts[ 0 ].ulTagId,        13 * 8,  4 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Agency ID 1",          SeenCounts[ 0 ].uwAgencyId,     17 * 8,  2 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Seen Count 1",         SeenCounts[ 0 ].uwSeenCount,    19 * 8,  2 * 8 ),

        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Tag ID 2",             SeenCounts[ 1 ].ulTagId,        21 * 8,  4 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Agency ID 2",          SeenCounts[ 1 ].uwAgencyId,     25 * 8,  2 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Seen Count 2",         SeenCounts[ 1 ].uwSeenCount,    27 * 8,  2 * 8 ),

        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Tag ID 3",             SeenCounts[ 2 ].ulTagId,        21 * 8,  4 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Agency ID 3",          SeenCounts[ 2 ].uwAgencyId,     25 * 8,  2 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Seen Count 3",         SeenCounts[ 2 ].uwSeenCount,    27 * 8,  2 * 8 ),

        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Tag ID 4",             SeenCounts[ 3 ].ulTagId,        29 * 8,  4 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Agency ID 4",          SeenCounts[ 3 ].uwAgencyId,     33 * 8,  2 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Seen Count 4",         SeenCounts[ 3 ].uwSeenCount,    35 * 8,  2 * 8 ),

        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Tag ID 5",             SeenCounts[ 4 ].ulTagId,        37 * 8,  4 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Agency ID 5",          SeenCounts[ 4 ].uwAgencyId,     41 * 8,  2 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Seen Count 5",         SeenCounts[ 4 ].uwSeenCount,    43 * 8,  2 * 8 ),

        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Tag ID 6",             SeenCounts[ 5 ].ulTagId,        45 * 8,  4 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Agency ID 6",          SeenCounts[ 5 ].uwAgencyId,     49 * 8,  2 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Seen Count 6",         SeenCounts[ 5 ].uwSeenCount,    51 * 8,  2 * 8 ),

        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Tag ID 7",             SeenCounts[ 6 ].ulTagId,        53 * 8,  4 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Agency ID 7",          SeenCounts[ 6 ].uwAgencyId,     57 * 8,  2 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Seen Count 7",         SeenCounts[ 6 ].uwSeenCount,    59 * 8,  2 * 8 ),

        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Tag ID 8",             SeenCounts[ 7 ].ulTagId,        61 * 8,  4 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Agency ID 8",          SeenCounts[ 7 ].uwAgencyId,     65 * 8,  2 * 8 ),
        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "Seen Count 8",         SeenCounts[ 7 ].uwSeenCount,    67 * 8,  2 * 8 ),

        BS_BITFIELD( AviSeenFrameCounterReportRaw_Msg,  "SeGo ID",              ucSeGoId,                       69 * 8,  8 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviSeenFrameCounterReportRaw_Msg ) ;
}

/**************************************************************************************************
 *
 * AviBufferedTransactionRequest_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviBufferedTransactionRequest_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviBufferedTransactionRequest_Msg, sizeof( AviBufferedTransactionRequest_Msg ) )
        BS_BITFIELD( AviBufferedTransactionRequest_Msg, "TxId",                 uwTxId,                         0,  2 * 8 ),
        BS_BITFIELD( AviBufferedTransactionRequest_Msg, "Transaction Number",   ulTransactionNumber,        2 * 8,  4 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviBufferedTransactionRequest_Msg ) ;
}

/**************************************************************************************************
 *
 * AviBufferedTransactionsReport_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviBufferedTransactionsReport_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviBufferedTransactionsReport_Msg, sizeof( AviBufferedTransactionsReport_Msg ) )
        BS_BITFIELD( AviBufferedTransactionsReport_Msg, "TxId",                 uwTxId,                         0,  2 * 8 ),
        BS_BITFIELD( AviBufferedTransactionsReport_Msg, "Number Of Transactions",ulNumberOfTransactions,    2 * 8,  4 * 8 ),
        BS_BITFIELD( AviBufferedTransactionsReport_Msg, "Buffering In Progress", bBufferingInProgress,      6 * 8,  1 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviBufferedTransactionsReport_Msg ) ;
}

/**************************************************************************************************
 *
 * AviFirmwareVersionReport_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviFirmwareVersionReport_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviFirmwareVersionReport_Msg, sizeof( AviFirmwareVersionReport_Msg ) )
        BS_BITFIELD( AviFirmwareVersionReport_Msg,      "TxId",                 uwTxId,                                  0,  2 * 8 ),
        BS_BITFIELD( AviFirmwareVersionReport_Msg,      "Device ID",            uwDeviceId,                          2 * 8,  4 * 8 ),
        BS_BITFIELD( AviFirmwareVersionReport_Msg,      "CPU Boot",             ulCpuBootFirmwareVersion,            4 * 8,  4 * 8 ),
        BS_BITFIELD( AviFirmwareVersionReport_Msg,      "CPU Application",      ulCpuApplicationFirmwareVersion,     8 * 8,  4 * 8 ),
        BS_BITFIELD( AviFirmwareVersionReport_Msg,      "FPGA 1",               ulFPGA1FirmwareVersion,             12 * 8,  4 * 8 ),
        BS_BITFIELD( AviFirmwareVersionReport_Msg,      "FPGA 2",               ulFPGA2FirmwareVersion,             16 * 8,  4 * 8 ),
        BS_BITFIELD( AviFirmwareVersionReport_Msg,      "RF Transceiver FPGA",  ulRfTransceiverFPGAFirmwareVersion, 20 * 8,  4 * 8 ),
        BS_BITFIELD( AviFirmwareVersionReport_Msg,      "Serial Number",        cSerialNumber,                      24 * 8, 16 * 8 ),
        BS_BITFIELD( AviFirmwareVersionReport_Msg,      "Vendor Name",          cVendorName,                        40 * 8, 16 * 8 ),
        BS_BITFIELD( AviFirmwareVersionReport_Msg,      "Version Number",       cVersionNumber,                     56 * 8, 16 * 8 ),
        BS_BITFIELD( AviFirmwareVersionReport_Msg,      "Part Number",          cPartNumber,                        72 * 8, 16 * 8 ),
        BS_BITFIELD( AviFirmwareVersionReport_Msg,      "Serial Number 2",      cSerialNumber2,                     88 * 8, 16 * 8 ),
        BS_BITFIELD( AviFirmwareVersionReport_Msg,      "Driver Version",       cDriverVersion,                    104 * 8, 16 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviFirmwareVersionReport_Msg ) ;
}

/**************************************************************************************************
 *
 * AviRfParameters_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviRfParameters_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviRfParameters_Msg, sizeof( AviRfParameters_Msg ) )
        BS_BITFIELD( AviRfParameters_Msg,               "TxId",                         uwTxId,                          0,      2 * 8 ),
        BS_BITFIELD( AviRfParameters_Msg,               "Device ID",                    uwDeviceId,                  2 * 8,      2 * 8 ),
        BS_BITFIELD( AviRfParameters_Msg,               "Changes Pending",              bChangesPending,             4 * 8,      1 * 8 ),
        BS_BITFIELD( AviRfParameters_Msg,               "Downlink Frequency",           cDownlinkFrequency,          5 * 8,      8 * 8 ),
        BS_BITFIELD( AviRfParameters_Msg,               "Uplink Frequency",             cUplinkFrequency,           13 * 8,      8 * 8 ),
        BS_BITFIELD( AviRfParameters_Msg,               "Line Loss",                    ucLineLoss,                 21 * 8,      1 * 8 ),
        BS_BITFIELD( AviRfParameters_Msg,               "TDM Master Enable",            bTdmMasterEnable,           22 * 8,      1 * 8 ),
        BS_BITFIELD( AviRfParameters_Msg,               "TDM Slave Enable",             bTdmSlaveEnable,            23 * 8,      1 * 8 ),
        BS_BITFIELD( AviRfParameters_Msg,               "TDM GPS Master Enable",        bTdmGpsMasterEnable,        24 * 8,      1 * 8 ),
        BS_BITFIELD( AviRfParameters_Msg,               "TDM GPS Slave Enable",         bTdmGpsSlaveEnable,         25 * 8,      1 * 8 ),
        BS_BITFIELD( AviRfParameters_Msg,               "TDM Synchronization Period",   uwTdmSynchronizationPeriod, 26 * 8,      2 * 8 ),
        BS_BITFIELD( AviRfParameters_Msg,               "TDM Transaction Duration",     uwTdmTransactionDuration,   28 * 8,      2 * 8 ),
        BS_BITFIELD( AviRfParameters_Msg,               "TDM Transaction Delay",        uwTdmTransactionDelay,      30 * 8,      2 * 8 ),
        BS_BITFIELD( AviRfParameters_Msg,               "Slave Select Count",           ucTdmSlaveSelectCount,      32 * 8,      1 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviRfParameters_Msg ) ;
}

/**************************************************************************************************
 *
 * AviProtocolParameters_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviProtocolParameters_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviProtocolParameters_Msg, sizeof( AviProtocolParameters_Msg ) )
        BS_BITFIELD( AviProtocolParameters_Msg,         "TxId",                     uwTxId,                         0,      2 * 8 ),
        BS_BITFIELD( AviProtocolParameters_Msg,         "Device ID",                uwDeviceId,                 2 * 8,      2 * 8 ),
        BS_BITFIELD( AviProtocolParameters_Msg,         "Changes Pending",          bChangesPending,            4 * 8,      1 * 8 ),  
        BS_BITFIELD( AviProtocolParameters_Msg,         "Protocol",                 ucProtocol,                 5 * 8,      1 * 8 ),
        BS_BITFIELD( AviProtocolParameters_Msg,         "Downlink Attenuation",     ucDownlinkAttenuation,      6 * 8,      1 * 8 ),
        BS_BITFIELD( AviProtocolParameters_Msg,         "Uplink Attenuation",       ucUplinkAttenuation,        7 * 8,      1 * 8 ),
        BS_BITFIELD( AviProtocolParameters_Msg,         "Data Detect Value",        ucDataDetectValue,          8 * 8,      1 * 8 ),
        BS_BITFIELD( AviProtocolParameters_Msg,         "Seen Count",               uwSeenCount,                9 * 8,      2 * 8 ),
        BS_BITFIELD( AviProtocolParameters_Msg,         "Uniqueness Count",         uwUniquenessCount,         11 * 8,      2 * 8 ),
        BS_BITFIELD( AviProtocolParameters_Msg,         "Local Window Timeout",     uwLocalWindowTimeout,      13 * 8,      2 * 8 ),
        BS_BITFIELD( AviProtocolParameters_Msg,         "DownlinkSlot",             ucDownlinkSlot,            15 * 8,      1 * 8 ),
        BS_BITFIELD( AviProtocolParameters_Msg,         "Retry Count",              ucRetryCount,              16 * 8,      1 * 8 ),
        BS_BITFIELD( AviProtocolParameters_Msg,         "Neo Seen Count",           uwNeoSeenCount,            17 * 8,      2 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviProtocolParameters_Msg ) ;
}

/**************************************************************************************************
 *
 * AviDriverOptions_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviDriverOptions_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviDriverOptions_Msg, sizeof( AviDriverOptions_Msg ) )
        BS_BITFIELD( AviDriverOptions_Msg,              "TxId",                         uwTxId,                         0,      2 * 8 ),
        BS_BITFIELD( AviDriverOptions_Msg,              "Device ID",                    uwDeviceId,                 2 * 8,      2 * 8 ),
 
        BS_BITFIELD( AviDriverOptions_Msg,              "Log Activity",                 bLogActivity,               4 * 8,      1 * 8 ),

        BS_BITFIELD( AviDriverOptions_Msg,              "Log Reader Message Activity",  bLogReaderMessageActivity,  5 * 8,      1 * 8 ),
        BS_BITFIELD( AviDriverOptions_Msg,              "Log Reader Message Detail",    bLogReaderMessageDetail,    6 * 8,      1 * 8 ),
        BS_BITFIELD( AviDriverOptions_Msg,              "Log Reader Message Binary",    bLogReaderMessageBinary,    7 * 8,      1 * 8 ),

        BS_BITFIELD( AviDriverOptions_Msg,              "Log Client Message Activity",  bLogClientMessageActivity,  8 * 8,      1 * 8 ),
        BS_BITFIELD( AviDriverOptions_Msg,              "Log Client Message Detail",    bLogClientMessageDetail,    9 * 8,      1 * 8 ),
        BS_BITFIELD( AviDriverOptions_Msg,              "Log Client Message Binary",    bLogClientMessageBinary,   10 * 8,      1 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviDriverOptions_Msg ) ;
}

/**************************************************************************************************
 *
 * AviLightCurtain_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviLightCurtain_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviLightCurtain_Msg, sizeof( AviLightCurtain_Msg ) )
        BS_BITFIELD( AviLightCurtain_Msg,                "TxId",                 uwTxId,                         0,  2 * 8 ),
        BS_BITFIELD( AviLightCurtain_Msg,                "Device ID",            uwDeviceId,                 2 * 8,  2 * 8 ),
        
        BS_BITFIELD( AviLightCurtain_Msg,                "Hour",                 TimeStamp.ucHour,           4 * 8,      8 ),
        BS_BITFIELD( AviLightCurtain_Msg,                "Minute",               TimeStamp.ucMinute,         5 * 8,      8 ),
        BS_BITFIELD( AviLightCurtain_Msg,                "Second",               TimeStamp.ucSecond,         6 * 8,      8 ),
        BS_BITFIELD( AviLightCurtain_Msg,                "Hundredths",           TimeStamp.ucHundredths,     7 * 8,      8 ),
        BS_BITFIELD( AviLightCurtain_Msg,                "Month",                TimeStamp.ucMonth,          8 * 8,      8 ),
        BS_BITFIELD( AviLightCurtain_Msg,                "Day",                  TimeStamp.ucDay,            9 * 8,      8 ),
        BS_BITFIELD( AviLightCurtain_Msg,                "Year",                 TimeStamp.ucYear,          10 * 8,      8 ),
        
        BS_BITFIELD( AviLightCurtain_Msg,                "Event",                ucEvent,                   11 * 8,      8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviLightCurtain_Msg ) ;
}

/**************************************************************************************************
 *
 * AviTdp_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviTdp_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviTdp_Msg, sizeof( AviTdp_Msg ) )
        BS_BITFIELD( AviTdp_Msg,                        "TxId",                 uwTxId,                         0,      2 * 8 ),
        BS_BITFIELD( AviTdp_Msg,                        "Device ID",            uwDeviceId,                 2 * 8,      2 * 8 ),
        BS_BITFIELD( AviTdp_Msg,                        "Data Length",          uwDataLength,               4 * 8,      2 * 8 ),
        BS_BITFIELD( AviCommandFailureReport_Msg,       "Message Body",         ucMessageBody,              6 * 8,    128 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviTdp_Msg ) ;
}


/**************************************************************************************************
 *
 * AviCommandFailureReport_Msg
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAviCommandFailureReport_Msg( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAviCommandFailureReport_Msg, sizeof( AviCommandFailureReport_Msg ) )
        BS_BITFIELD( AviCommandFailureReport_Msg,       "TxId",                 uwTxId,                         0,      2 * 8 ),
        BS_BITFIELD( AviCommandFailureReport_Msg,       "Device ID",            uwDeviceId,                 2 * 8,      2 * 8 ),
        BS_BITFIELD( AviCommandFailureReport_Msg,       "Failure Reason",       uwFailureReason,            4 * 8,      2 * 8 ),
        BS_BITFIELD( AviCommandFailureReport_Msg,       "Failed TxId",          uwFailedTxId,               6 * 8,      2 * 8 ),
        BS_BITFIELD( AviCommandFailureReport_Msg,       "Message Byte Count",   uwMessageByteCount,         8 * 8,      2 * 8 ),
        BS_BITFIELD( AviCommandFailureReport_Msg,       "Message Body",         ucMessageBody,             10 * 8,    100 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAviCommandFailureReport_Msg ) ;
}


BS_BITSTREAM_INFO *
pClientCommandPayloadDefinition(
    CommandInterface    *pCI,
    UWORD               uwTxId
) {
    typedef struct {
        UWORD                       uwTxId ;
        GetBitStreamDescriptorFunc  pGetDescriptorFunc ;
    } TxIdMappingTable ;

    static TxIdMappingTable XlationTable[] = {
        { AVI_SET_TIME_AND_DATE,                                pAviTimeAndDate_Msg },
        { AVI_MODE_REQUEST,                                     pAviModeRequest_Msg },
        { AVI_ALLEGRO_WRITE_PAGE_10_W_GEN_ACK,                  pAviAllegroWritePage10wGenAck_Msg },
        { AVI_SET_SEGO_WRITE_DATA,                              pAviSetSeGoWriteData_Msg },
        { AVI_SET_IAG_WRITE_DATA,                               pAviSetIagWriteData_Msg },
        { AVI_REQUEST_BUFFERED_TRANSACTION,                     pAviBufferedTransactionRequest_Msg },
        { AVI_SET_RF_PARAMETERS,                                pAviRfParameters_Msg },
        { AVI_SET_PROTOCOL_PARAMETERS,                          pAviProtocolParameters_Msg },
        { AVI_GET_PROTOCOL_PARAMETERS,                          pAviProtocolParameters_Msg },
        { AVI_SET_DRIVER_OPTIONS,                               pAviDriverOptions_Msg },
        { AVI_TDP_COMMAND,                                      pAviTdp_Msg },
        { 0,                                                    NULL }
    } ;

    TxIdMappingTable *p = XlationTable ;
    pCI = pCI ;
    while ( p->uwTxId != 0 ) {
        if ( p->uwTxId == uwTxId ) {
            break ;
        }
        p++ ;
    }
    if ( p->pGetDescriptorFunc != NULL ) {
        return( p->pGetDescriptorFunc() ) ;
    }
    return( NULL ) ;    
}

void 
vSendClientByteString(
    CommandInterface    *pCI,
    ByteString          *pbsMsg
) {
    if ( pCI->bLogClientMessageBinary ) {
        CS_LPRINTF( "Sending %ld bytes to Client:\n", ulBsLength( pbsMsg ) ) ;
        vBsAnnotate( pbsMsg ) ;
    }
    vSendClientBytes( pCI->pvHostContext, pucBsGetByteArray( pbsMsg ), (UCHAR) ulBsLength( pbsMsg ) ) ;
    pCI->ulClientMessagesSent ++ ;
    //
    // Also send a copy of the client message to any listening consoles
    //
    vMonitorClientMessage( pCI, FALSE, pbsMsg ) ;
}

void 
vSendClientData(
    CommandInterface    *pCI,
    void                *pvData,
    UWORD               uwLength
) {
    ByteString bsTemp ;
    vBsAttachToByteArray( &bsTemp, (UCHAR*)pvData, (UCHAR) uwLength, (UCHAR) uwLength ) ;
    vSendClientByteString( pCI, &bsTemp ) ; 
}

void
vSendClientMessage(
    CommandInterface    *pCI,
    UWORD               uwTxId,
    void                *pvData,
    size_t              stLength,
    BS_BITSTREAM_INFO   *pBitStreamInfo
) {
    if ( pCI->bLogClientMessageActivity ) {
        CS_LPRINTF( "Sending %s Client message.\n", sClientResponse( pCI->pMemory, uwTxId ) ) ;
        if ( pCI->bLogClientMessageDetail ) {
            if ( pBitStreamInfo != NULL ) {
                vDisplayStructure( pBitStreamInfo, pvData ) ;
            }
        }
    }
    vSendClientData( pCI, pvData, (UWORD) stLength ) ;
}

void
vReportShortStatusToClient(
    CommandInterface        *pCI
) {
    AviDeviceStatus_Msg Msg ;
    Msg.uwTxId = AVI_DEVICE_STATUS ;
    Msg.Time = ulGetCurrentTime() ;
    Msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    Msg.ucStatus = pCI->ucReportedStatus ;
    Msg.ucState = pCI->ucReportedState ;    
    Msg.ucReason = pCI->ucReportedReason ;
    vSendClientMessage( pCI, Msg.uwTxId, &Msg, sizeof Msg, pAviDeviceStatus_Msg() ) ;
}

void
vReportStatusToClient(
    CommandInterface        *pCI
) {
    vReportShortStatusToClient( pCI ) ;
}

void
vReportDiagnosticStatusToClient(
    CommandInterface        *pCI,
    UCHAR                   *pucReaderStatus
) {
    AviDetailedDeviceStatus_Msg msg ;
    msg.uwTxId = AVI_DETAILED_DEVICE_STATUS ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    msg.Time = ulGetCurrentTime() ;
    memcpy( msg.ucReaderStatus, pucReaderStatus, sizeof msg.ucReaderStatus ) ;
    vSendClientMessage( pCI, AVI_DETAILED_DEVICE_STATUS, &msg, sizeof msg, pAviDetailedDeviceStatus_Msg() ) ;
}

void
vReportTimeToClient(
    CommandInterface        *pCI,
    TimeAndDate             *pReaderTime
) {
    AviTimeAndDate_Msg ClientResponse ;
    
    ClientResponse.uwTxId  = AVI_TIME_AND_DATE ;
    ClientResponse.uwDeviceId = pCI->pCfg->uwDeviceId ;
    ClientResponse.Time = *pReaderTime ;
    vSendClientMessage( pCI, ClientResponse.uwTxId, &ClientResponse, sizeof ClientResponse, pAviTimeAndDate_Msg() ) ;
}

void
vReportModeToClient(
    CommandInterface        *pCI,
    UWORD                   uwMode,
    UWORD                   uwTxId
) {
    AviModeReport_Msg msg ;
    
    if ( ( !pCI->pCfg->bReportModeChanges ) && ( uwTxId == AVI_MODE_CHANGED ) ) {
        return ;
    }
    msg.uwTxId = uwTxId ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    msg.uwMode = uwMode ;
    vSendClientMessage( pCI, AVI_MODE_CHANGED, &msg, sizeof msg, pAviModeChanged_Msg() ) ;
}

void 
vUpdateDeviceStatus(
    CommandInterface        *pCI,
    UCHAR                   ucNewStatus,
    UCHAR                   ucNewState,
    UCHAR                   ucNewReason
) {
    if ( ( ucNewStatus != pCI->ucReportedStatus ) ||
         ( ucNewState != pCI->ucReportedState ) ||
         ( ucNewReason != pCI->ucReportedReason ) ) {
        pCI->ucReportedStatus = ucNewStatus ;
        pCI->ucReportedState = ucNewState ;
        pCI->ucReportedReason = ucNewReason ;
        pCI->ulTimeOfLastChange = ulGetCurrentTime() ;
        vReportStatusToClient( pCI ) ;
    }
}

void
vSendSetSeGoWriteDataCommand(
    CommandInterface        *pCI,
    AviSetSeGoWriteData_Msg *p
) {
    if ( pCI->bLogMPI6000MessageActivity ) {
        CS_LPRINTF( "Queueing %s command.\n", sCommandCode( pCI, CGI_ModeCommand, MCC_SetSeGoWriteData ) ) ;
    }

    vBsClear( pCI->pbsCommandBuilder ) ;
    vBsAppendByte( pCI->pbsCommandBuilder, 0x93 ) ;                                     /* Command Code */
    vBsAppendByte( pCI->pbsCommandBuilder, p->ucAddress ) ;                             /* Address */
    vBsAppendByte( pCI->pbsCommandBuilder, p->ucByteData ) ;                            /* Byte Data */
    vBsAppendByte( pCI->pbsCommandBuilder, p->ucStartingAddress ) ;                     /* Starting Address */
    vBsAppendBytes( pCI->pbsCommandBuilder, p->ucPageData, 8 ) ;                        /* Page Data */

    if ( pCI->bLogMPI6000MessageDetail ) {
        CS_LPRINTF( "  Queued reader message detail:\n" ) ;
        vDisplayBitStream( pSetSeGoWriteDataCommand(), pCI->pbsCommandBuilder ) ;
    }

    vQueueCommandRequest( pCI, CGI_ModeCommand, MCC_SetSeGoWriteData, pCI->pbsCommandBuilder ) ;
}

void
vSendClientCommandFailureReport(
    CommandInterface    *pCI,
    UWORD               uwReason,
    UWORD               uwTxId,
    ByteString          *pbsMsg
) {
    AviCommandFailureReport_Msg msg ;
    memset( &msg, 0, sizeof msg ) ;
    msg.uwTxId = AVI_COMMAND_FAILURE_REPORT ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    msg.uwFailureReason = uwReason ;
    msg.uwFailedTxId = uwTxId ;
    if ( pbsMsg != NULL ) {
        msg.uwMessageByteCount = (UWORD) ulBsLength( pbsMsg ) ;
        vBsGetBytes( pbsMsg, min( sizeof msg.ucMessageBody, ulBsLength( pbsMsg ) ), &msg.ucMessageBody[0] ) ;
    }
    vSendClientMessage( pCI,  msg.uwTxId, &msg, sizeof msg, pAviCommandFailureReport_Msg() ) ;
}

BOOLEAN
bReaderCommunicating(
    CommandInterface    *pCI
) {
    return( bGetFaultState( pCI->pDeviceCommunications ) ) ;
}


BOOLEAN
bReaderReady(
    CommandInterface    *pCI,
    UWORD               uwTxId,
    ByteString          *pbsMsg
) {
    if ( bReaderCommunicating( pCI ) && !pCI->bFirmwareDownloadInProgress ) {
        return( TRUE ) ;
    }
    if ( pCI->pCfg->bReportClientCommandErrors ) {
        vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_READER_NOT_READY, uwTxId, pbsMsg ) ;
    }
    if ( !pCI->pCfg->bSuppressErrorLogging ) {
        CS_LPRINTF( "%s client command ignored because the reader is not ready.\n", 
            sClientCommand( pCI->pMemory, uwTxId ) ) ;
    }
    return( FALSE ) ;
}


BOOLEAN
bReaderReadyForClientCommands(
    CommandInterface    *pCI,
    UWORD               uwTxId,
    ByteString          *pbsMsg
) {
    if ( bReaderCommunicating( pCI ) && !pCI->bFirmwareDownloadInProgress ) {    
        return( TRUE ) ;
    }
    if ( pCI->pCfg->bReportClientCommandErrors ) {
        vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_READER_NOT_READY, uwTxId, pbsMsg ) ;
    }
    if ( !pCI->pCfg->bSuppressErrorLogging ) {
        CS_LPRINTF( "%s client command ignored because the reader is not ready.\n", 
            sClientCommand( pCI->pMemory, uwTxId ) ) ;
    }
    return( FALSE ) ;
}

BOOLEAN
bReaderReading(
    CommandInterface    *pCI,
    UWORD               uwTxId,
    ByteString          *pbsMsg
) {
    if ( pCI->eOpState == OpState_Reading ) {
        return( TRUE ) ;
    }
    if ( pCI->pCfg->bReportClientCommandErrors ) {
        vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_READER_NOT_READY, uwTxId, pbsMsg ) ;
    }
    if ( !pCI->pCfg->bSuppressErrorLogging ) {
        CS_LPRINTF( "%s client command ignored because the reader is not reading.\n", 
            sClientCommand( pCI->pMemory, uwTxId ) ) ;
    }
    return( FALSE ) ;
}


BOOLEAN
bConfiguredOption(
    CommandInterface    *pCI,
    BOOLEAN             bConfigured,
    UWORD               uwTxId,
    ByteString          *pbsMsg
) {
    if ( bConfigured ) {
        return( TRUE ) ;
    }
    if ( pCI->pCfg->bReportClientCommandErrors ) {
        vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_FEATURE_NOT_SUPPORTED, uwTxId, pbsMsg ) ;
    }    
    if ( !pCI->pCfg->bSuppressErrorLogging ) {
        CS_LPRINTF( "%s client command ignored because it is not supported by the configuration.\n", 
            sClientCommand( pCI->pMemory, uwTxId ) ) ;
    }
    return( FALSE ) ;
}

BOOLEAN
bSupportedProtocol(
    CommandInterface    *pCI,
    TransponderProtocol eProtocol,
    UWORD               uwTxId,
    ByteString          *pbsMsg
) {
    BOOLEAN bSupported = FALSE ;
    switch ( eProtocol ) {
        case Allegro_Protocol : {
            bSupported = pCI->pCfg->bReaderSupportsAllegro ;
            break ;
        }
        case SeGo_Protocol : {
            bSupported = pCI->pCfg->bReaderSupportsSeGo ;
            break ;
        }
        case Iag_Protocol : {
            bSupported = pCI->pCfg->bReaderSupportsIag ;
            break ;
        }
        case Cvisn_Protocol : {
            bSupported = pCI->pCfg->bReaderSupportsCvisn ;
            break ;
        }
        case Title21_Protocol : {
            bSupported = pCI->pCfg->bReaderSupportsTitle21 ;
            break ;
        }
        case Ata_Protocol : {
            bSupported = pCI->pCfg->bReaderSupportsAta ;
        }
        default : {
            break ;
        }
    }
    if ( bSupported ) {
        return( TRUE ) ;
    }
    if ( pCI->pCfg->bReportClientCommandErrors ) {
        vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_PROTOCOL_NOT_SUPPORTED, uwTxId, pbsMsg ) ;
    }    
    if ( !pCI->pCfg->bSuppressErrorLogging ) {
        CS_LPRINTF( "%s client command ignored because the specified protocol is not supported.\n", 
            sClientCommand( pCI->pMemory, uwTxId ) ) ;
    }
    return( FALSE ) ;
}

void
vReaderConfigurationChangeRequested(
    CommandInterface    *pCI
) {
    pCI->bConfigurationChangesPending = TRUE ;
    /*
     * Clear any pending configuration faults
     */
    if ( !bGetFaultState( pCI->pReaderConfigurationFault ) ) {
        vClearFault( pCI->pReaderConfigurationFault ) ;
    }        
}

BOOLEAN
bReaderSupportsBuffering(
    CommandInterface    *pCI,
    UWORD               uwTxId,
    ByteString          *pbsMsg
) {
    if ( pCI->pCfg->bReaderSupportsBuffering ) {
        return( TRUE ) ;
    }
    if ( pCI->pCfg->bReportClientCommandErrors ) {
        vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_FEATURE_NOT_SUPPORTED, uwTxId, pbsMsg ) ;
    }    
    if ( !pCI->pCfg->bSuppressErrorLogging ) {
        CS_LPRINTF( "%s client command ignored because reader does not support buffering.\n", 
            sClientCommand( pCI->pMemory, uwTxId ) ) ;
    }
    return( FALSE ) ;
}

void
vProcessClientBytes(
    void                *pvCI,
    CHAR                *pcMsg,
    ULONGWORD           ulMsgLength
) {
    ByteString bsMessage ;
    CommandInterface    *pCI = pvCI ;
    vBsAttachToByteArray( &bsMessage, (UCHAR*)pcMsg, (UCHAR) ulMsgLength, (UCHAR) ulMsgLength ) ;
    if ( pCI->pCfg->bClientInterfaceEnabled ) {
        vProcessClientMessage( pvCI, &bsMessage ) ;
    }
}


void
vProcessClientMessage(
    void                *pvCI,
    ByteString          *pbsMsg
) {
    CommandInterface    *pCI = pvCI ;
    UWORD               uwTxId ;
    void                *pvMsg = pucBsGetByteArray( pbsMsg ) ;
    
    pCI->ulClientMessagesReceived ++ ;
    vMonitorClientMessage( pCI, TRUE, pbsMsg ) ;

    vBsReset( pbsMsg ) ;
    uwTxId = uwBsGetNextInt16( pbsMsg ) ;

    if ( pCI->bLogClientMessageActivity ) {
        CS_LPRINTF( "Received %s client command.\n", sClientCommand( pCI->pMemory, uwTxId ) ) ;
        if ( pCI->bLogClientMessageDetail ) {
            BS_BITSTREAM_INFO *pDescriptor = pClientCommandPayloadDefinition( pCI, uwTxId ) ;
            if ( pDescriptor != NULL ) {
                vDisplayStructure( pDescriptor, pvMsg ) ;
            }
        }
    }
    if ( pCI->bLogClientMessageBinary ) {
        CS_LPRINTF( "Received %lu bytes from Client:\n", ulBsLength( pbsMsg ) ) ;
        vBsAnnotate( pbsMsg ) ;
    }
    
    vBsReset( pbsMsg ) ;    
    switch ( uwTxId ) {
        case AVI_SYNCHRONIZE_READER_TIME : {
            if ( bReaderReady( pCI, uwTxId, pbsMsg ) ) {
                vSetReaderToCurrentSystemTime( pCI ) ;
            }
            break ;
        }
        case AVI_SET_TIME_AND_DATE : {
            if ( bReaderReady( pCI, uwTxId, pbsMsg ) ) {
                AviTimeAndDate_Msg *pTimeSetCmd = (AviTimeAndDate_Msg*) pvMsg ;
                vSendSetTimeCommand( pCI, &pTimeSetCmd->Time ) ;
            }
            break ;
        }
        case AVI_DIAGNOSTIC : {
            vReportStatusToClient( pCI ) ;
            break ;
        }
        case AVI_DETAILED_DIAGNOSTIC : {
            if ( bReaderReady( pCI, uwTxId, pbsMsg ) ) {
                if ( bConfiguredOption( pCI, pCI->pCfg->bReaderSupportsDiagnostics, uwTxId, pbsMsg ) ) {
                    vRequestDiagnosticStatus( pCI ) ;
                    /* 
                     * It is assumed that the driver is configured to report
                     * reader status to the client and will do so when the 
                     * diagnostic status report arrives from the reader.
                     */
                }
            }
            break ;
        }
        case AVI_COMM_CHECK_REQUEST : {
            AviTimeAndDate_Msg msg ;
            memset( &msg, 0, sizeof msg ) ;
            msg.uwTxId = AVI_COMM_CHECK_RESPONSE ;
            msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
            vSetTimeStamp( &msg.Time ) ;
            vSendClientMessage( pCI, AVI_COMM_CHECK_RESPONSE, &msg, sizeof msg, pAviTimeAndDate_Msg() ) ;
            break ;
        }
        case AVI_MODE_REQUEST : {
            AviModeRequest_Msg *pMsg = (AviModeRequest_Msg*) pvMsg ;             
            if ( bValidMode( pCI, pMsg->uwRequestedMode ) ) {
                if ( ( ( !bGetFaultState( pCI->pSource1FrequencyConfigFault ) ) ||
                       ( !bGetFaultState( pCI->pSource2FrequencyConfigFault ) ) ) &&
                     ( pMsg->uwRequestedMode != 0 ) ) { 
                    /*
                     * Up or Downlink frequencies have not been specified.
                     *
                     * Do not allow the reader to operate.
                     */
                    vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_CONFIGURATION_INCOMPLETE,  uwTxId, pbsMsg ) ;
                }
                else {
                    vRequestMode( pCI, pMsg->uwRequestedMode ) ;
                }
            }
            else {
                vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_PARAMETER_OUT_OF_RANGE, uwTxId, pbsMsg ) ;
            }
            break ; 
        }
        case AVI_ALLEGRO_WRITE_PAGE_10_W_GEN_ACK : {
            if ( bSupportedProtocol( pCI, Allegro_Protocol, uwTxId, pbsMsg ) ) {
                /*
                 * Save the Allegro write data settings in case the reader needs to be
                 * re-initialized.  This is used mostly for E5 (GenAck-Only) configurations.
                 */
                memcpy( &pCI->AllegroWriteDataMsg, pvMsg, sizeof pCI->AllegroWriteDataMsg ) ;
                /*
                 * Forward the new settings to the reader if it is communicating.
                 *
                 * It is not a client error if the reader is not ready.
                 */
                if ( bReaderCommunicating( pCI ) ) {
                    vSendAllegroWritePage10wGenAckCommand( pCI, &pCI->AllegroWriteDataMsg ) ;
                }
            }
            break ;
        }
        case AVI_SET_SEGO_WRITE_DATA : {
            if ( bSupportedProtocol( pCI, SeGo_Protocol, uwTxId, pbsMsg ) ) {
                /*
                 * Save the client specified SeGo write data in case it is necessary
                 * to reinitialize the reader.
                 */
                memcpy( &pCI->SeGoWriteDataMsg, pvMsg, sizeof pCI->SeGoWriteDataMsg ) ;
                /*
                 * Forward the SeGo Write data if the reader is communicating.
                 *
                 * It is not a client error if the reader is not communicating.
                 */
                if ( bReaderCommunicating( pCI ) ) {
                    vSendSetSeGoWriteDataCommand( pCI, &pCI->SeGoWriteDataMsg ) ;
                }
            }
            break ;
        }
        case AVI_SET_IAG_WRITE_DATA : {
            if ( bSupportedProtocol( pCI, Iag_Protocol, uwTxId, pbsMsg ) ) {
                AviSetIagWriteData_Msg *p = (AviSetIagWriteData_Msg*) pvMsg ;
                /*
                 * Save the client-specified write data for later reinitializations.
                 */
                pCI->pCfg->ucIagAgencyId = p->ucAgencyId ;
                pCI->pCfg->ucIagPlazaId = p->ucPlazaId ;
                pCI->pCfg->ucIagLaneId = p->ucLaneId ;
                /*
                 * Forward the write data to the reader if it is communicating.
                 *
                 * It is not a client error if the reader is not communicating.
                 */
                if ( bReaderCommunicating( pCI ) ) {
                    vSendIagWriteDataCommand( pCI, pCI->pCfg->ucIagAgencyId, pCI->pCfg->ucIagPlazaId, pCI->pCfg->ucIagLaneId ) ;
                }
            }
            break ;
        }
        case AVI_TRIGGER_ALLEGRO_CHECKTAG : {
            if ( bReaderReading( pCI, uwTxId, pbsMsg ) ) {
                if ( bConfiguredOption( pCI, pCI->pCfg->bAllowCheckTagRequests, uwTxId, pbsMsg ) ) {
                    if ( bSupportedProtocol( pCI, Allegro_Protocol, uwTxId, pbsMsg ) ) {
                        vSendRunCheckTagCommand( pCI, Allegro_Protocol ) ;
                    }
                }
            }
            break ;
        }
        case AVI_TRIGGER_SEGO_CHECKTAG : {
            if ( bReaderReading( pCI, uwTxId, pbsMsg ) ) {
                if ( bConfiguredOption( pCI, pCI->pCfg->bAllowCheckTagRequests, uwTxId, pbsMsg ) ) {
                    if ( bSupportedProtocol( pCI, SeGo_Protocol, uwTxId, pbsMsg ) ) {
                        vSendRunCheckTagCommand( pCI, SeGo_Protocol ) ;
                    }
                }
            }
            break ;
        }
        case AVI_TRIGGER_TITLE21_CHECKTAG : {
            if ( bReaderReading( pCI, uwTxId, pbsMsg ) ) {
                if ( bConfiguredOption( pCI, pCI->pCfg->bAllowCheckTagRequests, uwTxId, pbsMsg ) ) {
                    if ( bSupportedProtocol( pCI, Title21_Protocol, uwTxId, pbsMsg ) ) {
                        vSendRunCheckTagCommand( pCI, Title21_Protocol ) ;
                    }
                }
            }
            break ;
        }
        case AVI_TRIGGER_ATA_CHECKTAG : {
            if ( bReaderReading( pCI, uwTxId, pbsMsg ) ) {
                if ( bConfiguredOption( pCI, pCI->pCfg->bAllowCheckTagRequests, uwTxId, pbsMsg ) ) {
                    if ( bSupportedProtocol( pCI, Ata_Protocol, uwTxId, pbsMsg ) ) {
                        vSendRunCheckTagCommand( pCI, Ata_Protocol ) ;
                    }
                }
            }
            break ;
        }
        case AVI_RESET_READER : {
            if ( bConfiguredOption( pCI, pCI->pCfg->bHonorReaderResetRequests, uwTxId, pbsMsg ) ) {
                vDeclareOperationalEvent( pCI, OpEvent_Reset ) ;
            }
            break ;
        }
        case AVI_REQUEST_BUFFERED_TRANSACTIONS_REPORT : {
            if ( bReaderCommunicating( pCI ) ) {
                if ( bReaderSupportsBuffering( pCI, uwTxId, pbsMsg ) ) {
                    vReportBufferedTransactionCountToClient( pCI ) ;
                }
            }
            else {
                if ( pCI->bLogActivity ) {
                    CS_LPRINTF( "Buffered Transaction Report suppressed because reader communication has not been established.\n" ) ;
                }
            }
            break ;
        }
        case AVI_REQUEST_BUFFERED_TRANSACTION : {
            if ( bReaderSupportsBuffering( pCI, uwTxId, pbsMsg ) ) {
                if ( bReaderReadyForClientCommands( pCI, uwTxId, pbsMsg ) ) {
                    AviBufferedTransactionRequest_Msg *pMsg = (AviBufferedTransactionRequest_Msg*) pvMsg ;
                    if ( ( pMsg->ulTransactionNumber > 0 ) && 
                         ( pMsg->ulTransactionNumber <= pCI->ulBufferedTransactions ) ) {
                        vRequestBufferedTagTransaction( pCI, pMsg->ulTransactionNumber ) ;
                    }
                    else {
                        /*
                         * Transactions are numbered from 1.   Send error message.
                         */
                        vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_PARAMETER_OUT_OF_RANGE, uwTxId, pbsMsg ) ;
                    }
                }
            }
            break ;
        }
        case AVI_DELETE_BUFFERED_TRANSACTIONS : {
            if ( bReaderSupportsBuffering( pCI, uwTxId, pbsMsg ) ) {
                if ( bReaderReadyForClientCommands( pCI, uwTxId, pbsMsg ) ) {
                    vPurgeBufferedTransactions( pCI ) ;
                }
            }
            break ;
        }
        case AVI_REQUEST_TRANSACTION_BUFFERING : {
            if ( bReaderSupportsBuffering( pCI, uwTxId, pbsMsg ) ) {
                pCI->ucRequestedBufferedTransactionMode = 1 ;
                if ( bReaderCommunicating( pCI ) ) {
                    vSendSetBufferedTagTransactionMode( pCI, pCI->ucRequestedBufferedTransactionMode ) ;
                }
            }
            break ;
        }
        case AVI_REQUEST_REALTIME_TRANSACTIONS : {
            /*
             * This command can be executed whether or not the reader is ready.
             */
            pCI->ucRequestedBufferedTransactionMode = 0 ;
            if ( bReaderCommunicating( pCI ) ) {
                /*
                 * ...and whether or not the reader supports buffering.
                 */
                if ( pCI->pCfg->bReaderSupportsBuffering ) {
                    vSendSetBufferedTagTransactionMode( pCI, pCI->ucRequestedBufferedTransactionMode ) ;
                }
            }
            break ;
        }
        case AVI_ENABLE_BUFFERING_ON_COMM_FAILURE : {
            pCI->bEnableBufferingOnCommFailure = TRUE ;
            if ( bReaderCommunicating( pCI ) ) {
                if ( pCI->pCfg->bReaderSupportsBuffering ) {
                    vSendSetSwitchBufferedTransactionModeEnableCommand( pCI, pCI->bEnableBufferingOnCommFailure ) ;
                }
            } 
            break ;
        }
        case AVI_DISABLE_BUFFERING_ON_COMM_FAILURE : {
            pCI->bEnableBufferingOnCommFailure = FALSE ;
            if ( bReaderCommunicating( pCI ) ) {
                if ( pCI->pCfg->bReaderSupportsBuffering ) {
                    vSendSetSwitchBufferedTransactionModeEnableCommand( pCI, pCI->bEnableBufferingOnCommFailure ) ;
                }
            } 
            break ;
        }
        case AVI_REQUEST_FIRMWARE_VERSION_REPORT : {
            if ( bReaderReady( pCI, uwTxId, pbsMsg ) ) {
                AviFirmwareVersionReport_Msg msg ;
                memset( &msg, 0, sizeof msg ) ;
                msg.uwTxId = AVI_FIRMWARE_VERSION_REPORT ;
                msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
                msg.ulCpuBootFirmwareVersion = pCI->ulDigBrdCpuBootFirmwareVersion ;
                msg.ulCpuApplicationFirmwareVersion = pCI->ulDigBrdApplicationFirmwareVersion ;
                msg.ulFPGA1FirmwareVersion = pCI->ulDigBrdFPGA1FirmwareVersion ;
                msg.ulFPGA2FirmwareVersion = pCI->ulDaughterBrdFPGA2FirmwareVersion ;
                msg.ulRfTransceiverFPGAFirmwareVersion = pCI->ulRfTransceiverFPGAFirmwareVersion ;
                memcpy( msg.cSerialNumber, pCI->cReaderSerialNumber, sizeof msg.cSerialNumber ) ;
                memcpy( msg.cVendorName, pCI->cVendorName, sizeof msg.cVendorName ) ;
                memcpy( msg.cVersionNumber, pCI->cVersionNumber, sizeof msg.cVersionNumber ) ;
                memcpy( msg.cPartNumber, pCI->cPartNumber, sizeof msg.cPartNumber ) ;
                memcpy( msg.cSerialNumber2, pCI->cReaderSerialNumber2, sizeof msg.cSerialNumber2 ) ;
                memcpy( msg.cDriverVersion, pCI->cDriverVersion, sizeof msg.cDriverVersion ) ;
                vSendClientMessage( pCI, AVI_FIRMWARE_VERSION_REPORT, &msg, sizeof msg, pAviFirmwareVersionReport_Msg() ) ;
            }
            break ;
        }
        case AVI_REQUEST_MODE_REPORT : {
            vReportModeToClient( pCI, pCI->uwCurrentMode, AVI_MODE_REPORT ) ;
            break ;
        }
        case AVI_SET_RF_PARAMETERS : {
            BOOLEAN bConfigurationChangesPending = FALSE ;
            AviRfParameters_Msg *pMsg = (AviRfParameters_Msg*) pvMsg ;
            UCHAR ucNewSource1ACounter = 0 ;
            UCHAR ucNewSource1BCounter = 0 ;
            UCHAR ucNewSource2ACounter = 0 ;
            UCHAR ucNewSource2BCounter = 0 ;
            BOOLEAN bFrequency1Changed = FALSE ;
            BOOLEAN bFrequency2Changed = FALSE ;
            UWORD uwNewSource1FrequencyControl = 0 ;
            UWORD uwNewSource2FrequencyControl = 0 ;

            pMsg->cDownlinkFrequency[ FREQUENCY_STRING_LENGTH - 1 ] = 0 ;
            pMsg->cUplinkFrequency[ FREQUENCY_STRING_LENGTH - 1 ] = 0 ;

            if ( bSetFrequencyInMHz( pCI ) ) {
                if ( !bConvertFrequencyToFrequencyControl( pCI, pMsg->cDownlinkFrequency,
                    &uwNewSource1FrequencyControl ) ) {
                    vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_FREQUENCY_NOT_SUPPORTED, uwTxId, pbsMsg ) ;
                    break ;
                }
                if ( uwNewSource1FrequencyControl != pCI->uwSource1FrequencyControl ) {
                    bFrequency1Changed = TRUE ;
                }

                if ( !bConvertFrequencyToFrequencyControl( pCI, pMsg->cUplinkFrequency,
                    &uwNewSource2FrequencyControl ) ) {
                    vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_FREQUENCY_NOT_SUPPORTED, uwTxId, pbsMsg ) ;
                    break ;
                }
                if ( uwNewSource2FrequencyControl != pCI->uwSource2FrequencyControl ) {
                    bFrequency2Changed = TRUE ;
                }                
            }
            else {
                if ( !bConvertFrequencyToABCounters( pCI, pMsg->cDownlinkFrequency, 
                        &ucNewSource1ACounter, &ucNewSource1BCounter ) ) {
                    vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_FREQUENCY_NOT_SUPPORTED, uwTxId, pbsMsg ) ;
                    break ;
                }
                if ( ( ucNewSource1ACounter != pCI->pCfg->ucSource1ACounter ) ||
                     ( ucNewSource1BCounter != pCI->pCfg->ucSource1BCounter ) ) {
                    bFrequency1Changed = TRUE ;
                }

                if ( !bConvertFrequencyToABCounters( pCI, pMsg->cUplinkFrequency,
                        &ucNewSource2ACounter, &ucNewSource2BCounter ) ) {
                    vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_FREQUENCY_NOT_SUPPORTED, uwTxId, pbsMsg ) ;
                    break ;
                }
                if ( ( ucNewSource2ACounter != pCI->pCfg->ucSource2ACounter ) ||
                     ( ucNewSource2BCounter != pCI->pCfg->ucSource2BCounter ) ) {
                    bFrequency2Changed = TRUE ;
                }
            }            
            if ( bFrequency1Changed ) {
                if ( bSetFrequencyInMHz( pCI ) ) {
                    pCI->uwSource1FrequencyControl = uwNewSource1FrequencyControl ;
                }
                else {
                    pCI->pCfg->ucSource1ACounter = ucNewSource1ACounter ;
                    pCI->pCfg->ucSource1BCounter = ucNewSource1BCounter ;
                }
                
                if ( !bGetFaultState( pCI->pSource1FrequencyConfigFault ) ) {
                    vClearFault( pCI->pSource1FrequencyConfigFault ) ;
                }
                bConfigurationChangesPending = TRUE ;
            }
            
            if ( bFrequency2Changed ) {
                if ( bSetFrequencyInMHz( pCI ) ) {
                    pCI->uwSource2FrequencyControl = uwNewSource2FrequencyControl ;
                }
                else {
                    pCI->pCfg->ucSource2ACounter = ucNewSource2ACounter ;
                    pCI->pCfg->ucSource2BCounter = ucNewSource2BCounter ;                    
                }
                if ( !bGetFaultState( pCI->pSource2FrequencyConfigFault ) ) {
                    vClearFault( pCI->pSource2FrequencyConfigFault ) ;
                }
                bConfigurationChangesPending = TRUE ;
            }
            
            if ( pCI->pCfg->ucLineLoss != pMsg->ucLineLoss ) {
                pCI->pCfg->ucLineLoss = pMsg->ucLineLoss ;
                bConfigurationChangesPending = TRUE ;
            }
            
            if ( pCI->pCfg->ucTdmMasterEnable != pMsg->bTdmMasterEnable ) {
                pCI->pCfg->ucTdmMasterEnable = pMsg->bTdmMasterEnable ;
                bConfigurationChangesPending = TRUE ;
            }
            
            if ( pCI->pCfg->ucTdmSlaveEnable != pMsg->bTdmSlaveEnable ) {
                pCI->pCfg->ucTdmSlaveEnable = pMsg->bTdmSlaveEnable ;
                bConfigurationChangesPending = TRUE ;
            }
            
            if ( pCI->pCfg->ucTdmGpsMasterEnable != pMsg->bTdmGpsMasterEnable ) {
                pCI->pCfg->ucTdmGpsMasterEnable = pMsg->bTdmGpsMasterEnable ;
                bConfigurationChangesPending = TRUE ;
            }

            if ( pCI->pCfg->ucTdmGpsSlaveEnable != pMsg->bTdmGpsSlaveEnable ) {
                pCI->pCfg->ucTdmGpsSlaveEnable = pMsg->bTdmGpsSlaveEnable ;
                bConfigurationChangesPending = TRUE ;
            }
            
            if ( pCI->pCfg->uwTdmSynchronizationPeriod != pMsg->uwTdmSynchronizationPeriod ) {
                pCI->pCfg->uwTdmSynchronizationPeriod = pMsg->uwTdmSynchronizationPeriod ;
                bConfigurationChangesPending = TRUE ;
            }

            if ( pCI->pCfg->uwTdmTransactionDuration != pMsg->uwTdmTransactionDuration ) {
                pCI->pCfg->uwTdmTransactionDuration = pMsg->uwTdmTransactionDuration ;
                bConfigurationChangesPending = TRUE ;
            }
            
            if ( pCI->pCfg->uwTdmTransactionDelay != pMsg->uwTdmTransactionDelay ) {
                pCI->pCfg->uwTdmTransactionDelay = pMsg->uwTdmTransactionDelay ;
                bConfigurationChangesPending = TRUE ;
            }
            
            if ( pCI->pCfg->ucTdmSlaveSelectCount != pMsg->ucTdmSlaveSelectCount ) {
                pCI->pCfg->ucTdmSlaveSelectCount = pMsg->ucTdmSlaveSelectCount ;
                bConfigurationChangesPending = TRUE ;
            }
            
            
            if ( bConfigurationChangesPending ) {
                vReaderConfigurationChangeRequested( pCI ) ;
            }
            break ;
        }
        case AVI_GET_RF_PARAMETERS : {
            AviRfParameters_Msg msg ;
            AviRfParameters_Msg *pMsg = &msg ;
            memset( &msg, 0, sizeof msg ) ;

            pMsg->uwTxId = AVI_GET_RF_PARAMETERS_RESPONSE ;
            pMsg->uwDeviceId = pCI->pCfg->uwDeviceId ;
            pMsg->bChangesPending = pCI->bConfigurationChangesPending ;

            if ( bSetFrequencyInMHz( pCI ) ) {
                strcpy( pMsg->cDownlinkFrequency,
                    sConvertFrequencyControlToFrequency( pCI, pCI->uwSource1FrequencyControl ) ) ;
                strcpy( pMsg->cUplinkFrequency,
                    sConvertFrequencyControlToFrequency( pCI, pCI->uwSource2FrequencyControl ) ) ;
            }
            else {
                strcpy( pMsg->cDownlinkFrequency, 
                    sConvertABCountersToFrequency( pCI, 
                        pCI->pCfg->ucSource1ACounter, pCI->pCfg->ucSource1BCounter ) ) ;
                strcpy( pMsg->cUplinkFrequency, 
                    sConvertABCountersToFrequency( pCI, 
                        pCI->pCfg->ucSource2ACounter, pCI->pCfg->ucSource2BCounter ) ) ;
            }
            
            pMsg->ucLineLoss = pCI->pCfg->ucLineLoss ;
            pMsg->bTdmMasterEnable = pCI->pCfg->ucTdmMasterEnable ;
            pMsg->bTdmSlaveEnable = pCI->pCfg->ucTdmSlaveEnable ;
            pMsg->bTdmGpsMasterEnable = pCI->pCfg->ucTdmGpsMasterEnable ;
            pMsg->bTdmGpsSlaveEnable = pCI->pCfg->ucTdmGpsSlaveEnable ;
            pMsg->uwTdmSynchronizationPeriod = pCI->pCfg->uwTdmSynchronizationPeriod ;
            pMsg->uwTdmTransactionDuration = pCI->pCfg->uwTdmTransactionDuration ;
            pMsg->uwTdmTransactionDelay = pCI->pCfg->uwTdmTransactionDelay ;
            pMsg->ucTdmSlaveSelectCount = pCI->pCfg->ucTdmSlaveSelectCount ;
            
            vSendClientMessage( pCI, AVI_GET_RF_PARAMETERS_RESPONSE, pMsg, sizeof *pMsg, pAviRfParameters_Msg() ) ;
            break ;
        }
        case AVI_GET_PROTOCOL_PARAMETERS : {
            AviProtocolParameters_Msg *pMsg = (AviProtocolParameters_Msg*) pvMsg ;
            pMsg->uwDeviceId = pCI->pCfg->uwDeviceId ;
            pMsg->bChangesPending = pCI->bConfigurationChangesPending ;
            switch ( pMsg->ucProtocol ) {
                case AVI_PROTOCOL_ALLEGRO : {
                    pMsg->uwTxId = AVI_GET_PROTOCOL_PARAMETERS_RESPONSE ;
                    pMsg->ucDownlinkAttenuation = pCI->pCfg->ucAllegroDownlinkAttenuation ;
                    pMsg->ucUplinkAttenuation = pCI->pCfg->ucAllegroUplinkAttenuation ;
                    pMsg->ucDataDetectValue = pCI->pCfg->ucAllegroDataDetectValue ;
                    pMsg->uwSeenCount = pCI->pCfg->uwAllegroSeenFrameCounter ;
                    pMsg->uwUniquenessCount = pCI->pCfg->uwAllegroUniquenessCounter ;
                    pMsg->uwLocalWindowTimeout = 0 ;
                    pMsg->ucDownlinkSlot = 0 ;
                    pMsg->ucRetryCount = pCI->pCfg->ucAllegroPage10RetryCount ;
                    vSendClientMessage( pCI, AVI_GET_PROTOCOL_PARAMETERS_RESPONSE, pMsg, sizeof *pMsg, pAviProtocolParameters_Msg() ) ;
                    break ;
                }
                case AVI_PROTOCOL_SEGO : {
                    pMsg->uwTxId = AVI_GET_PROTOCOL_PARAMETERS_RESPONSE ;
                    pMsg->ucDownlinkAttenuation = pCI->pCfg->ucSeGoDownlinkAttenuation ;
                    pMsg->ucUplinkAttenuation = pCI->pCfg->ucSeGoUplinkAttenuation ;
                    pMsg->ucDataDetectValue = pCI->pCfg->ucSeGoDataDetectValue ;
                    pMsg->uwSeenCount = pCI->pCfg->uwSeGoSeenFrameCounter ;
                    pMsg->uwNeoSeenCount = pCI->pCfg->uwNeoSeenFrameCounter ;
                    pMsg->uwUniquenessCount = pCI->pCfg->uwSeGoUniquenessCounter ;
                    pMsg->uwLocalWindowTimeout = 0 ;
                    pMsg->ucDownlinkSlot = 0 ;
                    pMsg->ucRetryCount = pCI->pCfg->ucSeGoPage10RetryCount ;
                    vSendClientMessage( pCI, AVI_GET_PROTOCOL_PARAMETERS_RESPONSE, pMsg, sizeof *pMsg, pAviProtocolParameters_Msg() ) ;
                    break ;
                }
                case AVI_PROTOCOL_CVISN : {
                    pMsg->uwTxId = AVI_GET_PROTOCOL_PARAMETERS_RESPONSE ;
                    pMsg->ucDownlinkAttenuation = pCI->pCfg->ucCvisnDownlinkAttenuation ;
                    pMsg->ucUplinkAttenuation = pCI->pCfg->ucCvisnUplinkAttenuation ;
                    pMsg->ucDataDetectValue = pCI->pCfg->ucCvisnDataDetectValue ;
                    pMsg->uwSeenCount = pCI->pCfg->uwCvisnSeenFrameCounter ;
                    pMsg->uwUniquenessCount = pCI->pCfg->uwCvisnUniquenessCounter ;
                    pMsg->uwLocalWindowTimeout = 0 ;
                    pMsg->ucDownlinkSlot = 0 ;
                    pMsg->ucRetryCount = 0 ;
                    vSendClientMessage( pCI, AVI_GET_PROTOCOL_PARAMETERS_RESPONSE, pMsg, sizeof *pMsg, pAviProtocolParameters_Msg() ) ;
                    break ;
                }
                case AVI_PROTOCOL_IAG : {
                    pMsg->uwTxId = AVI_GET_PROTOCOL_PARAMETERS_RESPONSE ;
                    pMsg->ucDownlinkAttenuation = pCI->pCfg->ucIagDownlinkAttenuation ;
                    pMsg->ucUplinkAttenuation = pCI->pCfg->ucIagUplinkAttenuation ;
                    pMsg->ucDataDetectValue = pCI->pCfg->ucIagDataDetectValue ;
                    pMsg->uwSeenCount = pCI->pCfg->uwIagSeenFrameCounter ;
                    pMsg->uwUniquenessCount = pCI->pCfg->uwIagUniquenessCounter ;
                    pMsg->uwLocalWindowTimeout = pCI->pCfg->uwIagLocalWindowTimeout ;
                    pMsg->ucDownlinkSlot = pCI->pCfg->ucIagDownlinkSlot ;
                    pMsg->ucRetryCount = 0 ;
                    vSendClientMessage( pCI, AVI_GET_PROTOCOL_PARAMETERS_RESPONSE, pMsg, sizeof *pMsg, pAviProtocolParameters_Msg() ) ;
                    break ;
                }
                case AVI_PROTOCOL_TITLE21 : {
                    pMsg->uwTxId = AVI_GET_PROTOCOL_PARAMETERS_RESPONSE ;
                    pMsg->ucDownlinkAttenuation = pCI->pCfg->ucTitle21DownlinkAttenuation ;
                    pMsg->ucUplinkAttenuation = pCI->pCfg->ucTitle21UplinkAttenuation ;
                    pMsg->ucDataDetectValue = pCI->pCfg->ucTitle21DataDetectValue ;
                    pMsg->uwSeenCount = pCI->pCfg->uwTitle21SeenFrameCounter ;
                    pMsg->uwUniquenessCount = pCI->pCfg->uwTitle21UniquenessCounter ;
                    pMsg->uwLocalWindowTimeout = 0 ;
                    pMsg->ucDownlinkSlot = 0 ;
                    pMsg->ucRetryCount = pCI->pCfg->ucTitle21RetryCount ;
                    vSendClientMessage( pCI, AVI_GET_PROTOCOL_PARAMETERS_RESPONSE, pMsg, sizeof *pMsg, pAviProtocolParameters_Msg() ) ;
                    break ;
                }
                case AVI_PROTOCOL_ATA : {
                    pMsg->uwTxId = AVI_GET_PROTOCOL_PARAMETERS_RESPONSE ;
                    pMsg->ucDownlinkAttenuation = pCI->pCfg->ucAtaDownlinkAttenuation ;
                    pMsg->ucUplinkAttenuation = pCI->pCfg->ucAtaUplinkAttenuation ;
                    pMsg->ucDataDetectValue = pCI->pCfg->ucAtaDataDetectValue ;
                    pMsg->uwSeenCount = pCI->pCfg->uwAtaSeenFrameCounter ;
                    pMsg->uwUniquenessCount = pCI->pCfg->uwAtaUniquenessCounter ;
                    pMsg->uwLocalWindowTimeout = 0 ;
                    pMsg->ucDownlinkSlot = 0 ;
                    pMsg->ucRetryCount = 0 ;
                    vSendClientMessage( pCI, AVI_GET_PROTOCOL_PARAMETERS_RESPONSE, pMsg, sizeof *pMsg, pAviProtocolParameters_Msg() ) ;
                    
                    break ;
                }
                default : {
                    CS_LPRINTF( "Unsupported protocol (%u) specified in AVI_GET_PROTOCOL_PARAMETERS request.\n", pMsg->ucProtocol ) ;
                    vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_PROTOCOL_NOT_SUPPORTED, uwTxId, pbsMsg ) ;
                    break ;
                }
            }
            break ;
        }
        case AVI_SET_PROTOCOL_PARAMETERS : {
            BOOLEAN bConfigurationChangesPending = FALSE ;
            AviProtocolParameters_Msg *pMsg = (AviProtocolParameters_Msg*) pvMsg ;
            switch ( pMsg->ucProtocol ) {
                case AVI_PROTOCOL_ALLEGRO : {
                    if ( bSupportedProtocol( pCI, Allegro_Protocol, uwTxId, pbsMsg ) ) {
                        if ( pCI->pCfg->ucAllegroDownlinkAttenuation != pMsg->ucDownlinkAttenuation ) {
                            pCI->pCfg->ucAllegroDownlinkAttenuation = pMsg->ucDownlinkAttenuation ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucAllegroUplinkAttenuation != pMsg->ucUplinkAttenuation ) {
                            pCI->pCfg->ucAllegroUplinkAttenuation = pMsg->ucUplinkAttenuation ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucAllegroDataDetectValue != pMsg->ucDataDetectValue ) {
                            pCI->pCfg->ucAllegroDataDetectValue = pMsg->ucDataDetectValue ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->uwAllegroSeenFrameCounter != pMsg->uwSeenCount ) {
                            pCI->pCfg->uwAllegroSeenFrameCounter = pMsg->uwSeenCount ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->uwAllegroUniquenessCounter != pMsg->uwUniquenessCount ) {
                            pCI->pCfg->uwAllegroUniquenessCounter = pMsg->uwUniquenessCount ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucAllegroPage10RetryCount != pMsg->ucRetryCount ) {
                            pCI->pCfg->ucAllegroPage10RetryCount = pMsg->ucRetryCount ;
                            bConfigurationChangesPending = TRUE ;
                        }
                    }
                    break ;
                }
                case AVI_PROTOCOL_SEGO : {
                    if ( bSupportedProtocol( pCI, SeGo_Protocol, uwTxId, pbsMsg ) ) {
                        if ( pCI->pCfg->ucSeGoDownlinkAttenuation != pMsg->ucDownlinkAttenuation ) {
                            pCI->pCfg->ucSeGoDownlinkAttenuation = pMsg->ucDownlinkAttenuation ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucSeGoUplinkAttenuation != pMsg->ucUplinkAttenuation ) {
                            pCI->pCfg->ucSeGoUplinkAttenuation = pMsg->ucUplinkAttenuation ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucSeGoDataDetectValue != pMsg->ucDataDetectValue ) {
                            pCI->pCfg->ucSeGoDataDetectValue = pMsg->ucDataDetectValue ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->uwSeGoSeenFrameCounter != pMsg->uwSeenCount ) {
                            pCI->pCfg->uwSeGoSeenFrameCounter = pMsg->uwSeenCount ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->uwNeoSeenFrameCounter != pMsg->uwNeoSeenCount ) {
                            pCI->pCfg->uwNeoSeenFrameCounter = pMsg->uwNeoSeenCount ;
                            bConfigurationChangesPending = TRUE ;
                        }

                        if ( pCI->pCfg->uwSeGoUniquenessCounter != pMsg->uwUniquenessCount ) {
                            pCI->pCfg->uwSeGoUniquenessCounter = pMsg->uwUniquenessCount ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucSeGoPage10RetryCount != pMsg->ucRetryCount ) {
                            pCI->pCfg->ucSeGoPage10RetryCount = pMsg->ucRetryCount ;
                            bConfigurationChangesPending = TRUE ;
                        }
                    }
                    break ;
                }
                case AVI_PROTOCOL_IAG : {
                    if ( bSupportedProtocol( pCI, Iag_Protocol, uwTxId, pbsMsg ) ) {
                        if ( pCI->pCfg->ucIagDownlinkAttenuation != pMsg->ucDownlinkAttenuation ) {
                            pCI->pCfg->ucIagDownlinkAttenuation = pMsg->ucDownlinkAttenuation ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucIagUplinkAttenuation != pMsg->ucUplinkAttenuation ) {
                            pCI->pCfg->ucIagUplinkAttenuation = pMsg->ucUplinkAttenuation ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucIagDataDetectValue != pMsg->ucDataDetectValue ) {
                            pCI->pCfg->ucIagDataDetectValue = pMsg->ucDataDetectValue ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->uwIagSeenFrameCounter != pMsg->uwSeenCount ) {
                            pCI->pCfg->uwIagSeenFrameCounter = pMsg->uwSeenCount ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->uwIagUniquenessCounter != pMsg->uwUniquenessCount ) {
                            pCI->pCfg->uwIagUniquenessCounter = pMsg->uwUniquenessCount ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->uwIagLocalWindowTimeout != pMsg->uwLocalWindowTimeout ) {
                            pCI->pCfg->uwIagLocalWindowTimeout = pMsg->uwLocalWindowTimeout ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucIagDownlinkSlot != pMsg->ucDownlinkSlot ) {
                            pCI->pCfg->ucIagDownlinkSlot = pMsg->ucDownlinkSlot ;
                            bConfigurationChangesPending = TRUE ;
                        }
                    }
                    break ;
                }
                case AVI_PROTOCOL_CVISN : {
                    if ( bSupportedProtocol( pCI, Cvisn_Protocol, uwTxId, pbsMsg ) ) {
                        if ( pCI->pCfg->ucCvisnDownlinkAttenuation != pMsg->ucDownlinkAttenuation ) {
                            pCI->pCfg->ucCvisnDownlinkAttenuation = pMsg->ucDownlinkAttenuation ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucCvisnUplinkAttenuation != pMsg->ucUplinkAttenuation ) {
                            pCI->pCfg->ucCvisnUplinkAttenuation = pMsg->ucUplinkAttenuation ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucCvisnDataDetectValue != pMsg->ucDataDetectValue ) {
                            pCI->pCfg->ucCvisnDataDetectValue = pMsg->ucDataDetectValue ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->uwCvisnSeenFrameCounter != pMsg->uwSeenCount ) {
                            pCI->pCfg->uwCvisnSeenFrameCounter = pMsg->uwSeenCount ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->uwCvisnUniquenessCounter != pMsg->uwUniquenessCount ) {
                            pCI->pCfg->uwCvisnUniquenessCounter = pMsg->uwUniquenessCount ;
                            bConfigurationChangesPending = TRUE ;
                        }
                    }
                    break ;
                }
                case AVI_PROTOCOL_TITLE21 : {
                    if ( bSupportedProtocol( pCI, Title21_Protocol, uwTxId, pbsMsg ) ) {
                        if ( pCI->pCfg->ucTitle21DownlinkAttenuation != pMsg->ucDownlinkAttenuation ) {
                            pCI->pCfg->ucTitle21DownlinkAttenuation = pMsg->ucDownlinkAttenuation ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucTitle21UplinkAttenuation != pMsg->ucUplinkAttenuation ) {
                            pCI->pCfg->ucTitle21UplinkAttenuation = pMsg->ucUplinkAttenuation ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucTitle21DataDetectValue != pMsg->ucDataDetectValue ) {
                            pCI->pCfg->ucTitle21DataDetectValue = pMsg->ucDataDetectValue ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->uwTitle21SeenFrameCounter != pMsg->uwSeenCount ) {
                            pCI->pCfg->uwTitle21SeenFrameCounter = pMsg->uwSeenCount ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->uwTitle21UniquenessCounter != pMsg->uwUniquenessCount ) {
                            pCI->pCfg->uwTitle21UniquenessCounter = pMsg->uwUniquenessCount ;
                            bConfigurationChangesPending = TRUE ;
                        }
                    }
                    break ;
                }
                case AVI_PROTOCOL_ATA : {
                    if ( bSupportedProtocol( pCI, Ata_Protocol, uwTxId, pbsMsg ) ) {
                        if ( pCI->pCfg->ucAtaDownlinkAttenuation != pMsg->ucDownlinkAttenuation ) {
                            pCI->pCfg->ucAtaDownlinkAttenuation = pMsg->ucDownlinkAttenuation ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucAtaUplinkAttenuation != pMsg->ucUplinkAttenuation ) {
                            pCI->pCfg->ucAtaUplinkAttenuation = pMsg->ucUplinkAttenuation ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->ucAtaDataDetectValue != pMsg->ucDataDetectValue ) {
                            pCI->pCfg->ucAtaDataDetectValue = pMsg->ucDataDetectValue ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->uwAtaSeenFrameCounter != pMsg->uwSeenCount ) {
                            pCI->pCfg->uwAtaSeenFrameCounter = pMsg->uwSeenCount ;
                            bConfigurationChangesPending = TRUE ;
                        }
                        
                        if ( pCI->pCfg->uwAtaUniquenessCounter != pMsg->uwUniquenessCount ) {
                            pCI->pCfg->uwAtaUniquenessCounter = pMsg->uwUniquenessCount ;
                            bConfigurationChangesPending = TRUE ;
                        }
                    }
                    break ;
                }
                default : {
                    CS_LPRINTF( "Unsupported protocol (%u) specified in AVI_SET_PROTOCOL_PARAMETERS request.\n", pMsg->ucProtocol ) ;
                    vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_PROTOCOL_NOT_SUPPORTED, uwTxId, pbsMsg ) ;
                    break ;
                }
            }

            if ( bConfigurationChangesPending ) {
                vReaderConfigurationChangeRequested( pCI ) ;
            }
            break ;
        }
        case AVI_SET_DRIVER_OPTIONS : {
            AviDriverOptions_Msg *pMsg = (AviDriverOptions_Msg*) pvMsg ;
            vSetDebugOption( "Log Activity",                        &pCI->bLogActivity,                     pMsg->bLogActivity ) ;
            
            vSetDebugOption( "Log MPI6000 Message Activity",        &pCI->bLogMPI6000MessageActivity,       pMsg->bLogReaderMessageActivity ) ;
            vSetDebugOption( "Log MPI6000 Message Detail",          &pCI->bLogMPI6000MessageDetail,         pMsg->bLogReaderMessageDetail ) ;
            vSetDebugOption( "Log MPI6000 Message Binary",          &pCI->bLogMPI6000MessageBinary,         pMsg->bLogReaderMessageBinary ) ;
            
            vSetDebugOption( "Log Client Message Activity",         &pCI->bLogClientMessageActivity,        pMsg->bLogClientMessageActivity ) ;
            vSetDebugOption( "Log Client Message Detail",           &pCI->bLogClientMessageDetail,          pMsg->bLogClientMessageDetail ) ;
            vSetDebugOption( "Log Client Message Binary",           &pCI->bLogClientMessageBinary,          pMsg->bLogClientMessageBinary ) ;
            break ;
        }
        case AVI_GET_DRIVER_OPTIONS : {
            AviDriverOptions_Msg msg ;
            memset( &msg, 0, sizeof msg ) ;
            msg.uwTxId = AVI_GET_DRIVER_OPTIONS_RESPONSE ;
            msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
            
            msg.bLogActivity = pCI->bLogActivity ;
            
            msg.bLogReaderMessageActivity = pCI->bLogMPI6000MessageActivity ;
            msg.bLogReaderMessageDetail = pCI->bLogMPI6000MessageDetail ;
            msg.bLogReaderMessageBinary = pCI->bLogMPI6000MessageBinary ;
            
            msg.bLogClientMessageActivity = pCI->bLogClientMessageActivity ;
            msg.bLogClientMessageDetail = pCI->bLogClientMessageDetail ;
            msg.bLogClientMessageBinary = pCI->bLogClientMessageBinary ;
            vSendClientMessage( pCI, AVI_GET_DRIVER_OPTIONS_RESPONSE, &msg, sizeof msg, pAviDriverOptions_Msg() ) ;
            break ;
        }
        case AVI_SET_LOGGING_OPTIONS_TO_CONFIGURED_DEFAULTS : {
            vSetLoggingOptionsToConfiguredSettings( pCI ) ;
            break ;
        }
        case AVI_TDP_COMMAND : {
            AviTdp_Msg *pMsg = (AviTdp_Msg*) pvMsg ;
            vBsClear( pCI->pbsCommandBuilder ) ;
            vBsAppendInt16( pCI->pbsCommandBuilder, 0xFFFF ) ; 
            vBsAppendBytes( pCI->pbsCommandBuilder, pMsg->ucTdpData, pMsg->uwDataLength ) ;
            pCI->pITransport->pvfSendBytes( pCI->pITransport, pCI->pbsCommandBuilder ) ;
            /*
             * Sending a trace/debug command automatically enables forwarding of TD responses.
             */
            pCI->bTraceDebugChannelEnabled = TRUE ;
            break ;
        }
        case AVI_SHUTDOWN_REQUEST : {
            vRequestShutdown( pCI->pvHostContext ) ;
            break ;
        }
        default : {
            vSendClientCommandFailureReport( pCI, AVI_COMMAND_FAILURE_UNKNOWN_COMMAND, uwTxId, pbsMsg ) ;
            if ( !pCI->pCfg->bSuppressErrorLogging ) {
                CS_LPRINTF( "Unimplemented client command: %s.\n", sClientCommand( pCI->pMemory, uwTxId ) ) ;
            }
            break ;
        }
    }
}

void
vSetMessageTimeStamp(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    TimeAndDate             *pTimeStamp,
    CHAR                    *sUsage
) {
    if ( ulBsBytesRemaining( pbsData ) >= 7 /* sizeof *pTimeStamp */ ) {
        vBsGetBytes( pbsData, 7 /* sizeof *pTimeStamp */, (UCHAR*) pTimeStamp ) ;
    }
    else {
        if ( !pCI->pCfg->bSuppressErrorLogging ) {
            CS_LPRINTF( "Expected Reader timestamp not available in %s message.\n", sUsage ) ;
        }
        if ( !pCI->pCfg->bAlwaysUseReaderTimeStamp ) {
            vSetTimeStamp( pTimeStamp ) ;
            if ( !pCI->pCfg->bSuppressErrorLogging ) {
                CS_LPRINTF( "Substituting platform time for missing timestamp.\n" ) ;
            }   
        }
    }
}

void
vHandleAllegroReadResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) {
    AviAllegroTagData_Msg msg ;
    UWORD i ;
    UWORD uwBitCount = uwBsGetNextInt16( pbsData ) ;
    memset( &msg, 0, sizeof msg ) ;
    msg.ucPageDataLength = (UCHAR) ( ( uwBitCount / 8 ) - 9 ) ;
    if ( bWasBuffered ) {
        msg.uwTxId = AVI_ALLEGRO_TAG_DATA_BUFFERED ;
    }
    else {
        msg.uwTxId = AVI_TAG_DATA_ALLEGRO ;
    }
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    msg.ucOptions = ucBsGetNextByte( pbsData ) ;
    msg.ulTagId = ulBsGetNextInt32( pbsData ) ;
    msg.uwPageNumber = uwBsGetNextInt16( pbsData ) ;
    if ( msg.uwPageNumber == 7 ) {
        if ( msg.ucOptions & 0x04 ) {
            msg.ucAntiPlaybackCode = ucBsGetNextByte( pbsData ) ;
            msg.ucPageDataLength = (UCHAR) ( msg.ucPageDataLength - 1 ) ;
        }
        else {
            msg.ucAntiPlaybackCode = 0 ;
        }
        if ( msg.ucOptions & 0x08 ) {
            msg.ucBISTCode = ucBsGetNextByte( pbsData ) ;
            msg.ucPageDataLength = (UCHAR) ( msg.ucPageDataLength - 1 ) ;
        }
        else {
            msg.ucBISTCode = 0 ;
        }
    }
    else {
        msg.ucAntiPlaybackCode = 0 ;
        msg.ucBISTCode = 0 ;
    }
    if ( msg.ucPageDataLength > 16 ) {
        CS_LPRINTF( "Allegro Read Response with Page Data Length > 16 (%u).\n", msg.ucPageDataLength ) ;
        msg.ucPageDataLength = 16 ;
    }
    for ( i = 0 ; i < msg.ucPageDataLength ; i++ ) {
        msg.ucPageData[ i ] = ucBsGetNextByte( pbsData ) ;
    }
    msg.uwECC = uwBsGetNextInt16( pbsData ) ;
    vSetMessageTimeStamp( pCI, pbsData, &msg.TimeStamp, "Allegro Read Response" ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviAllegroTagData_Msg() ) ;
}

void
vHandleAllegroWritePage10Response(
    CommandInterface        *pCI,
    ByteString              *pbsData
) {
    AviAllegroTagData_Msg msg ;
    UWORD i ;
                    
    UWORD uwBitCount = uwBsGetNextInt16( pbsData ) ;
    if ( uwBitCount > 200 ) {
        CS_LPRINTF( "Allegro Write Page 10 Response with BitCount > 200 (%u).\n", uwBitCount ) ;
        uwBitCount = 200 ;              /* To prevent overwriting our data structures */
    }
    memset( &msg, 0, sizeof msg ) ;
    msg.ucPageDataLength = (UCHAR) ( ( uwBitCount / 8 ) - 9 ) ;
    if ( msg.ucPageDataLength > 16 ) {
        msg.ucPageDataLength = 16 ;
    }
    msg.uwTxId = AVI_ALLEGRO_WRITE_PAGE_10_RESPONSE ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    msg.ucOptions = ucBsGetNextByte( pbsData ) ;
    msg.ulTagId = ulBsGetNextInt32( pbsData ) ;
    msg.uwPageNumber = uwBsGetNextInt16( pbsData ) ;
    msg.ucAntiPlaybackCode = 0 ;
    msg.ucBISTCode = 0 ;
    for ( i = 0 ; i < msg.ucPageDataLength ; i++ ) {
        msg.ucPageData[ i ] = ucBsGetNextByte( pbsData ) ;
    }
    for ( i = msg.ucPageDataLength ; i < 16 ; i++ ) {
        msg.ucPageData[ i ] = 0 ;
    }
    msg.uwECC = uwBsGetNextInt16( pbsData ) ;
    vSetMessageTimeStamp( pCI, pbsData, &msg.TimeStamp, "Write Page 10 Response" ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviAllegroTagData_Msg() ) ;
}

void
vHandle0x1133Response(
    CommandInterface        *pCI,
    ByteString              *pbsData
) {
    AviAllegroTagData_Msg msg ;
                    
    memset( &msg, 0, sizeof msg ) ;
    /* uwBitCount = */ uwBsGetNextInt16( pbsData ) ;    
    msg.uwTxId = AVI_ALLEGRO_WRITE_PAGE_10_RESPONSE ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    memset( &msg.TimeStamp, 0, sizeof msg.TimeStamp ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviAllegroTagData_Msg() ) ;
}

void
vHandleAllegroWritePage10TimeoutErrorResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData
) {
    AviAllegroTagData_Msg msg ;

    memset( &msg, 0, sizeof msg ) ;
    msg.uwTxId = AVI_ALLEGRO_WRITE_PAGE_10_ERROR_RESPONSE ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    msg.ulTagId =  ulBsGetNextInt32( pbsData ) ;
    msg.uwPageNumber = 10 ;
    memset( &msg.TimeStamp, 0, sizeof msg.TimeStamp ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviAllegroTagData_Msg() ) ;
}


void
vHandleAllegroWritePage10TimeoutResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData
) {
    AviAllegroTagData_Msg msg ;
    pbsData = pbsData ;
    
    memset( &msg, 0, sizeof msg ) ;
    msg.uwTxId = AVI_ALLEGRO_WRITE_TIMEOUT_RESPONSE ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    msg.uwPageNumber = 10 ;
    memset( &msg.TimeStamp, 0, sizeof msg.TimeStamp ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviAllegroTagData_Msg() ) ;
}

void
vHandleStreamlinedWriteResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) {
    AviSeGoTagData_Msg msg ;
    
    memset( &msg, 0, sizeof msg ) ;
    if ( bWasBuffered ) {
        msg.uwTxId = AVI_SEGO_STREAMLINED_WRITE_RESPONSE_BUFFERED ;
    }
    else {
        msg.uwTxId = AVI_SEGO_STREAMLINED_WRITE_RESPONSE ;
    }
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    msg.ucResponseCode = ucBsGetNextByte( pbsData ) ;
    vBsGetBytes( pbsData, 8, msg.ucTagId ) ;
    if ( !bWasBuffered ) {
        memcpy( pCI->ucMostRecentSeGoID, msg.ucTagId, 8 ) ;
    }
    msg.uwCRC = uwBsGetNextInt16( pbsData ) ;
    /* ucCommandCode = */ ucBsGetNextByte( pbsData ) ;
    msg.ucAddress = ucBsGetNextByte( pbsData ) ;
    msg.ucByteData = ucBsGetNextByte( pbsData ) ;
    msg.ucStartingAddress = ucBsGetNextByte( pbsData ) ;
    vBsGetBytes( pbsData, 8 /* sizeof msg.ucTagData */, msg.ucTagData ) ;
    vSetMessageTimeStamp( pCI, pbsData, &msg.TimeStamp, "Streamlined Write Response" ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviSeGoTagData_Msg() ) ;
}

void
vHandleStreamlinedReadResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) {
    AviSeGoTagData_Msg msg ;
    memset( &msg, 0, sizeof msg ) ;
    if ( bWasBuffered ) {
        msg.uwTxId = AVI_SEGO_STREAMLINED_READ_RESPONSE_BUFFERED ;
    }
    else {
        msg.uwTxId = AVI_SEGO_STREAMLINED_READ_RESPONSE ;
    }
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    vBsGetBytes( pbsData, 8, msg.ucTagId ) ;
    if ( !bWasBuffered ) {
        memcpy( pCI->ucMostRecentSeGoID, msg.ucTagId, 8 ) ;
    }
    vBsGetBytes( pbsData, 8, msg.ucTagData ) ;
    msg.uwCRC = uwBsGetNextInt16( pbsData ) ;
    vSetMessageTimeStamp( pCI, pbsData, &msg.TimeStamp, "Streamlined Read Response" ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviSeGoTagData_Msg() ) ;
}

void
vHandleReadVerifyPageResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) {
    AviSeGoTagData_Msg msg ;
    memset( &msg, 0, sizeof msg ) ;
    msg.uwTxId = AVI_SEGO_READ_VERIFY_PAGE_RESPONSE ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    vBsGetBytes( pbsData, 8, msg.ucTagId ) ;
    if ( !bWasBuffered ) {
        memcpy( pCI->ucMostRecentSeGoID, msg.ucTagId, 8 ) ;
    }
    memcpy( msg.ucTagData, msg.ucTagId, sizeof msg.ucTagData ) ;
    msg.uwCRC = uwBsGetNextInt16( pbsData ) ;
    vSetMessageTimeStamp( pCI, pbsData, &msg.TimeStamp, "Read Verify Page Response" ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviSeGoTagData_Msg() ) ;
}

void
vHandleGroupSelectEqualsResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) {
    AviSeGoTagData_Msg msg ;
    memset( &msg, 0, sizeof msg ) ;
    msg.uwTxId = AVI_SEGO_GROUP_SELECT_EQUAL_RESPONSE ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    vBsGetBytes( pbsData, 8, msg.ucTagId ) ;
    if ( !bWasBuffered ) {
        memcpy( pCI->ucMostRecentSeGoID, msg.ucTagId, 8 ) ;
    }
    memcpy( msg.ucTagData, msg.ucTagId, sizeof msg.ucTagData ) ;
    msg.uwCRC = uwBsGetNextInt16( pbsData ) ;
    vSetMessageTimeStamp( pCI, pbsData, &msg.TimeStamp, "Group Select Equal Response" ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviSeGoTagData_Msg() ) ;
}

void
vHandleStreamlinedWriteTimeoutResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData
) {
    AviSeGoTagData_Msg msg ;
    pbsData = pbsData ;

    memset( &msg, 0, sizeof msg ) ;
    msg.uwTxId = AVI_SEGO_STREAMLINED_WRITE_TIMEOUT_RESPONSE ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    vSetTimeStamp( &msg.TimeStamp ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviSeGoTagData_Msg() ) ;
}

void
vHandleSeenFrameCounterReport(
    CommandInterface        *pCI,
    ByteString              *pbsData
) {
    if ( pCI->pCfg->bReportSeenCounts ) {
        AviSeenFrameCounterReport_Msg msg ;
        UCHAR ucProtocol = ucBsGetNextByte( pbsData ) ;
        memset( &msg, 0, sizeof msg ) ;
        if ( ucProtocol == Allegro_Protocol ) {
            msg.uwTxId = AVI_ALLEGRO_SEEN_FRAME_COUNTER_REPORT ;
        }
        else if ( ucProtocol == SeGo_Protocol ) {
            msg.uwTxId = AVI_SEGO_SEEN_FRAME_COUNTER_REPORT ;
        }
        else if ( ucProtocol == Ata_Protocol ) {
            msg.uwTxId = AVI_ATA_SEEN_FRAME_COUNTER_REPORT ;
        }
        else {
            CS_LPRINTF( "Seen Frame Counter Error received for unsupported protocol (%u), ignored.\n", ucProtocol ) ;
            return ;
        }
        msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
        msg.uwSeenCount = uwBsGetNextInt16( pbsData ) ;
        msg.ulTagId = 0 ;
        msg.uwAgencyId = 0 ;
        vSetTimeStamp( &msg.TimeStamp ) ;
        vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviSeenFrameCounterReport_Msg() ) ;
    }
    else {
        if ( pCI->bLogClientMessageActivity ) {
            CS_LPRINTF( "SEEN_FRAME_COUNTER_REPORT client message suppressed.\n" ) ;
        }
    }
}

void
vHandleSeenFrameCounterErrorReport(
    CommandInterface        *pCI,
    ByteString              *pbsData
) {
    if ( pCI->pCfg->bReportSeenCountErrors ) {
        AviSeenFrameCounterReport_Msg msg ;
        UCHAR ucProtocol = ucBsGetNextByte( pbsData ) ;
        memset( &msg, 0, sizeof msg ) ;
        if ( ucProtocol == Allegro_Protocol ) {
            msg.uwTxId = AVI_ALLEGRO_SEEN_FRAME_COUNTER_ERROR_REPORT ;
        }
        else if ( ucProtocol == SeGo_Protocol ) {
            if ( pCI->pCfg->bUseRawSeenCountMessage ) {
                AviSeenFrameCounterReportRaw_Msg rawMsg ;
                memset( &rawMsg, 0, sizeof rawMsg ) ;
                rawMsg.uwTxId = AVI_SEGO_EXTENDED_SEEN_FRAME_COUNTER_REPORT ;
                rawMsg.uwNumSeenCounts = 1 ;
                vSetTimeStamp( &rawMsg.TimeStamp ) ;
                rawMsg.uwDeviceId = pCI->pCfg->uwDeviceId ;
                memcpy( rawMsg.ucSeGoId, pCI->ucMostRecentSeGoID, 8 ) ;
                vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviSeenFrameCounterReportRaw_Msg() ) ;
                return ;
            }
            msg.uwTxId = AVI_SEGO_SEEN_FRAME_COUNTER_ERROR_REPORT ;
        }
        else {
            CS_LPRINTF( "Seen Frame Counter Error Report received for unsupported protocol (%u), ignored.\n", ucProtocol ) ;
            return ;
        }
        msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
        msg.uwSeenCount = uwBsGetNextInt16( pbsData ) ;
        msg.ulTagId = 0 ;
        msg.uwAgencyId = 0 ;
        vSetTimeStamp( &msg.TimeStamp ) ;
        vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviSeenFrameCounterReport_Msg() ) ;
    }
    else {
        if ( pCI->bLogClientMessageActivity ) {
            CS_LPRINTF( "SEEN_FRAME_COUNTER_ERROR_REPORT client message suppressed.\n" ) ;
        }
    }
}

void
vHandleCvisnReadResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) {
    UWORD uwValidTagInSlot1 ;
    UWORD uwValidTagInSlot2 ;
    UWORD uwValidTagInSlot3 ;
    UWORD uwValidTagInSlot4 ;
    
    ByteString bsCopy ;
    TimeAndDate TimeStamp ;    
    AviCvisnTagData_Msg msg ;
    
    uwValidTagInSlot1 = uwBsGetNextInt16( pbsData ) ;
    uwValidTagInSlot2 = uwBsGetNextInt16( pbsData ) ;
    uwValidTagInSlot3 = uwBsGetNextInt16( pbsData ) ;
    uwValidTagInSlot4 = uwBsGetNextInt16( pbsData ) ;

    memset( &msg, 0, sizeof msg ) ;

    vBsClone( &bsCopy, pbsData ) ;
    vBsSetIndex( &bsCopy, ulBsLength( &bsCopy ) - 7 /* sizeof msg.TimeStamp */ ) ;
    vSetMessageTimeStamp( pCI, &bsCopy, &TimeStamp, "CVISN Read Response" ) ;
    
    if ( bWasBuffered ) {
        msg.uwTxId = AVI_CVISN_READ_RESPONSE_BUFFERED ;
    }
    else {
        msg.uwTxId = AVI_CVISN_READ_RESPONSE ;
    }
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    
    msg.uwMessage = ucBsGetNextByte( pbsData ) ;
    msg.ulTransponderId = ulBsGetNextInt32( pbsData ) ;
    msg.uwCRC = uwBsGetNextInt16( pbsData ) ;
    if ( uwValidTagInSlot1 ) {
        msg.TimeStamp = TimeStamp ;
        vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviCvisnTagData_Msg() ) ;
    }
    ucBsGetNextByte( pbsData ) ;

    msg.uwMessage = ucBsGetNextByte( pbsData ) ;
    msg.ulTransponderId = ulBsGetNextInt32( pbsData ) ;
    msg.uwCRC = uwBsGetNextInt16( pbsData ) ;
    if ( uwValidTagInSlot2 ) {
        msg.TimeStamp = TimeStamp ;
        vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviCvisnTagData_Msg() ) ;
    }
    ucBsGetNextByte( pbsData ) ;

    msg.uwMessage = ucBsGetNextByte( pbsData ) ;
    msg.ulTransponderId = ulBsGetNextInt32( pbsData ) ;
    msg.uwCRC = uwBsGetNextInt16( pbsData ) ;
    if ( uwValidTagInSlot3 ) {
        msg.TimeStamp = TimeStamp ;
        vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviCvisnTagData_Msg() ) ;
    }
    ucBsGetNextByte( pbsData ) ;

    msg.uwMessage = ucBsGetNextByte( pbsData ) ;
    msg.ulTransponderId = ulBsGetNextInt32( pbsData ) ;
    msg.uwCRC = uwBsGetNextInt16( pbsData ) ;
    if ( uwValidTagInSlot4 ) {
        msg.TimeStamp = TimeStamp ;
        vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviCvisnTagData_Msg() ) ;
    }
}

void
vHandleCvisnSeenFrameCounterReport(
    CommandInterface        *pCI,
    ByteString              *pbsData
) {
    if ( pCI->pCfg->bReportSeenCounts ) {
        AviSeenFrameCounterReport_Msg msg ;
        int i ;
        /* UCHAR ucProtocol = */ ucBsGetNextByte( pbsData ) ;
        memset( &msg, 0, sizeof msg ) ;
        msg.uwTxId = AVI_CVISN_SEEN_FRAME_COUNTER_REPORT ;
        msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
        vSetTimeStamp( &msg.TimeStamp ) ;
        for ( i = 0 ; i < 8 ; i++ ) {
            msg.uwSeenCount = uwBsGetNextInt16( pbsData ) ;
            msg.ulTagId = ulBsGetNextInt32( pbsData ) ;
            if ( msg.uwSeenCount == 0 ) {
                break ;
            }
            vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviSeenFrameCounterReport_Msg() ) ;            
        }
    }
    else {
        if ( pCI->bLogClientMessageActivity ) {
            CS_LPRINTF( "SEEN_FRAME_COUNTER_REPORT client message suppressed.\n" ) ;
        }
    }
}

void
vConvertIagTimeStamp(
    CommandInterface        *pCI,
    ULONGWORD               ulJulianDay,
    ULONGWORD               ulSecondsSinceMidnight,
    UCHAR                   ucYearSince2000,
    TimeAndDate             *pTimeStamp
) {
    struct tm tmJan01 ;
    time_t tReaderTime ;
    struct tm tmReaderTime ;

    if ( ucYearSince2000 == 255 ) {
        /*
         * Flag for unknown year.
         *
         * Determine what the current year is and use it.
         */
        time_t tNow = time( NULL ) ;
        struct tm tmNow = *localtime( &tNow ) ;
        ucYearSince2000 = (UCHAR) tmNow.tm_year - 100 ;
    }

    pCI = pCI ;

    tmJan01.tm_mday = 1 ;
    tmJan01.tm_mon = 0 ;
    tmJan01.tm_year = ucYearSince2000 + 100 ;
    tmJan01.tm_hour = 0 ;
    tmJan01.tm_min = 0 ;
    tmJan01.tm_sec = 0 ;
    tmJan01.tm_isdst = 1 ;

    tReaderTime = (time_t) ( ( ( ulJulianDay - 1 ) * 24 * 60 * 60 ) + mktime( &tmJan01 ) + ulSecondsSinceMidnight ) ;
    tmReaderTime = *localtime( &tReaderTime ) ;

    pTimeStamp->ucHour = (UCHAR) tmReaderTime.tm_hour ;
    pTimeStamp->ucMinute = (UCHAR) tmReaderTime.tm_min ;
    pTimeStamp->ucSecond = (UCHAR) tmReaderTime.tm_sec ;
    pTimeStamp->ucHundredths = 0 ;
    pTimeStamp->ucMonth = (UCHAR) ( tmReaderTime.tm_mon + 1 ) ;
    pTimeStamp->ucDay = (UCHAR) tmReaderTime.tm_mday ;
    pTimeStamp->ucYear = (UCHAR) ( tmReaderTime.tm_year - 100 ) ;    
}

void
vExtractTimeStampFromIagDataBlock(
    CommandInterface        *pCI,
    UCHAR                   *pucData,
    ULONGWORD               *pulJulianDay,
    ULONGWORD               *pulSecondsSinceMidnight
) {
    ByteString bsData ;
    ByteString *pbsData = &bsData ;
    vBsAttachToByteArray( &bsData, pucData, 18, 18 ) ;
    vBsSetBigEndian( pbsData ) ;
    /*
     * Extract the TC Date and Time from the data
     */
    *pulJulianDay = ulBsGetBits( pbsData, 57, 9 ) ;
    *pulSecondsSinceMidnight = ulBsGetBits( pbsData, 66, 17 ) ;
    pCI = pCI ;
}

void
vExtractTimeStampFromIagResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    UCHAR                   *pucData,
    TimeAndDate             *pTimeStamp,
    CHAR                    *sUsage
) {
    ULONGWORD ulJulianDate ;
    ULONGWORD ulSecondsSinceMidnight ;
    UCHAR ucYear ;

    if ( ulBsBytesRemaining( pbsData ) == 1 ) {
        ucYear = ucBsGetNextByte( pbsData ) ;
    }
    else {
        ucYear = 255 ; // Flag for unknown year.
        if ( !pCI->pCfg->bSuppressErrorLogging ) {
            CS_LPRINTF( "Expected year byte not available on %s response.\n", sUsage ) ;
        }
    }
    /*
     * Extract the TC Date and Time from the data, combine with 
     * the year from the message and convert to a TimeAndDate.
     */
    vExtractTimeStampFromIagDataBlock( pCI, pucData, &ulJulianDate, &ulSecondsSinceMidnight ) ;
    vConvertIagTimeStamp( pCI, ulJulianDate, ulSecondsSinceMidnight, ucYear, pTimeStamp ) ;     
}

void
vHandleIagReadWriteAttemptResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) {
    AviIagTransaction_Msg msg ;
    memset( &msg, 0, sizeof msg ) ;
    if ( bWasBuffered ) {
        msg.uwTxId = AVI_IAG_READ_WRITE_ATTEMPT_RESPONSE_BUFFERED ;
    }
    else {
        msg.uwTxId = AVI_IAG_READ_WRITE_ATTEMPT_RESPONSE ;
    }
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    vBsGetBytes( pbsData, min( sizeof msg.ucReadOnlyData,  12 ), msg.ucReadOnlyData ) ;
    vBsGetBytes( pbsData, min( sizeof msg.ucPreWriteData,  20 ), msg.ucPreWriteData ) ;
    /*
     * The CRC in the Pre-Write data is reported to be incorrect.
     *
     * Configurably zero out the CRC data so that it will not throw off the client.
     */
    if ( pCI->pCfg->bSuppressIagPreWriteCRC ) {
        msg.ucPreWriteData[ 18 ] = 0 ;
        msg.ucPreWriteData[ 19 ] = 0 ;
    }
    vBsGetBytes( pbsData, min( sizeof msg.ucPostWriteData, 18 ), msg.ucPostWriteData ) ;   /* 2 byte CRC not included in post-write data */
    vExtractTimeStampFromIagResponse( pCI, pbsData, msg.ucPostWriteData, &msg.TimeStamp, "IAG Read/Write Attempt Response" ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviIagTransaction_Msg() ) ;
}

void
vHandleIagAdjacentLaneWriteFailedResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) {
    AviIagTransaction_Msg msg ;
    memset( &msg, 0, sizeof msg ) ;
    if ( bWasBuffered ) {
        msg.uwTxId = AVI_IAG_ADJACENT_LANE_WRITE_FAILED_BUFFERED ;
    }
    else {
        msg.uwTxId = AVI_IAG_ADJACENT_LANE_WRITE_FAILED_RESPONSE ;
    }
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    vBsGetBytes( pbsData, min( sizeof msg.ucReadOnlyData, 12 ), msg.ucReadOnlyData ) ;
    vBsGetBytes( pbsData, min( sizeof msg.ucPreWriteData, 20 ), msg.ucPreWriteData ) ;
    vExtractTimeStampFromIagResponse( pCI, pbsData, msg.ucPreWriteData, &msg.TimeStamp, "IAG Adjacent Lane Write Failed Response" ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviIagTransaction_Msg() ) ;
}

void
vHandleIagTagAlreadyProgrammedResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData
) {
    AviIagTransaction_Msg msg ;
    memset( &msg, 0, sizeof msg ) ;
    msg.uwTxId = AVI_IAG_TAG_ALREADY_PROGRAMMED_RESPONSE ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    vBsGetBytes( pbsData, min( sizeof msg.ucReadOnlyData, 12 ), msg.ucReadOnlyData ) ;
    vBsGetBytes( pbsData, min( sizeof msg.ucPreWriteData, 20 ), msg.ucPreWriteData ) ;
    vSetTimeStamp( &msg.TimeStamp ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviIagTransaction_Msg() ) ;
}

void
vHandleIagSeenFrameCounterReport(
    CommandInterface        *pCI,
    ByteString              *pbsData
) {
    if ( pCI->pCfg->bReportSeenCounts ) {
        AviSeenFrameCounterReportRaw_Msg msg ;
        int i ;
        int j ;
        int iBitOffset ;
        memset( &msg, 0, sizeof msg ) ;
        msg.uwTxId = AVI_IAG_SEEN_FRAME_COUNTER_REPORT ;
        msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
        vSetTimeStamp( &msg.TimeStamp ) ;                                               /* Host time, not reader time */
        j = 0 ;
        for ( i = 0 ; i < 8 ; i++ ) {
            SeenCount *p = &msg.SeenCounts[ j ] ;
            iBitOffset = ( ( ulBsIndex( pbsData ) + ( i * 6 ) ) * 8 ) ;
            p->uwSeenCount = (UWORD) ulBsGetBits( pbsData, ( iBitOffset + 38 ), 10 ) ;
            if ( p->uwSeenCount == 0 ) {
                continue ;
            }            
            p->ulTagId = ulBsGetBits( pbsData, ( iBitOffset + 0 ), 24 ) ;                /* AKA Serial Number */
            p->uwAgencyId = (UWORD) ulBsGetBits( pbsData, ( iBitOffset + 25 ), 7 ) ;    
            j++ ;
        }
        msg.uwNumSeenCounts = (UWORD) j ;
        if ( j > 0 ) {
            vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviSeenFrameCounterReportRaw_Msg() ) ;            
        }
        else {
            if ( pCI->bLogActivity ) {
                CS_LPRINTF( "IAG Seen Frame Counter report with no non-zero seen counts.\n" ) ;
            }
        }
    }
    else {
        if ( pCI->bLogClientMessageActivity ) {
            CS_LPRINTF( "AVI_IAG_SEEN_FRAME_COUNTER_REPORT client message suppressed.\n" ) ;
        }
    }
}

void
vHandleIagOrtAdjacentLaneWriteFailedResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) {
    AviIagTransaction_Msg msg ;
    memset( &msg, 0, sizeof msg ) ;
    if ( bWasBuffered ) {
        msg.uwTxId = AVI_IAG_ORT_ADJACENT_LANE_WRITE_FAILED_BUFFERED ;
    }
    else {
        msg.uwTxId = AVI_IAG_ORT_ADJACENT_LANE_WRITE_FAILED_RESPONSE ;
    }
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    vBsGetBytes( pbsData, min( sizeof msg.ucReadOnlyData, 12 ), msg.ucReadOnlyData ) ;
    vBsGetBytes( pbsData, min( sizeof msg.ucPreWriteData, 20 ), msg.ucPreWriteData ) ;
    vBsGetBytes( pbsData, min( sizeof msg.ucPostWriteData, 18 ), msg.ucPostWriteData ) ;   /* 2 byte CRC not included in post-write data */
    vExtractTimeStampFromIagResponse( pCI, pbsData, msg.ucPostWriteData, &msg.TimeStamp, "IAG ORT Adjacent Lane Write Failed Response" ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviIagTransaction_Msg() ) ;
}

void
vHandleTitle21ReadResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData
) {
    AviTitle21TagData_Msg msg ;
    
    memset( &msg, 0, sizeof msg ) ;
    msg.uwTxId = AVI_TITLE21_READ_RESPONSE ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    msg.ulTransponderId = ulBsGetNextInt32( pbsData ) ;
    msg.uwCRC = uwBsGetNextInt16( pbsData ) ;
    vSetMessageTimeStamp( pCI, pbsData, &msg.TimeStamp, "Title21 Read Response" ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviTitle21TagData_Msg() ) ;
}

void
vHandleAtaHalfFrameResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) {
    AviAtaTagData_Msg msg ;

    memset( &msg, 0, sizeof msg ) ;
    if ( bWasBuffered ) {
        msg.uwTxId = AVI_ATA_HALF_FRAME_RESPONSE_BUFFERED ;
    }
    else {
        msg.uwTxId = AVI_ATA_HALF_FRAME_RESPONSE ;
    }
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    
    vBsGetBytes( pbsData, 8, msg.ucResponseData ) ;

    //
    // No Antenna field defined for Dubai Half-Frame response
    //
    if ( pCI->pCfg->bAtaResponseIncludesAntenna ) {
        msg.ucAntenna = ucBsGetNextByte( pbsData ) ;
    }

    vSetMessageTimeStamp( pCI, pbsData, &msg.TimeStamp, "ATA Half Frame Response" ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviAtaTagData_Msg() ) ;
}

void
vHandleAtaFullFrameResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) {
    AviAtaTagData_Msg msg ;
        
    memset( &msg, 0, sizeof msg ) ;
    if ( bWasBuffered ) {
        msg.uwTxId = AVI_ATA_FULL_FRAME_RESPONSE_BUFFERED ;
    }
    else {
        msg.uwTxId = AVI_ATA_FULL_FRAME_RESPONSE ;
    }
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    
    vBsGetBytes( pbsData, 16, msg.ucResponseData ) ;
    msg.ucAntenna = ucBsGetNextByte( pbsData ) ;

    vSetMessageTimeStamp( pCI, pbsData, &msg.TimeStamp, "ATA Full Frame Response" ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviAtaTagData_Msg() ) ;
}

void
vHandleLightCurtainResponse(
    CommandInterface        *pCI,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) {
    AviLightCurtain_Msg msg ;
    
    bWasBuffered = bWasBuffered ;
    memset( &msg, 0, sizeof msg ) ;
    
    msg.uwTxId = AVI_LIGHT_CURTAIN_RESPONSE ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    msg.ucEvent = ucBsGetNextByte( pbsData ) ;
    vSetMessageTimeStamp( pCI, pbsData, &msg.TimeStamp, "Light Curtain Response" ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviLightCurtain_Msg() ) ;
}

void
vReportBufferedTransactionCountToClient(
    CommandInterface        *pCI
) {
    AviBufferedTransactionsReport_Msg msg ;
    memset( &msg, 0, sizeof msg ) ;
    msg.uwTxId = AVI_BUFFERED_TRANSACTIONS_REPORT ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    msg.ulNumberOfTransactions = pCI->ulBufferedTransactions ;
    msg.bBufferingOnCommFailureEnabled = pCI->bEnableBufferingOnCommFailure ;
    msg.bBufferingInProgress = pCI->ucBufferedTransactionMode ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, sizeof msg, pAviBufferedTransactionsReport_Msg() ) ; 
}

void
vProcessOutOfBandMessage(
    CommandInterface        *pCI,
    ByteString              *pbsMsg
) {
    AviTdp_Msg msg ;
    memset( &msg, 0, sizeof msg ) ;
    
    msg.uwTxId = AVI_TDP_RESPONSE ;
    msg.uwDeviceId = pCI->pCfg->uwDeviceId ;
    msg.uwDataLength = (UWORD) ulBsLength( pbsMsg ) ;
    vBsGetBytes( pbsMsg, ulBsLength( pbsMsg ), msg.ucTdpData ) ;
    vSendClientMessage( pCI, msg.uwTxId, &msg, 
        (size_t) ( msg.uwDataLength + sizeof msg.uwTxId + sizeof msg.uwDeviceId + sizeof msg.uwDataLength ),
        pAviTdp_Msg() ) ; 
}

void
vSetTimeStamp(
    TimeAndDate             *pTimeAndDate
) {
    struct tm tm ;
    CS_HIGHRES_TIME_T tNow ;
    time_t ttNow ;

    vCsGetHighResTime( &tNow ) ;
    ttNow = tNow.Seconds ;
    tm = *localtime( &ttNow ) ;

    pTimeAndDate->ucHour = (UCHAR) tm.tm_hour ;
    pTimeAndDate->ucMinute = (UCHAR) tm.tm_min ;
    pTimeAndDate->ucSecond = (UCHAR) tm.tm_sec ;
    pTimeAndDate->ucHundredths = (UCHAR) ( tNow.NanoSeconds / 10000000 ) ;
    pTimeAndDate->ucMonth = (UCHAR) ( tm.tm_mon + 1 ) ;
    pTimeAndDate->ucDay = (UCHAR) tm.tm_mday ;
    pTimeAndDate->ucYear = (UCHAR) ( tm.tm_year - 100 ) ;    
}
