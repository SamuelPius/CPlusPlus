#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_RfTransceiver.c - MPI6000 RF Transceiver Group functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains functions which implement the RF Transceiver
*   Command Group of the MPI6000 driver.
*
*+  Revision History:
*       09-May-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_groupinterface.h"
#include "mpi6000_rftransceiver.h"

#include "mpi6000_events.h"
#include "mpi6000_faults.h"

CHAR *
sRfTransceiverCommand(
    TemporaryMemory *pMemory,
    RfTransceiverCommand eRTC
) {
    CS_VALUE_MAP_BEGIN( mapRfTransceiverCommand )
        CS_VALUE_MAP( "SetTransmitAttenuation",                     RTC_SetTransmitAttenuation ),
        CS_VALUE_MAP( "GetTransmitAttenuation",                     RTC_GetTransmitAttenuation ),
        CS_VALUE_MAP( "SetReceiveAttenuation",                      RTC_SetReceiveAttenuation ),
        CS_VALUE_MAP( "GetReceiveAttenuation",                      RTC_GetReceiveAttenuation ),
        CS_VALUE_MAP( "SetRangeAdjust",                             RTC_SetRangeAdjust ),
        CS_VALUE_MAP( "GetRangeAdjust",                             RTC_GetRangeAdjust ),
        CS_VALUE_MAP( "SetProtocolParameters",                      RTC_SetProtocolParameters ),
        CS_VALUE_MAP( "GetProtocolParameters",                      RTC_GetProtocolParameters ),
        CS_VALUE_MAP( "SetFrequency",                               RTC_SetFrequency ),
        CS_VALUE_MAP( "GetFrequency",                               RTC_GetFrequency ),
        CS_VALUE_MAP( "GetFirmwareId",                              RTC_GetFirmwareId ),
        CS_VALUE_MAP( "GetStatus",                                  RTC_GetStatus ),
        CS_VALUE_MAP( "ThirteenMHzReferenceClockControl",           RTC_ThirteenMHzReferenceClockControl ),
        CS_VALUE_MAP( "ReferenceSynchronization",                   RTC_ReferenceSynchronization ),
        CS_VALUE_MAP( "Reset",                                      RTC_Reset ),

        CS_VALUE_MAP( "SetRfAttenuation",                           RTC_SetRfAttenuation ),
        CS_VALUE_MAP( "GetRfAttenuation",                           RTC_GetRfAttenuation ),
        CS_VALUE_MAP( "SetDataDetect",                              RTC_SetDataDetect ),
        CS_VALUE_MAP( "GetDataDetect",                              RTC_GetDataDetect ),
        CS_VALUE_MAP( "SetLineLoss",                                RTC_SetLineLoss ),
        CS_VALUE_MAP( "GetLineLoss",                                RTC_GetLineLoss ),
        CS_VALUE_MAP( "SetUpLinkSourceControl",                     RTC_SetUplinkSourceControl ),
        CS_VALUE_MAP( "GetUplinkSourceControl",                     RTC_GetUplinkSourceControl ),

        CS_VALUE_MAP( "SetFrequencyInMHz",                          RTC_SetFrequencyInMHz ),
        CS_VALUE_MAP( "GetFrequencyInMHz",                          RTC_GetFrequencyInMHz ),
    CS_VALUE_MAP_END

    return( sFormatConstant( pMemory, mapRfTransceiverCommand, (ULONGWORD) eRTC ) ) ;
}

CHAR *
sRfTransceiverResponse(
    TemporaryMemory *pMemory,
    RfTransceiverResponse eRTR
) {
    CS_VALUE_MAP_BEGIN( mapRfTransceiverResponse )
        CS_VALUE_MAP( "UnsolicitedAdcMaximumError",             RTR_UnsolicitedAdcMaximumError ),
    CS_VALUE_MAP_END

    return( sFormatResponseCode( pMemory, mapRfTransceiverResponse, (ULONGWORD) eRTR ) ) ;
}

