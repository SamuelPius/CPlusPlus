#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_ModeCommand.h - MPI6000 Mode Command Group definitions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for symbols exported by the
*   mpi6000_modecommand.c module.
*
*+  Revision History:
*       27-Sep-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_modecommand
#define _mpi6000_modecommand

#include "mpi6000_msgs.h"


typedef enum _ModeCommandCommand {
    MCC_SetMode                                         = 0x0001,
    MCC_GetMode                                         = 0x0002,

    MCC_SetRetryCount                                   = 0x0020,
    MCC_GetRetryCount                                   = 0x0021,
    MCC_SetSeenCount                                    = 0x0022,
    MCC_GetSeenCount                                    = 0x0023,
    MCC_SetSeGoWriteData                                = 0x0024,
    MCC_GetSeGoWriteData                                = 0x0025,
    MCC_SetAllegroWritePage10wGenAck                    = 0x0026,
    MCC_GetAllegroWritePage10wGenAck                    = 0x0027,    
    MCC_SetIagWriteData                                 = 0x0028,
    MCC_GetIagWriteData                                 = 0x0029,
    
    MCC_SetSeGoSlot                                     = 0x0037,
    MCC_GetSeGoSlot                                     = 0x0038,
    
    MCC_SetNeoSeenCount                                 = 0x0066,
    MCC_GetNeoSeenCount                                 = 0x0067,

    MCC_SetTagAuthentication                            = 0x006D,
    MCC_GetTagAuthentication                            = 0x006E,

    /* 
     * Record Types
     */
    MCC_AllegroReadResponse                             = 0x4303,
    MCC_AllegroWritePage10Response                      = 0x2303,
    MCC_AllegroWritePage10TimeoutErrorResponse          = 0x3040,
    MCC_AllegroWritePage10TimeoutResponse               = 0x3041,
    
    MCC_StreamlinedWrite                                = 0x3020,
    MCC_StreamlinedRead                                 = 0x3021,
    MCC_ReadVerifyPage                                  = 0x3022,
    MCC_GroupSelectEqualsResponse                       = 0x3023,
    
    MCC_SeenFrameCounterErrorReport                     = 0x3042,
    MCC_SeenFrameCounterReport                          = 0x3043,
    MCC_StreamlinedWriteTimeout                         = 0x3044,

    MCC_CvisnReadResponse                               = 0x5011,
    MCC_CvisnSeenFrameCounterReport                     = 0x5012,

    MCC_IagReadWriteAttemptRequest                      = 0x5020,
    MCC_IagReadWriteAttemptResponse                     = 0x5021,
    MCC_IagAdjacentLaneWriteFailedResponse              = 0x5022,
    MCC_IagTagAlreadyProgrammedResponse                 = 0x5023,
    MCC_IagSeenFrameCounterReport                       = 0x5024,
    MCC_IagOrtAdjacentLaneWriteFailedResponse           = 0x5025,                
    
    MCC_Title21ReadResponse                             = 0x0001,
    
    MCC_AtaHalfFrameResponse                            = 0x4000,
    MCC_AtaFullFrameResponse                            = 0x4001,
} ModeCommandCommand ;


typedef enum _ModeCommandResponse {
    MCR_AsynchronousCommandComplete                     = 0x4800,
    MCR_AsynchronousCommandInProgress                   = 0x4801,
    MCR_AsynchronousCommandTimeoutError                 = 0x4204    
} ModeCommandResponse ;


