#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_rftransceiver.h - MPI6000 RF Transceiver definitions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for symbols exported by the
*   mpi6000_rftransceiver.c module.
*
*+  Revision History:
*       09-May-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_rftransceiver
#define _mpi6000_rftransceiver

#include "mpi6000_msgs.h"


typedef enum _RfTransceiverCommand {
    RTC_SetTransmitAttenuation                          = 0x00,
    RTC_GetTransmitAttenuation                          = 0x01,
    RTC_SetReceiveAttenuation                           = 0x02,
    RTC_GetReceiveAttenuation                           = 0x03,
    RTC_SetRangeAdjust                                  = 0x04,
    RTC_GetRangeAdjust                                  = 0x05,
    RTC_SetProtocolParameters                           = 0x06,
    RTC_GetProtocolParameters                           = 0x07,
    RTC_SetFrequency                                    = 0x08,
    RTC_GetFrequency                                    = 0x09,
    RTC_GetFirmwareId                                   = 0x0A,
    RTC_GetStatus                                       = 0x0B,
    RTC_ThirteenMHzReferenceClockControl                = 0x0C,
    RTC_ReferenceSynchronization                        = 0x0E,
    RTC_Reset                                           = 0x0F,

    RTC_SetRfAttenuation                                = 0x51,
    RTC_GetRfAttenuation                                = 0x52,
    RTC_SetDataDetect                                   = 0x53,
    RTC_GetDataDetect                                   = 0x54,
    RTC_SetLineLoss                                     = 0x55,
    RTC_GetLineLoss                                     = 0x56,
    RTC_SetUplinkSourceControl                          = 0x57,
    RTC_GetUplinkSourceControl                          = 0x58,
    
    RTC_SetFrequencyInMHz                               = 0x60,
    RTC_GetFrequencyInMHz                               = 0x61
} RfTransceiverCommand ;

typedef enum _RfTransceiverResponse {
    RTR_UnsolicitedAdcMaximumError                      = 0x2200
} RfTransceiverResponse ;