/**************************************************************************************************
 *
 * Set Transmit Attenuation
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetTransmitAttenuationCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetTransmitAttenuationCommand, 5 )
        BS_BITFIELD( SetTransmitAttenuationCommand,     "Configuration ID",     ucConfiguration,        4,  -4 ),
        BS_BITFIELD( SetTransmitAttenuationCommand,     "Link ID",              ucLinkId,              15,  -1 ),
        BS_BITFIELD( SetTransmitAttenuationCommand,     "Source ID",            ucSourceId,            23,  -1 ),
        BS_BITFIELD( SetTransmitAttenuationCommand,     "Transmit Attenuation", ucTransmitAttenuation, 28,  -4 ),
        BS_BITFIELD( SetTransmitAttenuationCommand,     "Carriage Return",      ucCarriageReturn,      32,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetTransmitAttenuationCommand ) ;
}

BS_BITSTREAM_INFO *
pSetTransmitAttenuationResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetTransmitAttenuationResponse, 4 )
        BS_BITFIELD( SetTransmitAttenuationResponse,    "Configuration ID",     ucConfiguration,        4,  -4 ),
        BS_BITFIELD( SetTransmitAttenuationResponse,    "Link ID",              ucLinkId,              15,  -1 ),
        BS_BITFIELD( SetTransmitAttenuationResponse,    "Acknowledge",          ucAcknowledge,         16,  -8 ),
        BS_BITFIELD( SetTransmitAttenuationResponse,    "Carriage Return",      ucCarriageReturn,      24,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetTransmitAttenuationResponse ) ;
}

/**************************************************************************************************
 *
 * Get Transmit Attenuation
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetTransmitAttenuationCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetTransmitAttenuationCommand, 3 )
        BS_BITFIELD( GetTransmitAttenuationCommand,     "Configuration ID",     ucConfiguration,        4,  -4 ),
        BS_BITFIELD( GetTransmitAttenuationCommand,     "Link ID",              ucLinkId,              15,  -1 ),
        BS_BITFIELD( GetTransmitAttenuationCommand,     "Carriage Return",      ucCarriageReturn,      16,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetTransmitAttenuationCommand ) ;
}

BS_BITSTREAM_INFO *
pGetTransmitAttenuationResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetTransmitAttenuationResponse, 6 )
        BS_BITFIELD( GetTransmitAttenuationResponse,    "Configuration ID",     ucConfiguration,        4,  -4 ),
        BS_BITFIELD( GetTransmitAttenuationResponse,    "Link ID",              ucLinkId,              15,  -1 ),
        BS_BITFIELD( GetTransmitAttenuationResponse,    "Acknowledge",          ucAcknowledge,         16,  -8 ),
        BS_BITFIELD( GetTransmitAttenuationResponse,    "Source ID",            ucSourceId,            31,  -1 ),
        BS_BITFIELD( GetTransmitAttenuationResponse,    "Transmit Attenuation", ucTransmitAttenuation, 36,  -4 ),
        BS_BITFIELD( GetTransmitAttenuationResponse,    "Carriage Return",      ucCarriageReturn,      40,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetTransmitAttenuationResponse ) ;
}

/**************************************************************************************************
 *
 * Set Receive Attenuation
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetReceiveAttenuationCommand( void ) {
 
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetReceiveAttenuationCommand, 3 )
        BS_BITFIELD( SetReceiveAttenuationCommand,     "Configuration ID",     ucConfiguration,        4,  -4 ),
        BS_BITFIELD( SetReceiveAttenuationCommand,     "Receive Attenuation",  ucReceiveAttenuation,  12,  -4 ),
        BS_BITFIELD( SetReceiveAttenuationCommand,     "Carriage Return",      ucCarriageReturn,      16,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetReceiveAttenuationCommand ) ;
}

BS_BITSTREAM_INFO *
pSetReceiveAttenuationResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetReceiveAttenuationResponse, 3 )
        BS_BITFIELD( SetReceiveAttenuationResponse,     "Configuration ID",     ucConfiguration,        4,  -4 ),
        BS_BITFIELD( SetReceiveAttenuationResponse,     "Acknowledge",          ucAcknowledge,          8,  -8 ),
        BS_BITFIELD( SetReceiveAttenuationResponse,     "Carriage Return",      ucCarriageReturn,      16,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetReceiveAttenuationResponse ) ;
}

/**************************************************************************************************
 *
 * Get Receive Attenuation
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetReceiveAttenuationCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetReceiveAttenuationCommand, 2 )
        BS_BITFIELD( SetTransmitAttenuationCommand,     "Configuration ID",     ucConfiguration,        4,  -4 ),
        BS_BITFIELD( SetTransmitAttenuationCommand,     "Carriage Return",      ucCarriageReturn,       8,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetReceiveAttenuationCommand ) ;
}

BS_BITSTREAM_INFO *
pGetReceiveAttenuationResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetReceiveAttenuationResponse, 4 )
        BS_BITFIELD( GetReceiveAttenuationResponse,     "Configuration ID",     ucConfiguration,        4,  -4 ),
        BS_BITFIELD( GetReceiveAttenuationResponse,     "Acknowledge",          ucAcknowledge,          8,  -8 ),
        BS_BITFIELD( GetReceiveAttenuationResponse,     "Receive Attenuation",  ucReceiveAttenuation,  20,  -4 ),
        BS_BITFIELD( GetReceiveAttenuationResponse,     "Carriage Return",      ucCarriageReturn,      24,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetReceiveAttenuationResponse ) ;
}

/**************************************************************************************************
 *
 * Set Range Adjust
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetRangeAdjustCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetRangeAdjustCommand, 5 )
        BS_BITFIELD( SetRangeAdjustCommand,             "Configuration ID",     ucConfiguration,        4,  -4 ),
        BS_BITFIELD( SetRangeAdjustCommand,             "DAC ID",               ucDacId,               14,  -1 ),
        BS_BITFIELD( SetRangeAdjustCommand,             "Range Adjust Enable",  bRangeAdjustEnable,    15,  -1 ),
        BS_BITFIELD( SetRangeAdjustCommand,             "Range Adjust",         uwRangeAdjust,         22, -10 ),
        BS_BITFIELD( SetRangeAdjustCommand,             "Carriage Return",      ucCarriageReturn,      32,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetRangeAdjustCommand ) ;
}

BS_BITSTREAM_INFO *
pSetRangeAdjustResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetRangeAdjustResponse, 4 )
        BS_BITFIELD( SetRangeAdjustResponse,            "Configuration ID",     ucConfiguration,        4,  -4 ),
        BS_BITFIELD( SetRangeAdjustResponse,            "DAC ID",               ucDacId,               14,  -1 ),
        BS_BITFIELD( SetRangeAdjustResponse,            "Acknowledge",          ucAcknowledge,         16,  -8 ),
        BS_BITFIELD( SetRangeAdjustResponse,            "Carriage Return",      ucCarriageReturn,      24,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetRangeAdjustResponse ) ;
}

/**************************************************************************************************
 *
 * Get Range Adjust
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetRangeAdjustCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetRangeAdjustCommand, 3 )
        BS_BITFIELD( GetRangeAdjustCommand,             "Configuration ID",     ucConfiguration,        4,  -4 ),
        BS_BITFIELD( GetRangeAdjustCommand,             "DAC ID",               ucDacId,               14,  -1 ),
        BS_BITFIELD( GetRangeAdjustCommand,             "Carriage Return",      ucCarriageReturn,      16,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetRangeAdjustCommand ) ;
}

BS_BITSTREAM_INFO *
pGetRangeAdjustResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetRangeAdjustResponse, 6 )
        BS_BITFIELD( GetRangeAdjustResponse,            "Configuration ID",     ucConfiguration,        4,  -4 ),
        BS_BITFIELD( GetRangeAdjustResponse,            "Acknowledge",          ucAcknowledge,          8,  -8 ),
        BS_BITFIELD( GetRangeAdjustResponse,            "DAC ID",               ucDacId,               22,  -1 ),
        BS_BITFIELD( GetRangeAdjustResponse,            "Range Adjust Enable",  bRangeAdjustEnable,    23,  -1 ),
        BS_BITFIELD( GetRangeAdjustResponse,            "Range Adjust",         uwRangeAdjust,         30, -10 ),
        BS_BITFIELD( GetRangeAdjustResponse,            "Carriage Return",      ucCarriageReturn,      40,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetRangeAdjustResponse ) ;
}

/**************************************************************************************************
 *
 * Get Protocol Parameters
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetProtocolParametersCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetProtocolParametersCommand, 2 )
        BS_BITFIELD( GetProtocolParametersCommand,     "Configuration ID",     ucConfiguration,         4,  -4 ),
        BS_BITFIELD( GetProtocolParametersCommand,     "Carriage Return",      ucCarriageReturn,        8,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetProtocolParametersCommand ) ;
}

BS_BITSTREAM_INFO *
pGetProtocolParametersResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetProtocolParametersResponse, 6 )
        BS_BITFIELD( GetProtocolParametersResponse,     "Configuration ID",     ucConfiguration,        4,  -4 ),
        BS_BITFIELD( GetProtocolParametersResponse,     "Protocol",             ucProtocol,            12,  -4 ),
        BS_BITFIELD( GetProtocolParametersResponse,     "Acknowledge",          ucAcknowledge,         16,  -8 ),
        
        BS_BITFIELD( GetProtocolParametersResponse,     "Modulation Filter",    ucModulationFilter,    24,  -2 ),
        BS_BITFIELD( GetProtocolParametersResponse,     "Configuration Enable", bConfigEnable,         26,  -1 ),
        BS_BITFIELD( GetProtocolParametersResponse,     "DOM Level",            ucDomLevel,            29,  -3 ),

        BS_BITFIELD( GetProtocolParametersResponse,     "RF Receiver Enable",   bRfReceiverEnable,     32,  -1 ),
        BS_BITFIELD( GetProtocolParametersResponse,     "Base Band Receiver",   ucBaseBandReceiver,    34,  -2 ),
        BS_BITFIELD( GetProtocolParametersResponse,     "Snubber Enable",       bSnubberEnable,        38,  -1 ),

        BS_BITFIELD( GetProtocolParametersResponse,     "Carriage Return",      ucCarriageReturn,      40,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetProtocolParametersResponse ) ;
}

/**************************************************************************************************
 *
 * Set Frequency
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetFrequencyCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetFrequencyCommand, 4 )
        BS_BITFIELD( SetFrequencyCommand,               "Source",               ucSource,               7,  -1 ),
        BS_BITFIELD( SetFrequencyCommand,               "A Counter",            ucACounter,            11,  -5 ),
        BS_BITFIELD( SetFrequencyCommand,               "B Counter",            ucBCounter,            22,  -2 ),
        BS_BITFIELD( SetFrequencyCommand,               "Carriage Return",      ucCarriageReturn,      24,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetFrequencyCommand ) ;
}

BS_BITSTREAM_INFO *
pSetFrequencyResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetFrequencyResponse, 3 )
        BS_BITFIELD( SetFrequencyResponse,              "Source",               ucSource,               7,  -1 ),
        BS_BITFIELD( SetFrequencyResponse,              "Acknowledge",          ucAcknowledge,          8,  -8 ),
        BS_BITFIELD( SetFrequencyResponse,              "Carriage Return",      ucCarriageReturn,      16,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetFrequencyResponse ) ;
}

/**************************************************************************************************
 *
 * Get Frequency
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetFrequencyCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetFrequencyCommand, 2 )
        BS_BITFIELD( GetFrequencyCommand,               "Source",               ucSource,               7,  -1 ),
        BS_BITFIELD( GetFrequencyCommand,               "Carriage Return",      ucCarriageReturn,       8,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetFrequencyCommand ) ;
}

BS_BITSTREAM_INFO *
pGetFrequencyResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetFrequencyResponse, 5 )
        BS_BITFIELD( GetFrequencyResponse,              "Source",               ucSource,               7,  -1 ),
        BS_BITFIELD( GetFrequencyResponse,              "Acknowledge",          ucAcknowledge,          8,  -8 ),
        BS_BITFIELD( GetFrequencyResponse,              "A Counter",            ucACounter,            19,  -5 ),
        BS_BITFIELD( GetFrequencyResponse,              "B Counter",            ucBCounter,            30,  -2 ),
        BS_BITFIELD( GetFrequencyResponse,              "Carriage Return",      ucCarriageReturn,      32,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetFrequencyResponse ) ;
}

/**************************************************************************************************
 *
 * Get Firmware ID
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetFirmwareIdCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetFirmwareIdCommand, 1 )
        BS_BITFIELD( GetFirmwareIdCommand,              "Carriage Return",      ucCarriageReturn,       0,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetFirmwareIdCommand ) ;
}

BS_BITSTREAM_INFO *
pGetFirmwareIdResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetFirmwareIdResponse, 6 )
        BS_BITFIELD( GetFirmwareIdResponse,             "Acknowledge",          ucAcknowledge,          0,  -8 ),
        BS_BITFIELD( GetFirmwareIdResponse,             "Firmware ID",          ulFirmwareId,           8, -32 ),
        BS_BITFIELD( GetFirmwareIdResponse,             "Carriage Return",      ucCarriageReturn,      40,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetFirmwareIdResponse ) ;
}
/**************************************************************************************************
 *
 * Get Status
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetRfTransceiverStatusCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetRfTransceiverStatusCommand, 1 )
        BS_BITFIELD( GetRfTransceiverStatusCommand,     "Carriage Return",      ucCarriageReturn,       0,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetRfTransceiverStatusCommand ) ;
}

BS_BITSTREAM_INFO *
pGetRfTransceiverStatusResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetRfTransceiverStatusResponse, 4 )
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "Acknowledge",          ucAcknowledge,          0,  -8 ),
        
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "DOM DAC Min Fault",    bDomDacMinFault,        8,  -1 ),
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "DOM DAC Max Fault",    bDomDacMaxFault,        9,  -1 ),
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "Attn DAC 2 Min Fault", bAttnDac2MinFault,     10,  -1 ),
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "Attn DAC 2 Max Fault", bAttnDac2MaxFault,     11,  -1 ),
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "Attn DAC 1 Min Fault", bAttnDac1MinFault,     12,  -1 ),
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "Attn DAC 1 Max Fault", bAttnDac1MaxFault,     13,  -1 ),
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "ADC Min Fault",        bAdcMinFault,          14,  -1 ),
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "ADC Max Fault",        bAdcMaxFault,          15,  -1 ),
        
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "Reset Complete",       bResetComplete,        16,  -1 ),
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "Power Supply Fault",   bPowerSupplyFault,     17,  -1 ),
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "13 MHz Control",       b13MHzControl,         20,  -1 ),
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "Calibrated Flag",      bCalibratedFlag,       21,  -1 ),
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "Source 2 Unlocked Fault", bSource2UnlockedFault, 22,  -1 ),
        BS_BITFIELD( GetRfTransceiverStatusResponse,    "Source 1 Unlocked Fault", bSource1UnlockedFault, 23,  -1 ),

        BS_BITFIELD( GetRfTransceiverStatusResponse,    "Carriage Return",      ucCarriageReturn,      24,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetRfTransceiverStatusResponse ) ;
}

/**************************************************************************************************
 *
 * 13 MHZ Reference Clock Control
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
p13MHzReferenceClockCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstream13MHzReferenceClockCommand, 2 )
        BS_BITFIELD( _13MHzReferenceClockCommand,       "Enable",               bEnable,                7,  -1 ),
        BS_BITFIELD( _13MHzReferenceClockCommand,       "Carriage Return",      ucCarriageReturn,       8,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstream13MHzReferenceClockCommand ) ;
}

BS_BITSTREAM_INFO *
p13MHzReferenceClockResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstream13MHzReferenceClockResponse, 2 )
        BS_BITFIELD( _13MHzReferenceClockResponse,      "Acknowledge",          ucAcknowledge,          0,  -8 ),
        BS_BITFIELD( _13MHzReferenceClockResponse,      "Carriage Return",      ucCarriageReturn,       8,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstream13MHzReferenceClockResponse ) ;
}

/**************************************************************************************************
 *
 * Reference Synchronization
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pReferenceSynchronizationCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamReferenceSynchronizationCommand, 4 )
        BS_BITFIELD( ReferenceSynchronizationCommand,   "Increment Flag",       bIncrement,             7,  -1 ),
        BS_BITFIELD( ReferenceSynchronizationCommand,   "Delta",                ucDelta,               12,  -4 ),
        BS_BITFIELD( ReferenceSynchronizationCommand,   "Store To NVRAM",       bStoreToNvRam,         23,  -1 ),
        BS_BITFIELD( ReferenceSynchronizationCommand,   "Carriage Return",      ucCarriageReturn,      24,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamReferenceSynchronizationCommand ) ;
}

BS_BITSTREAM_INFO *
pReferenceSynchronizationResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamReferenceSynchronizationResponse, 3 )
        BS_BITFIELD( ReferenceSynchronizationResponse,  "Increment Flag",       bIncrement,             7,  -1 ),
        BS_BITFIELD( ReferenceSynchronizationResponse,  "Acknowledge",          ucAcknowledge,          8,  -8 ),
        BS_BITFIELD( ReferenceSynchronizationResponse,  "Carriage Return",      ucCarriageReturn,      16,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamReferenceSynchronizationResponse ) ;
}

/**************************************************************************************************
 *
 * Reset RF Transceiver
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pResetRfTransceiverCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamResetRfTransceiverCommand, 3 )
        BS_BITFIELD( ResetRfTransceiverCommand,         "Reset Control Word",   uwResetControlWord,     0, -16 ),
        BS_BITFIELD( ResetRfTransceiverCommand,         "Carriage Return",      ucCarriageReturn,      16,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamResetRfTransceiverCommand ) ;
}

BS_BITSTREAM_INFO *
pResetRfTransceiverResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamResetRfTransceiverResponse, 2 )
        BS_BITFIELD( ResetRfTransceiverResponse,        "Acknowledge",          ucAcknowledge,          0,  -8 ),
        BS_BITFIELD( ResetRfTransceiverResponse,        "Carriage Return",      ucCarriageReturn,       8,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamResetRfTransceiverResponse ) ;
}

/**************************************************************************************************
 *
 * Get RF Transceiver Interface Status Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetRfTransceiverInterfaceStatusResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetRfTransceiverInterfaceStatusResponse, 4 )
        BS_BITFIELD( GetRfTransceiverInterfaceStatusResponse,      "Module Number",                        uwModuleNumber,                 0,  -16 ),
        BS_BITFIELD( GetRfTransceiverInterfaceStatusResponse,      "Error Number",                         uwErrorNumber,                 16,  -16 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetRfTransceiverInterfaceStatusResponse ) ;
}

/**************************************************************************************************
 *
 * Set RF Attenuation
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetRfAttenuationCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetRfAttenuationCommand, 3 )
        BS_BITFIELD( SetRfAttenuationCommand,               "Protocol",             ucProtocol,                 0,  -4 ),
        BS_BITFIELD( SetRfAttenuationCommand,               "Downlink Attenuation", ucDownlinkAttenuation,      8,  -4 ),
        BS_BITFIELD( SetRfAttenuationCommand,               "Uplink Attenuation",   ucUplinkAttenuation,       12,  -4 ),
        BS_BITFIELD( SetRfAttenuationCommand,               "Carriage Return",      ucCarriageReturn,          16,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetRfAttenuationCommand ) ;
}

BS_BITSTREAM_INFO *
pSetRfAttenuationResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetRfAttenuationResponse, 3 )
        BS_BITFIELD( SetRfAttenuationResponse,              "Protocol",             ucProtocol,                 0,  -4 ),
        BS_BITFIELD( SetRfAttenuationResponse,              "Acknowledge",          ucAcknowledge,              8,  -8 ),
        BS_BITFIELD( SetRfAttenuationResponse,              "Carriage Return",      ucCarriageReturn,          16,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetRfAttenuationResponse ) ;
}

/**************************************************************************************************
 *
 * Get RF Attenuation
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetRfAttenuationCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetRfAttenuationCommand, 2 )
        BS_BITFIELD( GetRfAttenuationCommand,               "Protocol",             ucProtocol,                 0,  -4 ),
        BS_BITFIELD( GetRfAttenuationCommand,               "Carriage Return",      ucCarriageReturn,           8,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetRfAttenuationCommand ) ;
}

BS_BITSTREAM_INFO *
pGetRfAttenuationResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetRfAttenuationResponse, 4 )
        BS_BITFIELD( GetRfAttenuationResponse,              "Protocol",             ucProtocol,                 0,  -4 ),
        BS_BITFIELD( GetRfAttenuationResponse,              "Downlink Attenuation", ucDownlinkAttenuation,      8,  -4 ),
        BS_BITFIELD( GetRfAttenuationResponse,              "Uplink Attenuation",   ucUplinkAttenuation,       12,  -4 ),
        BS_BITFIELD( GetRfAttenuationResponse,              "Acknowledge",          ucAcknowledge,             16,  -8 ),
        BS_BITFIELD( GetRfAttenuationResponse,              "Carriage Return",      ucCarriageReturn,          24,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetRfAttenuationResponse ) ;
}

/**************************************************************************************************
 *
 * Set Data Detect
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetDataDetectCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetDataDetectCommand, 3 )
        BS_BITFIELD( SetDataDetectCommand,                  "Protocol",             ucProtocol,                 0,  -4 ),
        BS_BITFIELD( SetDataDetectCommand,                  "Data Detect Value",    ucDataDetectValue,          8,  -8 ),
        BS_BITFIELD( SetDataDetectCommand,                  "Carriage Return",      ucCarriageReturn,          16,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetDataDetectCommand ) ;
}

BS_BITSTREAM_INFO *
pSetDataDetectResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetDataDetectResponse, 3 )
        BS_BITFIELD( SetDataDetectResponse,                 "Protocol",             ucProtocol,                 0,  -4 ),
        BS_BITFIELD( SetDataDetectResponse,                 "Acknowledge",          ucAcknowledge,              8,  -8 ),
        BS_BITFIELD( SetDataDetectResponse,                 "Carriage Return",      ucCarriageReturn,          16,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetDataDetectResponse ) ;
}

/**************************************************************************************************
 *
 * Get Data Detect
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetDataDetectCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetDataDetectCommand, 2 )
        BS_BITFIELD( GetDataDetectCommand,                  "Protocol",             ucProtocol,                 0,  -4 ),
        BS_BITFIELD( GetDataDetectCommand,                  "Carriage Return",      ucCarriageReturn,           8,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetDataDetectCommand ) ;
}

BS_BITSTREAM_INFO *
pGetDataDetectResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetDataDetectResponse, 4 )
        BS_BITFIELD( GetDataDetectResponse,                 "Protocol",             ucProtocol,                 0,  -4 ),
        BS_BITFIELD( GetDataDetectResponse,                 "Data Detect Value",    ucDataDetectValue,          8,  -8 ),
        BS_BITFIELD( GetDataDetectResponse,                 "Acknowledge",          ucAcknowledge,             16,  -8 ),
        BS_BITFIELD( GetDataDetectResponse,                 "Carriage Return",      ucCarriageReturn,          24,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetDataDetectResponse ) ;
}

/**************************************************************************************************
 *
 * Set Line Loss
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetLineLossCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetLineLossCommand, 2 )
        BS_BITFIELD( SetLineLossCommand,                    "Line Loss Value",      ucLineLossValue,            0,  -8 ),
        BS_BITFIELD( SetLineLossCommand,                    "Carriage Return",      ucCarriageReturn,           8,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetLineLossCommand ) ;
}

BS_BITSTREAM_INFO *
pSetLineLossResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetLineLossResponse, 2 )
        BS_BITFIELD( SetLineLossResponse,                   "Acknowledge",          ucAcknowledge,              0,  -8 ),
        BS_BITFIELD( SetLineLossResponse,                   "Carriage Return",      ucCarriageReturn,           8,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetLineLossResponse ) ;
}

/**************************************************************************************************
 *
 * Get Line Loss
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetLineLossCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetLineLossCommand, 1 )
        BS_BITFIELD( GetLineLossCommand,                    "Carriage Return",      ucCarriageReturn,           0,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetLineLossCommand ) ;
}

BS_BITSTREAM_INFO *
pGetLineLossResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetLineLossResponse, 3 )
        BS_BITFIELD( GetLineLossResponse,                   "Line Loss Value",      ucLineLossValue,            0,  -8 ),
        BS_BITFIELD( GetLineLossResponse,                   "Acknowledge",          ucAcknowledge,              8,  -8 ),
        BS_BITFIELD( GetLineLossResponse,                   "Carriage Return",      ucCarriageReturn,          16,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetLineLossResponse ) ;
}

/**************************************************************************************************
 *
 * Set Uplink Source Control
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetUplinkSourceControlCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetUplinkSourceControlCommand, 2 )
        BS_BITFIELD( SetUplinkSourceControlCommand,         "Protocol",             ucProtocol,            0,  -4 ),
        BS_BITFIELD( SetUplinkSourceControlCommand,         "Control",              ucControl,             4,  -4 ),
        BS_BITFIELD( SetUplinkSourceControlCommand,         "Carriage Return",      ucCarriageReturn,      8,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetUplinkSourceControlCommand ) ;
}

BS_BITSTREAM_INFO *
pSetUplinkSourceControlResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetUplinkSourceControlResponse, 3 )
        BS_BITFIELD( SetUplinkSourceControlResponse,        "Protocol",             ucProtocol,            0,  -4 ),
        BS_BITFIELD( SetUplinkSourceControlResponse,        "Acknowledge",          ucAcknowledge,         8,  -8 ),
        BS_BITFIELD( SetUplinkSourceControlResponse,        "Carriage Return",      ucCarriageReturn,     16,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetUplinkSourceControlResponse ) ;
}

/**************************************************************************************************
 *
 * Get Uplink Source Control
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetUplinkSourceControlCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetUplinkSourceControlCommand, 2 )
        BS_BITFIELD( GetUplinkSourceControlResponse,        "Protocol",             ucProtocol,            0,  -4 ),
        BS_BITFIELD( GetUplinkSourceControlResponse,        "Carriage Return",      ucCarriageReturn,      8,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetUplinkSourceControlCommand ) ;
}

BS_BITSTREAM_INFO *
pGetUplinkSourceControlResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetUplinkSourceControlResponse, 3 )
        BS_BITFIELD( GetUplinkSourceControlResponse,        "Protocol",             ucProtocol,            0,  -4 ),
        BS_BITFIELD( GetUplinkSourceControlResponse,        "Control",              ucControl,             4,  -4 ),
        BS_BITFIELD( GetUplinkSourceControlResponse,        "Acknowledge",          ucAcknowledge,         8,  -8 ),
        BS_BITFIELD( GetUplinkSourceControlResponse,        "Carriage Return",      ucCarriageReturn,     16,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetUplinkSourceControlResponse ) ;
}

/**************************************************************************************************
 *
 * Set Frequency In MHz Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetFrequencyInMHzCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetFrequencyInMHzCommand, 4 )
        BS_BITFIELD( SetFrequencyInMHzCommand,              "Source",               ucSource,              7,  -1 ),
        BS_BITFIELD( SetFrequencyInMHzCommand,              "Frequency Control",    uwFrequencyControl,    8,  -16 ),
        BS_BITFIELD( SetFrequencyInMHzCommand,              "Carriage Return",      ucCarriageReturn,     24,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetFrequencyInMHzCommand ) ;
}

/**************************************************************************************************
 *
 * Get Frequency In MHz Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetFrequencyInMHzCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetFrequencyInMHzCommand, 2 )
        BS_BITFIELD( GetFrequencyInMHzCommand,              "Source",               ucSource,              7,  -1 ),
        BS_BITFIELD( GetFrequencyInMHzCommand,              "Carriage Return",      ucCarriageReturn,      8,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetFrequencyInMHzCommand ) ;
}

/**************************************************************************************************
 *
 * Get Frequency In MHz Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetFrequencyInMHzResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetFrequencyInMHzResponse, 5 )
        BS_BITFIELD( GetFrequencyInMHzResponse,             "Source",               ucSource,              7,  -1 ),
        BS_BITFIELD( GetFrequencyInMHzResponse,             "Frequency Control",    uwFrequencyControl,    8,  -16 ),
        BS_BITFIELD( GetFrequencyInMHzResponse,             "Acknowledge",          ucAcknowledge,        24,  -8 ),
        BS_BITFIELD( GetFrequencyInMHzResponse,             "Carriage Return",      ucCarriageReturn,     32,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetFrequencyInMHzResponse ) ;
}



void
vInterpretStatusMessage(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    ByteString              *pbsMsg
) {
    GetRfTransceiverStatusResponse  StatusMsg ; 
    pCGI = pCGI ;
    if ( bUnpackGroupMessageBitStream( pCI, pGetRfTransceiverStatusResponse(), pbsMsg, &StatusMsg, sizeof StatusMsg ) ) {
        /* The GetDiagnosticStatus message is used to status the reader */
    }
}