/**************************************************************************************************
 *
 * Set Mode Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSequenceNumber ;
    UCHAR       ucReserved ;
} SetModeCommand ;

BS_BITSTREAM_INFO *pSetModeCommand( void ) ;

/**************************************************************************************************
 *
 * Set Mode Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSequenceNumber ;
    UCHAR       ucReserved ;
} SetModeResponse ;

BS_BITSTREAM_INFO *pSetModeResponse( void ) ;

/**************************************************************************************************
 *
 * Get Mode Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSequenceNumber ;
    UCHAR       ucReserved ;
} GetModeResponse ;

BS_BITSTREAM_INFO *pGetModeResponse( void ) ;


/**************************************************************************************************
 *
 * Get Mode Status Response
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwResponseData ;
} GetModeStatusResponse ;

BS_BITSTREAM_INFO *pGetModeStatusResponse( void ) ;

/**************************************************************************************************
 *
 * Set Retry Count Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucPageNumber ;
    UCHAR       ucProtocol ;
    UCHAR       ucRetryCount ;
} SetRetryCountCommand ;

BS_BITSTREAM_INFO *pSetRetryCountCommand( void ) ;

/**************************************************************************************************
 *
 * Set Retry Count Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucPageNumber ;
    UCHAR       ucProtocol ;
} SetRetryCountResponse ;

BS_BITSTREAM_INFO *pSetRetryCountResponse( void ) ;

/**************************************************************************************************
 *
 * Get Retry Count Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucPageNumber ;
    UCHAR       ucProtocol ;
} GetRetryCountCommand ;

BS_BITSTREAM_INFO *pGetRetryCountCommand( void ) ;

/**************************************************************************************************
 *
 * Get Retry Count Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucPageNumber ;
    UCHAR       ucRetryCount ;
} GetRetryCountResponse ;

BS_BITSTREAM_INFO *pGetRetryCountResponse( void ) ;

/**************************************************************************************************
 *
 * Set Seen Count Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucSeenFrameCounter ;
    UCHAR       ucUniquenessCounter ;
} SetSeenCountCommand ;

BS_BITSTREAM_INFO *pSetSeenCountCommand( void ) ;

/**************************************************************************************************
 *
 * Set Seen Count Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UWORD       uwSeenFrameCounter ;
    UWORD       uwUniquenessCounter ;
} SetLargeSeenCountCommand ;

BS_BITSTREAM_INFO *pSetLargeSeenCountCommand( void ) ;

/**************************************************************************************************
 *
 * Set Seen Count Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
} SetSeenCountResponse ;

BS_BITSTREAM_INFO *pSetSeenCountResponse( void ) ;

/**************************************************************************************************
 *
 * Get Seen Count Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
} GetSeenCountCommand ;

BS_BITSTREAM_INFO *pGetSeenCountCommand( void ) ;

/**************************************************************************************************
 *
 * Get Seen Count Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucSeenFrameCounter ;
    UCHAR       ucUniquenessCounter ;
} GetSeenCountResponse ;

BS_BITSTREAM_INFO *pGetSeenCountResponse( void ) ;

typedef struct {
    UCHAR       ucProtocol ;
    UWORD       uwSeenFrameCounter ;
    UWORD       uwUniquenessCounter ;
} GetLargeSeenCountResponse ;

BS_BITSTREAM_INFO *pGetLargeSeenCountResponse( void ) ;

/**************************************************************************************************
 *
 * Set SeGo Write Data Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucCommandCode ;
    UCHAR       ucAddress ;
    UCHAR       ucByteData ;
    UCHAR       ucStartingAddress ;
    UCHAR       ucPageData[ 8 ] ;
} SetSeGoWriteDataCommand ;

BS_BITSTREAM_INFO *pSetSeGoWriteDataCommand( void ) ;

/**************************************************************************************************
 *
 * Get SeGo Write Data Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucCommandCode ;
    UCHAR       ucAddress ;
    UCHAR       ucByteData ;
    UCHAR       ucStartingAddress ;
    UCHAR       ucPageData[ 8 ] ;
} GetSeGoWriteDataResponse ;

BS_BITSTREAM_INFO *pGetSeGoWriteDataResponse( void ) ;

/**************************************************************************************************
 *
 * Allegro Write Page 10 with Gen Ack Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucGenAckEnable ;
    UCHAR       ucWrite10Enable ;
    ULONGWORD   ulTagId ;
    UCHAR       ucPage10Data[ 16 ] ;
    UCHAR       ucAvOptions ;
    UCHAR       ucTimeout ;
    UCHAR       ucConditionCode ;
    UCHAR       ucLcdMessagePointer ;
} AllegroWritePage10wGenAckCommand ;

BS_BITSTREAM_INFO *pAllegroWritePage10wGenAckCommand( void ) ;

/**************************************************************************************************
 *
 * Allegro Write Page 10 with Gen Ack Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucOptions ;
    ULONGWORD   ulTagId ;
    UWORD       uwPageNumber ;
    UCHAR       ucPageData[ 16 ] ;
    UWORD       uwCRC ;
} AllegroWritePage10wGenAckResponse ;

BS_BITSTREAM_INFO *pAllegroWritePage10wGenAckResponse( void ) ;

/**************************************************************************************************
 *
 * Seen Frame Counter Error Report
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UWORD       uwSeenCount ;
} SeenFrameCounterErrorReport ;

BS_BITSTREAM_INFO *pSeenFrameCounterErrorReport( void ) ;

/**************************************************************************************************
 *
 * Seen Frame Counter Report
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UWORD       uwSeenCount ;
} SeenFrameCounterReport ;

BS_BITSTREAM_INFO *pSeenFrameCounterReport( void ) ;

/**************************************************************************************************
 *
 * CVISN Read Response
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwTagPresentInSlot1 ;
    UWORD       uwTagPresentInSlot2 ;
    UWORD       uwTagPresentInSlot3 ;
    UWORD       uwTagPresentInSlot4 ;
    
    UCHAR       ucTransponderMessage1 ;
    ULONGWORD   ulTransponderId1 ;
    UWORD       uwTransponderCrc1 ;
    
    UCHAR       ucTransponderMessage2 ;
    ULONGWORD   ulTransponderId2 ;
    UWORD       uwTransponderCrc2 ;
    
    UCHAR       ucTransponderMessage3 ;
    ULONGWORD   ulTransponderId3 ;
    UWORD       uwTransponderCrc3 ;
    
    UCHAR       ucTransponderMessage4 ;
    ULONGWORD   ulTransponderId4 ;
    UWORD       uwTransponderCrc4 ;
} CvisnReadResponse ;

/**************************************************************************************************
 *
 * Set IAG Write Data Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucAgencyId ;
    UCHAR       ucPlazaId ;
    UCHAR       ucLaneId ;
} SetIagWriteDataCommand ;

/**************************************************************************************************
 *
 * Set SeGo Slot Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSlotNumber ;
} SetSeGoSlotCommand ;

/**************************************************************************************************
 *
 * Get SeGo Slot Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSlotNumber ;
} GetSeGoSlotResponse ;

/**************************************************************************************************
 *
 * Set Neo Seen Count Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UWORD       uwSeenFrameCounter ;
    UWORD       uwUniquenessCounter ;
} SetNeoSeenCountCommand ;

BS_BITSTREAM_INFO *pSetNeoSeenCountCommand( void ) ;

/**************************************************************************************************
 *
 * Set Neo Seen Count Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
} SetNeoSeenCountResponse ;

BS_BITSTREAM_INFO *pSetNeoSeenCountResponse( void ) ;

/**************************************************************************************************
 *
 * Get Neo Seen Count Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
} GetNeoSeenCountCommand ;

BS_BITSTREAM_INFO *pGetNeoSeenCountCommand( void ) ;

/**************************************************************************************************
 *
 * Get Neo Seen Count Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UWORD       uwSeenFrameCounter ;
    UWORD       uwUniquenessCounter ;
} GetNeoSeenCountResponse ;

BS_BITSTREAM_INFO *pGetNeoSeenCountResponse( void ) ;

/**************************************************************************************************
 *
 * Set Tag Authentication Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucReserved ;
    UCHAR       ucAuthConfig ;
} SetTagAuthenticationCommand ;

BS_BITSTREAM_INFO *pSetTagAuthenticationCommand( void ) ;

/**************************************************************************************************
 *
 * Get Tag Authentication Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucReserved ;
} GetTagAuthenticationCommand ;

BS_BITSTREAM_INFO *pGetTagAuthenticationCommand( void ) ;

/**************************************************************************************************
 *
 * Get Tag Authentication Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucReserved ;
    UCHAR       ucAuthenicationConfiguration ;
} GetTagAuthenticationResponse ;

BS_BITSTREAM_INFO *pGetTagAuthenticationResponse( void ) ;


/*
 * Exported prototypes
 */