/**************************************************************************************************
 *
 * Set Transmit Attenuation
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucConfiguration ;
    UCHAR       ucLinkId ;
    UCHAR       ucSourceId ;
    UCHAR       ucTransmitAttenuation ;
    UCHAR       ucCarriageReturn ;
} SetTransmitAttenuationCommand ;

BS_BITSTREAM_INFO *pSetTransmitAttenuationCommand( void ) ;

typedef struct {
    UCHAR       ucConfiguration ;
    UCHAR       ucLinkId ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} SetTransmitAttenuationResponse ;

BS_BITSTREAM_INFO *pSetTransmitAttenuationResponse( void ) ;

/**************************************************************************************************
 *
 * Get Transmit Attenuation
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucConfiguration ;
    UCHAR       ucLinkId ;
    UCHAR       ucCarriageReturn ;
} GetTransmitAttenuationCommand ;

BS_BITSTREAM_INFO *pGetTransmitAttenuationCommand( void ) ;

typedef struct {
    UCHAR       ucConfiguration ;
    UCHAR       ucLinkId ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucSourceId ;
    UCHAR       ucTransmitAttenuation ;
    UCHAR       ucCarriageReturn ;
} GetTransmitAttenuationResponse ;

BS_BITSTREAM_INFO *pGetTransmitAttenuationResponse( void ) ;

/**************************************************************************************************
 *
 * Set Receive Attenuation
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucConfiguration ;
    UCHAR       ucReceiveAttenuation ;
    UCHAR       ucCarriageReturn ;
} SetReceiveAttenuationCommand ;

BS_BITSTREAM_INFO *pSetReceiveAttenuationCommand( void ) ;

typedef struct {
    UCHAR       ucConfiguration ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} SetReceiveAttenuationResponse ;

BS_BITSTREAM_INFO *pSetReceiveAttenuationResponse( void ) ;

/**************************************************************************************************
 *
 * Get Receive Attenuation
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucConfiguration ;
    UCHAR       ucCarriageReturn ;
} GetReceiveAttenuationCommand ;

BS_BITSTREAM_INFO *pGetReceiveAttenuationCommand( void ) ;

typedef struct {
    UCHAR       ucConfiguration ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucReceiveAttenuation ;
    UCHAR       ucCarriageReturn ;
} GetReceiveAttenuationResponse ;

BS_BITSTREAM_INFO *pGetReceiveAttenuationResponse( void ) ;

/**************************************************************************************************
 *
 * Set Range Adjust
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucConfiguration ;
    BOOLEAN     bRangeAdjustEnable ;
    UCHAR       ucDacId ;
    UWORD       uwRangeAdjust ;
    UCHAR       ucCarriageReturn ;
} SetRangeAdjustCommand ;

BS_BITSTREAM_INFO *pSetRangeAdjustCommand( void ) ;

typedef struct {
    UCHAR       ucConfiguration ;
    UCHAR       ucDacId ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} SetRangeAdjustResponse ;

BS_BITSTREAM_INFO *pSetRangeAdjustResponse( void ) ;

/**************************************************************************************************
 *
 * Get Range Adjust
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucConfiguration ;
    UCHAR       ucDacId ;
    UCHAR       ucCarriageReturn ;
} GetRangeAdjustCommand ;

BS_BITSTREAM_INFO *pGetRangeAdjustCommand( void ) ;

typedef struct {
    UCHAR       ucConfiguration ;
    UCHAR       ucAcknowledge ;
    BOOLEAN     bRangeAdjustEnable ;
    UCHAR       ucDacId ;
    UWORD       uwRangeAdjust ;
    UCHAR       ucCarriageReturn ;
} GetRangeAdjustResponse ;

BS_BITSTREAM_INFO *pGetRangeAdjustResponse( void ) ;

/**************************************************************************************************
 *
 * Get Protocol Parameters
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucConfiguration ;
    UCHAR       ucCarriageReturn ;
} GetProtocolParametersCommand ;

BS_BITSTREAM_INFO *
pGetProtocolParametersCommand( void ) ;

typedef struct {
    UCHAR       ucConfiguration ;
    UCHAR       ucProtocol ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucDomLevel ;
    BOOLEAN     bConfigEnable ;
    UCHAR       ucModulationFilter ;
    BOOLEAN     bSnubberEnable ;
    UCHAR       ucBaseBandReceiver ;
    BOOLEAN     bRfReceiverEnable ;
    UCHAR       ucCarriageReturn ;
} GetProtocolParametersResponse ;

BS_BITSTREAM_INFO *pGetProtocolParametersResponse( void ) ;

/**************************************************************************************************
 *
 * Set Frequency
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSource ;
    UCHAR       ucACounter ;
    UCHAR       ucBCounter ;
    UCHAR       ucCarriageReturn ;        
} SetFrequencyCommand ;

BS_BITSTREAM_INFO *pSetFrequencyCommand( void ) ;

typedef struct {
    UCHAR       ucSource ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;        
} SetFrequencyResponse ;

BS_BITSTREAM_INFO *pSetFrequencyResponse( void ) ;

/**************************************************************************************************
 *
 * Get Frequency
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSource ;
    UCHAR       ucCarriageReturn ;        
} GetFrequencyCommand ;

BS_BITSTREAM_INFO *pGetFrequencyCommand( void ) ;

typedef struct {
    UCHAR       ucSource ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucACounter ;
    UCHAR       ucBCounter ;
    UCHAR       ucCarriageReturn ;        
} GetFrequencyResponse ;

BS_BITSTREAM_INFO *pGetFrequencyResponse( void ) ;

/**************************************************************************************************
 *
 * Get Firmware ID
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucCarriageReturn ;        
} GetFirmwareIdCommand ;

BS_BITSTREAM_INFO *pGetFirmwareIdCommand( void ) ;

typedef struct {
    UCHAR       ucAcknowledge ;
    ULONGWORD   ulFirmwareId ;
    UCHAR       ucCarriageReturn ;        
} GetFirmwareIdResponse ;

BS_BITSTREAM_INFO *pGetFirmwareIdResponse( void ) ;

/**************************************************************************************************
 *
 * Get Status
 *
 **************************************************************************************************/
 
typedef struct {
    UCHAR       ucCarriageReturn ;        
} GetRfTransceiverStatusCommand ;

BS_BITSTREAM_INFO *pGetRfTransceiverStatusCommand( void ) ;