void
vRequestFrequency(
    CommandInterface        *pCI,
    UCHAR                   ucSource
) {
    GetFrequencyCommand command ;
    command.ucSource = ucSource ;
    command.ucCarriageReturn = 13 ;
    vPackAndSendCommand( pCI, CGI_RfTransceiver, RTC_GetFrequency, &command, pGetFrequencyCommand() ) ;
}

void
vSendFrequency(
    CommandInterface        *pCI,
    UCHAR                   ucSource,
    UCHAR                   ucACounter,
    UCHAR                   ucBCounter
) {
    SetFrequencyCommand command ;
    command.ucSource = ucSource ;
    command.ucACounter = ucACounter ;
    command.ucBCounter = ucBCounter ;
    command.ucCarriageReturn = 13 ;
    vPackAndSendCommand( pCI, CGI_RfTransceiver, RTC_SetFrequency, &command, pSetFrequencyCommand() ) ;
}

void
vSendRfAttenuation(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UCHAR                   ucUplinkAttenuation,
    UCHAR                   ucDownlinkAttenuation
) {
    SetRfAttenuationCommand command ;
    command.ucProtocol = ucProtocol ;
    command.ucUplinkAttenuation = ucUplinkAttenuation ;
    command.ucDownlinkAttenuation = ucDownlinkAttenuation ;
    command.ucCarriageReturn = 13 ;
    vPackAndSendCommand( pCI, CGI_RfTransceiver, RTC_SetRfAttenuation, &command, pSetRfAttenuationCommand() ) ;
}