CHAR * sModeCommandCommand(
    TemporaryMemory                 *pMemory,
    ModeCommandCommand              eMCC
) ;

CHAR *sModeCommandResponse(
    TemporaryMemory                 *pMemory,
    ModeCommandResponse             eMCR
) ;

UWORD uwModeCommandGroupInitializer(
    CommandGroupInterface   *pCGI
) ;

void vSendSetModeCommand(
    CommandInterface    *pCI,
    UCHAR               ucRequestedMode
) ;

void vSendAllegroWritePage10wGenAckCommand(
    CommandInterface        *pCI,
    AviAllegroWritePage10wGenAck_Msg *p
) ;

void vRequestMode(
    CommandInterface        *pCI,
    UWORD                   uwNewMode
) ;

BOOLEAN bValidMode(
    CommandInterface        *pCI,
    UWORD                   uwMode
) ;

void vStartModeChange(
    CommandInterface        *pCI
) ;

void vSendSetSeenCountCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UWORD                   uwSeenFrameCounter,
    UWORD                   uwUniquenessCounter
) ;

void vSendGetSeenCountCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol
) ;

void vSendSetRetryCountCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UCHAR                   ucPageNumber,
    UCHAR                   ucRetryCount
) ;

void vSendGetSeGoWriteDataCommand(
    CommandInterface        *pCI
) ;

void vSendSetSeGoSlotCommand(
    CommandInterface        *pCI,
    UCHAR                   ucSlotNumber
) ;

void vSendGetSeGoSlotCommand(
    CommandInterface        *pCI
) ;

void vSendSetNeoSeenCountCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UWORD                   uwSeenFrameCounter,
    UWORD                   uwUniquenessCounter
) ;

void vSendGetNeoSeenCountCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol
) ;

void vSendSetTagAuthenticationCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UCHAR                   ucAuthConfig
) ;

void vSendGetTagAuthenticationCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol
) ;

void vModeChanged(
    CommandInterface        *pCI,
    UWORD                   uwNewMode
) ;

void vProcessModeCommandAsynchronousResponse(
    CommandInterface        *pCI,
    UWORD                   uwResponseCode,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) ;

#endif