typedef struct {
    UCHAR       ucAcknowledge ;
    BOOLEAN     bAdcMaxFault ;
    BOOLEAN     bAdcMinFault ;
    BOOLEAN     bAttnDac1MaxFault ;
    BOOLEAN     bAttnDac1MinFault ;
    BOOLEAN     bAttnDac2MaxFault ;
    BOOLEAN     bAttnDac2MinFault ;
    BOOLEAN     bDomDacMaxFault ;
    BOOLEAN     bDomDacMinFault ;
    BOOLEAN     bSource1UnlockedFault ;
    BOOLEAN     bSource2UnlockedFault ;
    BOOLEAN     bCalibratedFlag ;
    BOOLEAN     b13MHzControl ;
    BOOLEAN     bPowerSupplyFault ;
    BOOLEAN     bResetComplete ;
    UCHAR       ucCarriageReturn ;
} GetRfTransceiverStatusResponse ;

BS_BITSTREAM_INFO *pGetRfTransceiverStatusResponse( void ) ;

/**************************************************************************************************
 *
 * 13 MHZ Reference Clock Control
 *
 **************************************************************************************************/

typedef struct {
    BOOLEAN     bEnable ;
    UCHAR       ucCarriageReturn ;
} _13MHzReferenceClockCommand ;

BS_BITSTREAM_INFO *p13MHzReferenceClockCommand( void ) ;

typedef struct {
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} _13MHzReferenceClockResponse ;

BS_BITSTREAM_INFO *p13MHzReferenceClockResponse( void ) ;

/**************************************************************************************************
 *
 * Reference Synchronization
 *
 **************************************************************************************************/

typedef struct {
    BOOLEAN     bIncrement ;
    UCHAR       ucDelta ;
    BOOLEAN     bStoreToNvRam ;
    UCHAR       ucCarriageReturn ;
} ReferenceSynchronizationCommand ;

BS_BITSTREAM_INFO *pReferenceSynchronizationCommand( void ) ;

typedef struct {
    BOOLEAN     bIncrement ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} ReferenceSynchronizationResponse ;

BS_BITSTREAM_INFO *pReferenceSynchronizationResponse( void ) ;