void
vSendGetRfAttenuationCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol
) {
    GetRfAttenuationCommand command ;
    command.ucProtocol = ucProtocol ;
    command.ucCarriageReturn = 13 ;
    vPackAndSendCommand( pCI, CGI_RfTransceiver, RTC_GetRfAttenuation, &command, pGetRfAttenuationCommand() ) ;
}

void
vSendDataDetect(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UCHAR                   ucDataDetectValue
) {
    SetDataDetectCommand command ;
    command.ucProtocol = ucProtocol ;
    command.ucDataDetectValue = ucDataDetectValue ;
    command.ucCarriageReturn = 13 ;
    vPackAndSendCommand( pCI, CGI_RfTransceiver, RTC_SetDataDetect, &command, pSetDataDetectCommand() ) ;
}

void
vSendGetDataDetectCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol
) {
    GetDataDetectCommand command ;
    command.ucProtocol = ucProtocol ;
    command.ucCarriageReturn = 13 ;
    vPackAndSendCommand( pCI, CGI_RfTransceiver, RTC_GetDataDetect, &command, pGetDataDetectCommand() ) ;
}

void
vSendLineLoss(
    CommandInterface        *pCI,
    UCHAR                   ucLineLoss
) {
    SetLineLossCommand command ;
    command.ucLineLossValue = ucLineLoss ;
    command.ucCarriageReturn = 13 ;
    vPackAndSendCommand( pCI, CGI_RfTransceiver, RTC_SetLineLoss, &command, pSetLineLossCommand() ) ;
}

void
vSendGetLineLossCommand(
    CommandInterface        *pCI
) {
    GetLineLossCommand command ;
    command.ucCarriageReturn = 13 ;
    vPackAndSendCommand( pCI, CGI_RfTransceiver, RTC_GetLineLoss, &command, pGetLineLossCommand() ) ;
}

void
vSendUplinkSourceControl(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UCHAR                   ucControl
) {
    SetUplinkSourceControlCommand command ;
    command.ucProtocol = ucProtocol ;
    command.ucControl = ucControl ;
    command.ucCarriageReturn = 13 ;
    vPackAndSendCommand( pCI, CGI_RfTransceiver, RTC_SetUplinkSourceControl, &command, pSetUplinkSourceControlCommand() ) ;
}

void
vSendSetFrequencyInMHzCommand(
    CommandInterface        *pCI,
    UCHAR                   ucSource,
    UWORD                   uwFrequencyControl
) {
    SetFrequencyInMHzCommand command ;
    command.ucSource = ucSource ;
    command.uwFrequencyControl = uwFrequencyControl ;
    command.ucCarriageReturn = 13 ;
    vPackAndSendCommand( pCI, CGI_RfTransceiver, RTC_SetFrequencyInMHz, &command, pSetFrequencyInMHzCommand() ) ;
}