/**************************************************************************************************
 *
 * Reset RF Transceiver
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwResetControlWord ;
    UCHAR       ucCarriageReturn ;
} ResetRfTransceiverCommand ;

BS_BITSTREAM_INFO *pResetRfTransceiverCommand( void ) ;

typedef struct {
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} ResetRfTransceiverResponse ;

BS_BITSTREAM_INFO *pResetRfTransceiverResponse( void ) ;

/**************************************************************************************************
 *
 * Get RF Transceiver Interface Status Response
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwModuleNumber ;
    UWORD       uwErrorNumber ;
} GetRfTransceiverInterfaceStatusResponse ;

/**************************************************************************************************
 *
 * Set RF Attenuation
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucUplinkAttenuation ;
    UCHAR       ucDownlinkAttenuation ;
    UCHAR       ucCarriageReturn ;
} SetRfAttenuationCommand ;

BS_BITSTREAM_INFO *pSetRfAttenuationCommand( void ) ;

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} SetRfAttenuationResponse ;

BS_BITSTREAM_INFO *pSetRfAttenuationResponse( void ) ;

/**************************************************************************************************
 *
 * Get RF Attenuation
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucCarriageReturn ;
} GetRfAttenuationCommand ;

BS_BITSTREAM_INFO *pGetRfAttenuationCommand( void ) ;

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucUplinkAttenuation ;
    UCHAR       ucDownlinkAttenuation ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} GetRfAttenuationResponse ;

BS_BITSTREAM_INFO *pGetRfAttenuationResponse( void ) ;

/**************************************************************************************************
 *
 * Set Data Detect
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucDataDetectValue ;
    UCHAR       ucCarriageReturn ;
} SetDataDetectCommand ;

BS_BITSTREAM_INFO * pSetDataDetectCommand( void ) ;

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} SetDataDetectResponse ;

BS_BITSTREAM_INFO *pSetDataDetectResponse( void ) ;

/**************************************************************************************************
 *
 * Get Data Detect
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucCarriageReturn ;
} GetDataDetectCommand ;

BS_BITSTREAM_INFO *pGetDataDetectCommand( void ) ;

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucDataDetectValue ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} GetDataDetectResponse ;

BS_BITSTREAM_INFO *pGetDataDetectResponse( void ) ;

/**************************************************************************************************
 *
 * Set Line Loss
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucLineLossValue ;
    UCHAR       ucCarriageReturn ;
} SetLineLossCommand ;

BS_BITSTREAM_INFO *pSetLineLossCommand( void ) ;

typedef struct {
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} SetLineLossResponse ;

BS_BITSTREAM_INFO *pSetLineLossResponse( void ) ;

/**************************************************************************************************
 *
 * Get Line Loss
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucCarriageReturn ;
} GetLineLossCommand ;

BS_BITSTREAM_INFO *pGetLineLossCommand( void ) ;

typedef struct {
    UCHAR       ucLineLossValue ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} GetLineLossResponse ;

BS_BITSTREAM_INFO *pGetLineLossResponse( void ) ;

/**************************************************************************************************
 *
 * Set Uplink Source Control
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucControl ;
    UCHAR       ucCarriageReturn ;
} SetUplinkSourceControlCommand ;

BS_BITSTREAM_INFO *pSetUplinkSourceControlCommand( void ) ;

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} SetUplinkSourceControlResponse ;

BS_BITSTREAM_INFO *pSetUplinkSourceControlResponse( void ) ;

/**************************************************************************************************
 *
 * Get Uplink Source Control
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucCarriageReturn ;
} GetUplinkSourceControlCommand ;

BS_BITSTREAM_INFO *pGetUplinkSourceControlCommand( void ) ;

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucControl ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} GetUplinkSourceControlResponse ;

BS_BITSTREAM_INFO *pGetUplinkSourceControlResponse( void ) ;

/**************************************************************************************************
 *
 * Set Frequency In MHz Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSource ;
    UWORD       uwFrequencyControl ;
    UCHAR       ucCarriageReturn ;
} SetFrequencyInMHzCommand ;

BS_BITSTREAM_INFO *pSetFrequencyInMHzCommand( void ) ;

/**************************************************************************************************
 *
 * Get Frequency In MHz Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSource ;
    UCHAR       ucCarriageReturn ;
} GetFrequencyInMHzCommand ;

BS_BITSTREAM_INFO *pGetFrequencyInMHzCommand( void ) ;

/**************************************************************************************************
 *
 * Get Frequency In MHz Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSource ;
    UWORD       uwFrequencyControl ;
    UCHAR       ucAcknowledge ;
    UCHAR       ucCarriageReturn ;
} GetFrequencyInMHzResponse ;

BS_BITSTREAM_INFO *pGetFrequencyInMHzResponse( void ) ;


/**************************************************************************************************
 *
 * Structures for RF Configuration
 *
 **************************************************************************************************/

typedef struct {
    UCHAR   ucUplinkTransmitAttenuation ;
    UCHAR   ucUplinkSourceId ;
    UCHAR   ucDownlinkTransmitAttenuation ;
    UCHAR   ucDownlinkSourceId ;

    UCHAR   ucReceiveAttenuation ;
    
    UCHAR   ucDac1RangeAdjustEnable ;
    UWORD   uwDac1RangeAdjust ;
    
    UCHAR   ucDac2RangeAdjustEnable ;
    UWORD   uwDac2RangeAdjust ;
    
    UCHAR   ucProtocol ;
    UCHAR   ucDomLevel ;
    UCHAR   ucConfigurationEnable ;
    UCHAR   ucModulationFilter ;
    UCHAR   ucSnubberEnable ;
    UCHAR   ucBaseBandReceiver ;
    UCHAR   ucRfReceiver ;
} RfTransceiverConfiguration ;

typedef struct {
    UCHAR   ucSource1ACounter ;
    UCHAR   ucSource1BCounter ;
    UCHAR   ucSource2ACounter ;
    UCHAR   ucSource2BCounter ;
    RfTransceiverConfiguration Cfgs[ 16 ] ;
} RfTransceiverConfigurations ;

/**************************************************************************************************
 *
 * Prototypes for exported functions
 *
 **************************************************************************************************/

CHAR *sRfTransceiverCommand(
    TemporaryMemory *pMemory,
    RfTransceiverCommand eRTC
) ;


CHAR *sRfTransceiverResponse(
    TemporaryMemory *pMemory,
    RfTransceiverResponse eRTR
) ;

UWORD uwRfTransceiverGroupHandler(
    void                    *pvCGI,
    CommandMessageHeader    *pHdr,
    ByteString              *pbsData
) ;

#endif