void
vSendGetFrequencyInMHzCommand(
    CommandInterface        *pCI,
    UCHAR                   ucSource
) {
    GetFrequencyInMHzCommand command ;
    command.ucSource = ucSource ;
    command.ucCarriageReturn = 13 ;
    vPackAndSendCommand( pCI, CGI_RfTransceiver, RTC_GetFrequencyInMHz, &command, pGetFrequencyInMHzCommand() ) ;
}


void
vRequestRfTransceiverStatus(
    CommandInterface        *pCI
) {
    GetRfTransceiverStatusCommand command ;
    command.ucCarriageReturn = 13 ;
    vPackAndSendCommand( pCI, CGI_RfTransceiver, RTC_GetStatus, &command, pGetRfTransceiverStatusCommand() ) ;
}

void
vReportConfigurationDifference(
    CommandInterface        *pCI,
    CHAR                    *sText
) {
    pCI->bConfigurationIsDifferent = TRUE ;
    if ( pCI->bLogActivity ) {
        CS_LPRINTF( "Configuration difference detected in %s.\n", sText ) ;
    }
}


UWORD
uwRfTransceiverGroupHandler(
    void                    *pvCGI,
    CommandMessageHeader    *pHdr,
    ByteString              *pbsData
) {
    CommandGroupInterface *pCGI = pvCGI ;
    CommandInterface *pCI = pCGI->pvCommandInterface ;
    UWORD uwCommandCode ;
    UWORD uwResponseCode ;
    UWORD uwResponseFlags = 0 ;
    /*
     * All responses from this group use a 16 bit response code.
     */
    uwResponseCode = uwBsGetNextInt16( pbsData ) ;
    /*
     * Unsolicited Status 
     */
    if ( pHdr->eCommandType & SCT_UnsolicitedStatus ) {
        switch ( uwResponseCode ) {
            default : {
                vHandleCommonUnsolicitedResponses( pCI, pCGI, uwResponseCode, pbsData ) ;
                break ;
            }
        }
    }
    else {
        /*
         * Response message received 
         */
        switch ( uwResponseCode ) {
            case GIR_SynchronousCommandComplete :
            case GIR_AsynchronousSubCommandError :
            case GIR_AsynchronousCommandComplete :  { 
                vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                uwCommandCode = ucBsGetNextByte( pbsData ) ;
                switch ( uwCommandCode ) {            
                    case RTC_SetTransmitAttenuation : {
                        break ;
                    }
                    case RTC_GetTransmitAttenuation : {
                        GetTransmitAttenuationResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetTransmitAttenuationResponse(), pbsData, &response, sizeof response ) ) {
                        }
                        break ;
                    }
                    case RTC_SetReceiveAttenuation : {
                        break ;
                    }
                    case RTC_GetReceiveAttenuation : {
                        GetReceiveAttenuationResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetReceiveAttenuationResponse(), pbsData, &response, sizeof response ) ) {
                        }
                        break ;
                    }
                    case RTC_SetRangeAdjust : {
                        break ;
                    }
                    case RTC_GetRangeAdjust : {
                        break ;
                    }
                    case RTC_SetProtocolParameters : {
                        break ;
                    }
                    case RTC_GetProtocolParameters : {
                        break ;
                    }
                    case RTC_SetFrequency : {
                        break ;
                    }
                    case RTC_GetFrequency : {
                        GetFrequencyResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetFrequencyResponse(), pbsData, &response, sizeof response ) ) {
                            if ( response.ucSource == 0 ) {
                                if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                    if ( response.ucACounter != pCI->pCfg->ucSource1ACounter ) {
                                        vReportConfigurationDifference( pCI, "Source 1A Counter" ) ;
                                    }
                                    if ( response.ucBCounter != pCI->pCfg->ucSource1BCounter ) {
                                        vReportConfigurationDifference( pCI, "Source 1B Counter" ) ;
                                    }
                                }
                            }
                            else if ( response.ucSource == 1 ) {
                                if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                    if ( response.ucACounter != pCI->pCfg->ucSource2ACounter ) {
                                        vReportConfigurationDifference( pCI, "Source 2A Counter" ) ;
                                    }
                                    if ( response.ucBCounter != pCI->pCfg->ucSource2BCounter ) {
                                        vReportConfigurationDifference( pCI, "Source 2B Counter" ) ;
                                    }
                                }
                            }
                        }
                        break ;
                    }
                    case RTC_GetFirmwareId : {
                        GetFirmwareIdResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetFirmwareIdResponse(), pbsData, &response, sizeof response ) ) {                        
                        }
                        break ;
                    }
                    case RTC_GetStatus : {
                        vInterpretStatusMessage( pCI, pCGI, pbsData ) ;
                        vDeclareOperationalEvent( pCI, OpEvent_RfTransceiverStatusReported ) ;
                        break ;
                    }
                    case RTC_ThirteenMHzReferenceClockControl : {
                        break ;
                    }
                    case RTC_ReferenceSynchronization : {
                        break ;
                    }
                    case RTC_Reset : {
                        break ;
                    }
                    
                    case RTC_SetRfAttenuation : {
                        SetRfAttenuationResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pSetRfAttenuationResponse(), pbsData, &response, sizeof response ) ) {
                        }
                        break ;
                    }
                    case RTC_GetRfAttenuation : {
                        GetRfAttenuationResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetRfAttenuationResponse(), pbsData, &response, sizeof response ) ) {
                            switch ( response.ucProtocol ) {
                                case Allegro_Protocol : {
                                    if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                        if ( response.ucUplinkAttenuation != pCI->pCfg->ucAllegroUplinkAttenuation ) {
                                            vReportConfigurationDifference( pCI, "Allegro Uplink Attenuation" ) ;
                                        }
                                        if ( response.ucDownlinkAttenuation != pCI->pCfg->ucAllegroDownlinkAttenuation ) {
                                            vReportConfigurationDifference( pCI, "Allegro Downlink Attenuation" ) ;
                                        }
                                    }
                                    break ;
                                }
                                case SeGo_Protocol : {
                                    if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                        if ( response.ucUplinkAttenuation != pCI->pCfg->ucSeGoUplinkAttenuation ) {
                                            vReportConfigurationDifference( pCI, "SeGo Uplink Attenuation" ) ;
                                        }
                                        if ( response.ucDownlinkAttenuation != pCI->pCfg->ucSeGoDownlinkAttenuation ) {
                                            vReportConfigurationDifference( pCI, "SeGo Downlink Attenuation" ) ;
                                        }
                                    }
                                    break ;
                                }
                                case Iag_Protocol : {
                                    if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                        if ( response.ucUplinkAttenuation != pCI->pCfg->ucIagUplinkAttenuation ) {
                                            vReportConfigurationDifference( pCI, "IAG Uplink Attenuation" ) ;
                                        }
                                        if ( response.ucDownlinkAttenuation != pCI->pCfg->ucIagDownlinkAttenuation ) {
                                            vReportConfigurationDifference( pCI, "IAG Downlink Attenuation" ) ;
                                        }
                                    }
                                    break ;
                                }
                                case Cvisn_Protocol : {
                                    if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                        if ( response.ucUplinkAttenuation != pCI->pCfg->ucCvisnUplinkAttenuation ) {
                                            vReportConfigurationDifference( pCI, "Cvisn Uplink Attenuation" ) ;
                                        }
                                        if ( response.ucDownlinkAttenuation != pCI->pCfg->ucCvisnDownlinkAttenuation ) {
                                            vReportConfigurationDifference( pCI, "Cvisn Downlink Attenuation" ) ;
                                        }
                                    }
                                    break ;
                                }
                                case Title21_Protocol : {
                                    if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                        if ( response.ucUplinkAttenuation != pCI->pCfg->ucTitle21UplinkAttenuation ) {
                                            vReportConfigurationDifference( pCI, "Title21 Uplink Attenuation" ) ;
                                        }
                                        if ( response.ucDownlinkAttenuation != pCI->pCfg->ucTitle21DownlinkAttenuation ) {
                                            vReportConfigurationDifference( pCI, "Title21 Downlink Attenuation" ) ;
                                        }
                                    }
                                    break ;
                                }
                                case Ata_Protocol : {
                                    if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                        if ( response.ucUplinkAttenuation != pCI->pCfg->ucAtaUplinkAttenuation ) {
                                            vReportConfigurationDifference( pCI, "ATA Uplink Attenuation" ) ; 
                                        }
                                        if ( response.ucDownlinkAttenuation != pCI->pCfg->ucAtaDownlinkAttenuation ) {
                                            vReportConfigurationDifference( pCI, "ATA Downlink Attenuation" ) ;
                                        }
                                    }
                                    break ;
                                }
                                default : {
                                    CS_LPRINTF( "Received GetRFAttenuation response for unknown protocol, %u.\n", response.ucProtocol ) ;
                                    break ;
                                }
                            }
                        }
                        break ;
                    }
                    case RTC_SetDataDetect : {
                        SetDataDetectResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pSetDataDetectResponse(), pbsData, &response, sizeof response ) ) {
                        }
                        break ;
                    }
                    case RTC_GetDataDetect : {
                        GetDataDetectResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetDataDetectResponse(), pbsData, &response, sizeof response ) ) {
                            switch ( response.ucProtocol ) {
                                case Allegro_Protocol : {
                                    if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                        if ( ( response.ucDataDetectValue != pCI->pCfg->ucAllegroDataDetectValue ) ||
                                             ( uwResponseCode == GIR_AsynchronousSubCommandError ) ) {
                                            vReportConfigurationDifference( pCI, "Allegro Data Detect Value" ) ;
                                        }
                                    }
                                    break ;
                                }
                                case SeGo_Protocol : {
                                    if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                        if ( ( response.ucDataDetectValue != pCI->pCfg->ucSeGoDataDetectValue ) ||
                                             ( uwResponseCode == GIR_AsynchronousSubCommandError ) ) {
                                            vReportConfigurationDifference( pCI, "SeGo Data Detect Value" ) ;
                                        }
                                    }
                                    break ;
                                }
                                case Iag_Protocol : {
                                    if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                        if ( ( response.ucDataDetectValue != pCI->pCfg->ucIagDataDetectValue ) ||
                                             ( uwResponseCode == GIR_AsynchronousSubCommandError ) ) {
                                            vReportConfigurationDifference( pCI, "IAG Data Detect Value" ) ;
                                        }
                                    }
                                    break ;
                                }
                                case Cvisn_Protocol : {
                                    if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                        if ( ( response.ucDataDetectValue != pCI->pCfg->ucCvisnDataDetectValue ) ||
                                             ( uwResponseCode == GIR_AsynchronousSubCommandError ) ) {
                                            vReportConfigurationDifference( pCI, "Cvisn Data Detect Value" ) ;
                                        }
                                    }
                                    break ;
                                }
                                case Title21_Protocol : {
                                    if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                        if ( ( response.ucDataDetectValue != pCI->pCfg->ucTitle21DataDetectValue ) ||
                                             ( uwResponseCode == GIR_AsynchronousSubCommandError ) ) {
                                            vReportConfigurationDifference( pCI, "Title21 Data Detect Value" ) ;
                                        }
                                    }
                                    break ;
                                }
                                case Ata_Protocol : {
                                    if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                        if ( ( response.ucDataDetectValue != pCI->pCfg->ucAtaDataDetectValue ) ||
                                             ( uwResponseCode == GIR_AsynchronousSubCommandError ) ) {
                                            vReportConfigurationDifference( pCI, "ATA Data Detect Value" ) ;
                                        }
                                    }
                                    break ;
                                }
                                default : {
                                    CS_LPRINTF( "Received GetDataDetect response for unknown protocol, %u.\n", response.ucProtocol ) ;
                                    break ;
                                }
                            }
                        }
                        break ;
                    }
                    case RTC_SetLineLoss : {
                        SetLineLossResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pSetLineLossResponse(), pbsData, &response, sizeof response ) ) {
                        }
                        break ;
                    }
                    case RTC_GetLineLoss : {
                        GetLineLossResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetLineLossResponse(), pbsData, &response, sizeof response ) ) {

                            if ( pCI->eOpState == OpState_AwaitingRfSettings ) {

                                if ( response.ucLineLossValue != pCI->pCfg->ucLineLoss ) {
                                    vReportConfigurationDifference( pCI, "Line Loss Value" ) ;
                                }
            
                                /*
                                 * The Line Loss value is the last parameter in the RF group
                                 * and receiving this response signals the end of this phase.
                                 */                
                                vDeclareOperationalEvent( pCI, OpEvent_RfSettingsReported ) ;
                            }
                        }
                        break ;
                    }
                    case RTC_SetUplinkSourceControl : {
                        SetUplinkSourceControlResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pSetUplinkSourceControlResponse(), pbsData, &response, sizeof response ) ) {
                        }
                        break ;
                    }
                    case RTC_GetUplinkSourceControl : {
                        GetUplinkSourceControlResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetUplinkSourceControlResponse(), pbsData, &response, sizeof response ) ) {
                        }
                        break ;
                    }
                    case RTC_SetFrequencyInMHz : {
                        break ;
                    }
                    case RTC_GetFrequencyInMHz : {
                        GetFrequencyInMHzResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetFrequencyInMHzResponse(), pbsData, &response, sizeof response ) ) {
                            
                            if ( bSetFrequencyInMHz( pCI ) ) {
                                if ( response.ucSource == 0 ) {

                                    if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                        if ( response.uwFrequencyControl != pCI->uwSource1FrequencyControl ) {
                                            vReportConfigurationDifference( pCI, "Source 1 Frequency Control" ) ;
                                        }
                                    }
                                    
                                }
                                else {
                                    
                                    if ( pCI->eOpState == OpState_AwaitingRfSettings ) {
                                        if ( response.uwFrequencyControl != pCI->uwSource2FrequencyControl ) {
                                            vReportConfigurationDifference( pCI, "Source 2 Frequency Control" ) ;
                                        }
                                    }
                                }
                            }
                            
                        }
                        break ;
                    }
                    default : {
                        CS_LPRINTF( "Unknown %s command: %s.\n", pCGI->sName, sRfTransceiverCommand( pCI->pMemory, uwCommandCode ) ) ;
                        break ;
                    }
                }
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
uwRfTransceiverGroupInitializer(
    CommandGroupInterface   *pCGI
) {
    pCGI->pHandler = uwRfTransceiverGroupHandler ;
    return( 0 ) ;
}

BOOLEAN
bCompareFrequencies(
    CommandInterface        *pCI,
    CHAR                    *sFrequency,
    CHAR                    *sUserInput
) {
    double dFrequency = atof( sFrequency ) ;
    double dUserInput = atof( sUserInput ) ;
    pCI = pCI ;    
    return( (BOOLEAN)( dFrequency == dUserInput ) ) ;
}

typedef struct {
    CHAR    *sFreq ;
    UCHAR   ucACounter ;
    UCHAR   ucBCounter ;
} FreqMappingTable ;

static FreqMappingTable XlationTable[] = {
                                { "902.25", 0x19, 0x00 },   { "902.50", 0x1A, 0x00 },   { "902.75", 0x1B, 0x00 },
    { "903.00", 0x1C, 0x00 },   { "903.25", 0x1D, 0x00 },   { "903.50", 0x1E, 0x00 },   { "903.75", 0x1F, 0x00 },
    { "904.00", 0x00, 0x01 },   { "904.25", 0x01, 0x01 },   { "904.50", 0x02, 0x01 },   { "904.75", 0x03, 0x01 },
    { "905.00", 0x04, 0x01 },   { "905.25", 0x05, 0x01 },   { "905.50", 0x06, 0x01 },   { "905.75", 0x07, 0x01 },
    { "906.00", 0x08, 0x01 },   { "906.25", 0x09, 0x01 },   { "906.50", 0x0A, 0x01 },   { "906.75", 0x0B, 0x01 },
    { "907.00", 0x0C, 0x01 },   { "907.25", 0x0D, 0x01 },   { "907.50", 0x0E, 0x01 },   { "907.75", 0x0F, 0x01 },
    { "908.00", 0x10, 0x01 },   { "908.25", 0x11, 0x01 },   { "908.50", 0x12, 0x01 },   { "908.75", 0x13, 0x01 },
    { "909.00", 0x14, 0x01 },   { "909.25", 0x15, 0x01 },   { "909.50", 0x16, 0x01 },   { "909.75", 0x17, 0x01 },
    { "910.00", 0x18, 0x01 },   { "910.25", 0x19, 0x01 },   { "910.50", 0x1A, 0x01 },   { "910.75", 0x1B, 0x01 },
    { "911.00", 0x1C, 0x01 },   { "911.25", 0x1D, 0x01 },   { "911.50", 0x1E, 0x01 },   { "911.75", 0x1F, 0x01 },
    { "912.00", 0x00, 0x02 },   { "912.25", 0x01, 0x02 },   { "912.50", 0x02, 0x02 },   { "912.75", 0x03, 0x02 },
    { "913.00", 0x04, 0x02 },   { "913.25", 0x05, 0x02 },   { "913.50", 0x06, 0x02 },   { "913.75", 0x07, 0x02 },
    { "914.00", 0x08, 0x02 },   { "914.25", 0x09, 0x02 },   { "914.50", 0x0A, 0x02 },   { "914.75", 0x0B, 0x02 },
    { "915.00", 0x0C, 0x02 },   { "915.25", 0x0D, 0x02 },   { "915.50", 0x0E, 0x02 },   { "915.75", 0x0F, 0x02 },
    { "916.00", 0x10, 0x02 },   { "916.25", 0x11, 0x02 },   { "916.50", 0x12, 0x02 },   { "916.75", 0x13, 0x02 },
    { "917.00", 0x14, 0x02 },   { "917.25", 0x15, 0x02 },   { "917.50", 0x16, 0x02 },   { "917.75", 0x17, 0x02 },
    { "918.00", 0x18, 0x02 },   { "918.25", 0x19, 0x02 },   { "918.50", 0x1A, 0x02 },   { "918.75", 0x1B, 0x02 },
    { "919.00", 0x1C, 0x02 },   { "919.25", 0x1D, 0x02 },   { "919.50", 0x1E, 0x02 },   { "919.75", 0x1F, 0x02 },
    { "920.00", 0x00, 0x03 },   { "920.25", 0x01, 0x03 },   { "920.50", 0x02, 0x03 },   { "920.75", 0x03, 0x03 },
    { "921.00", 0x04, 0x03 },   { "921.25", 0x05, 0x03 },   { "921.50", 0x06, 0x03 },
    { NULL,     0x00, 0x00 }
} ;

BOOLEAN
bConvertFrequencyToABCounters(
    CommandInterface        *pCI,
    CHAR                    *sUserFrequency,
    UCHAR                   *pucACounter,
    UCHAR                   *pucBCounter
) {
    FreqMappingTable *p = XlationTable ;
    pCI = pCI ;
    while ( p->sFreq != NULL ) {
        if ( bCompareFrequencies( pCI, p->sFreq, sUserFrequency ) ) {
            *pucACounter = p->ucACounter ;
            *pucBCounter = p->ucBCounter ;
            return( TRUE ) ;
        }
        p++ ;
    }
    return( FALSE ) ;
}

CHAR *
sConvertABCountersToFrequency(
    CommandInterface        *pCI,
    UCHAR                   ucACounter,
    UCHAR                   ucBCounter
) {
    FreqMappingTable *p = XlationTable ;
    pCI = pCI ;
    while ( p->sFreq != NULL ) {
        if ( ( ucACounter == p->ucACounter ) && ( ucBCounter == p->ucBCounter ) ) {
            return( p->sFreq ) ;
        }
        p++ ;
    }
    return( "Unknown" ) ;
}

BOOLEAN
bConvertFrequencyToFrequencyControl(
    CommandInterface        *pCI,
    CHAR                    *sUserFrequency,
    UWORD                   *puwFrequencyControl
) {
    double dFrequency = atof( sUserFrequency ) ;
    pCI = pCI ;
    if ( dFrequency >= 800.0F ) {
        *puwFrequencyControl = (UWORD) ( ( dFrequency - 800.0F ) * 4 ) ;
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

CHAR *
sConvertFrequencyControlToFrequency(
    CommandInterface        *pCI,
    UWORD                   uwFrequencyControl
) {
    CHAR *sResult =  pcAllocateTemporaryMemory( pCI->pMemory, 32 ) ;
    double frequency = 800.0F + ( uwFrequencyControl * 0.25 ) ;
    sprintf( sResult, "%5.2f", frequency ) ;
    return( sResult ) ;
}
