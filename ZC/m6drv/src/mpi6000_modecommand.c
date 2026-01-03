#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_ModeCommand.c - MPI6000 Mode Command Group functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains functions which implement the Mode Command group.
*
*+  Revision History:
*       27-Sep-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_groupinterface.h"
#include "mpi6000_modecommand.h"
#include "mpi6000_events.h"

CHAR *
sModeCommandCommand(
    TemporaryMemory                 *pMemory,
    ModeCommandCommand              eMCC
) {
    CS_VALUE_MAP_BEGIN( mapModeCommandCommand )
        CS_VALUE_MAP( "SetMode",                                MCC_SetMode ),
        CS_VALUE_MAP( "GetMode",                                MCC_GetMode ),
        CS_VALUE_MAP( "SetRetryCount",                          MCC_SetRetryCount ),
        CS_VALUE_MAP( "GetRetryCount",                          MCC_GetRetryCount ),
        CS_VALUE_MAP( "SetSeenCount",                           MCC_SetSeenCount ),
        CS_VALUE_MAP( "GetSeenCount",                           MCC_GetSeenCount ),
        CS_VALUE_MAP( "SetSeGoWriteData",                       MCC_SetSeGoWriteData ),
        CS_VALUE_MAP( "GetSeGoWriteData",                       MCC_GetSeGoWriteData ),
        CS_VALUE_MAP( "SetAllegroWritePage10wGenAck",           MCC_SetAllegroWritePage10wGenAck ),
        CS_VALUE_MAP( "GetAllegroWritePage10wGenAck",           MCC_GetAllegroWritePage10wGenAck ),   
        CS_VALUE_MAP( "SetIagWriteData",                        MCC_SetIagWriteData ),
        CS_VALUE_MAP( "GetIagWriteData",                        MCC_GetIagWriteData ),
        CS_VALUE_MAP( "SetSeGoSlot",                            MCC_SetSeGoSlot ),
        CS_VALUE_MAP( "GetSeGoSlot",                            MCC_GetSeGoSlot ),
        CS_VALUE_MAP( "SetNeoSeenCount",                        MCC_SetNeoSeenCount ),
        CS_VALUE_MAP( "GetNeoSeenCount",                        MCC_GetNeoSeenCount ),
        CS_VALUE_MAP( "SetTagAuthentication",                   MCC_SetTagAuthentication ),
        CS_VALUE_MAP( "GetTagAuthentication",                   MCC_GetTagAuthentication ),
        
        //
        // Record Types
        //
        CS_VALUE_MAP( "AllegroReadResponse",                    MCC_AllegroReadResponse ),
        CS_VALUE_MAP( "AllegroWritePage10Response",             MCC_AllegroWritePage10Response ),
        CS_VALUE_MAP( "AllegroWritePage10TimeoutErrorResponse", MCC_AllegroWritePage10TimeoutErrorResponse ),
        CS_VALUE_MAP( "AllegroWritePage10TimeoutResponse",      MCC_AllegroWritePage10TimeoutResponse ),
        
        CS_VALUE_MAP( "StreamlinedWrite",                       MCC_StreamlinedWrite ),
        CS_VALUE_MAP( "StreamlinedRead",                        MCC_StreamlinedRead ),
        CS_VALUE_MAP( "ReadVerifyPage",                         MCC_ReadVerifyPage ),
        CS_VALUE_MAP( "GroupSelectEqualsResponse",              MCC_GroupSelectEqualsResponse ),
        
        CS_VALUE_MAP( "SeenFrameCounterErrorReport",            MCC_SeenFrameCounterErrorReport ),
        CS_VALUE_MAP( "SeenFrameCounterReport",                 MCC_SeenFrameCounterReport ),
        CS_VALUE_MAP( "StreamlineWriteTimeout",                 MCC_StreamlinedWriteTimeout ),
    
        CS_VALUE_MAP( "CvisnReadResponse",                      MCC_CvisnReadResponse ),
        CS_VALUE_MAP( "CvisnSeenFrameCounterReport",            MCC_CvisnSeenFrameCounterReport ),

        CS_VALUE_MAP( "IagReadWriteAttemptRequest",             MCC_IagReadWriteAttemptRequest ),
        CS_VALUE_MAP( "IagReadWriteAttemptResponse",            MCC_IagReadWriteAttemptResponse ),
        CS_VALUE_MAP( "IagAdjacentLaneWriteFailedResponse",     MCC_IagAdjacentLaneWriteFailedResponse ),
        CS_VALUE_MAP( "IagTagAlreadyProgrammedResponse",        MCC_IagTagAlreadyProgrammedResponse ),
        CS_VALUE_MAP( "IagSeenFrameCounterReport",              MCC_IagSeenFrameCounterReport ),
        CS_VALUE_MAP( "IagOrtAdjacentLaneWriteFailedResponse",  MCC_IagOrtAdjacentLaneWriteFailedResponse ),

        CS_VALUE_MAP( "Title21ReadResponse",                    MCC_Title21ReadResponse ),

        CS_VALUE_MAP( "AtaHalfFrameResponse",                   MCC_AtaHalfFrameResponse ),
        CS_VALUE_MAP( "AtaFullFrameResponse",                   MCC_AtaFullFrameResponse ),
    CS_VALUE_MAP_END
    
    return( sFormatConstant( pMemory, mapModeCommandCommand, (ULONGWORD) eMCC ) ) ;
}

CHAR *
sModeCommandResponse(
    TemporaryMemory                 *pMemory,
    ModeCommandResponse             eMCR
) {
    CS_VALUE_MAP_BEGIN( mapModeCommandResponse )
        CS_VALUE_MAP( "AsynchronousCommandComplete",            MCR_AsynchronousCommandComplete ),
        CS_VALUE_MAP( "AsynchronousCommandInProgress",          MCR_AsynchronousCommandInProgress ),
        CS_VALUE_MAP( "AsynchronousCommandTimeoutError",        MCR_AsynchronousCommandTimeoutError ),
    CS_VALUE_MAP_END

    return( sFormatResponseCode( pMemory, mapModeCommandResponse, (ULONGWORD) eMCR ) ) ;
}

/**************************************************************************************************
 *
 * Set Mode Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetModeCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetModeCommand, 1 )
        BS_BITFIELD( SetModeCommand,                    "Sequence Number",      ucSequenceNumber,      1,  -7 ),
        BS_BITFIELD( SetModeCommand,                    "Reserved",             ucReserved,            0,  -1 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetModeCommand ) ;
}

void
vSendSetModeCommand(
    CommandInterface    *pCI,
    UCHAR               ucRequestedMode
) {
    SetModeCommand cmd ;
    cmd.ucSequenceNumber = ucRequestedMode ;
    cmd.ucReserved = 0 ;
    vPackAndSendCommand( pCI, CGI_ModeCommand, MCC_SetMode, &cmd, pSetModeCommand() ) ;    
}

BOOLEAN
bValidMode(
    CommandInterface        *pCI,
    UWORD                   uwMode
) {
    if ( uwMode == 0 ) {
        return( TRUE ) ;                /* Off */
    }
    if ( !pCI->pCfg->bValidateModeRequests ) {
        return( TRUE ) ;
    }
    if ( pCI->pCfg->bReaderSupportsAllegro ) {
        if ( ( uwMode == 1 ) ||         /* FDOT Allegro/SeGo TDM  */
             ( uwMode == 2 ) ||         /* FDOT Allegro/SeGo TDM Test Mode */
             ( uwMode == 3 ) ||         /* FDOT Allegro/SeGo Step Lock Entrance */
             ( uwMode == 4 ) ||         /* FDOT Allegro/SeGo Step Lock Exit */
             ( uwMode == 5 ) ||         /* FDOT Allegro/SeGo Step Lock Test Mode */
             ( uwMode == 6 ) ||         /* FDOT Allegro/SeGo Step Lock Read/Write Mode */
             ( uwMode == 7 ) ) {        /* FDOT E5 Traffic Management Mode */
            return( TRUE ) ;
        }
    }
    if ( pCI->pCfg->bReaderSupportsSeGo ) {
        if ( ( uwMode == 20 ) ||        /* Dubai SeGo */
             ( uwMode == 89 ) ) {       /* New Dubai SeGo */
            return( TRUE ) ;
        }
    }
    if ( pCI->pCfg->bReaderSupportsIag ) {
        if ( ( uwMode == 10 ) ||        /* IAG-SeGo Step Lock Entrance */
             ( uwMode == 11 ) ||        /* IAG-SeGo Step Lock Exit */
             ( uwMode == 12 ) ||        /* ORT entry lane */
             ( uwMode == 13 ) ) {       /* ORT exit lane */
            return( TRUE ) ;
        }
    }
    if ( pCI->pCfg->bReaderSupportsCvisn ) {
        if (   uwMode == 12 ) {         /* CVISN-SeGo Step Lock Read */
            return( TRUE ) ;
        }
    }
    if ( pCI->pCfg->bReaderSupportsTitle21 ) {
        if ( ( uwMode == 30 ) ||        /* Title 21 */
             ( uwMode == 31 ) ||        /* Title 21 w/ Ack */
             ( uwMode == 32 ) ||        /* Title 21 w/ SeGo */
             ( uwMode == 33 ) ) {       /* Title 21 w/ Ack and SeGo */
            return( TRUE ) ;
        }
    }
    if ( pCI->pCfg->bReaderSupportsAta ) {
        if ( ( uwMode == 20 ) ||        /* Dubai SeGo Only */
             ( uwMode == 21 ) ||        /* Dubai ATA Half-Frame */        
             ( uwMode == 40 ) ) {       /* ATA only */
            return( TRUE ) ;
        }
    }
    return( FALSE ) ;
}

/**************************************************************************************************
 *
 * Set Mode Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetModeResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetModeResponse, 1 )
        BS_BITFIELD( SetModeResponse,                    "Sequence Number",      ucSequenceNumber,      1,  -7 ),
        BS_BITFIELD( SetModeResponse,                    "Reserved",             ucReserved,            0,  -1 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetModeResponse ) ;
}

/**************************************************************************************************
 *
 * Get Mode Command
 *
 **************************************************************************************************/

void
vSendGetModeCommand(
    CommandInterface    *pCI
) {
    vPackAndSendCommand( pCI, CGI_ModeCommand, MCC_GetMode, NULL, NULL ) ;    
}

/**************************************************************************************************
 *
 * Get Mode Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetModeResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetModeResponse, 1 )
        BS_BITFIELD( GetModeResponse,                   "Sequence Number",      ucSequenceNumber,      1,  -7 ),
        BS_BITFIELD( GetModeResponse,                   "Reserved",             ucReserved,            0,  -1 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetModeResponse ) ;
}

/**************************************************************************************************
 *
 * Set Retry Count Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetRetryCountCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetRetryCountCommand, 2 )
        BS_BITFIELD( SetRetryCountCommand,                       "Protocol",            ucProtocol,              0,  -3 ),
        BS_BITFIELD( SetRetryCountCommand,                       "Page Number",         ucPageNumber,            3,  -5 ),
        BS_BITFIELD( SetRetryCountCommand,                       "Retry Count",         ucRetryCount,           12,  -4 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetRetryCountCommand ) ;
}

void
vSendSetRetryCountCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UCHAR                   ucPageNumber,
    UCHAR                   ucRetryCount
) {
    SetRetryCountCommand cmd ;
    cmd.ucProtocol = ucProtocol ;
    cmd.ucPageNumber = ucPageNumber ;
    cmd.ucRetryCount = ucRetryCount ;
    vPackAndSendCommand( pCI, CGI_ModeCommand, MCC_SetRetryCount, &cmd, pSetRetryCountCommand() ) ;
}

/**************************************************************************************************
 *
 * Set Retry Count Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetRetryCountResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetRetryCountResponse, 1 )
        BS_BITFIELD( SetRetryCountResponse,                      "Protocol",            ucProtocol,              0,  -3 ),
        BS_BITFIELD( SetRetryCountResponse,                      "Page Number",         ucPageNumber,            3,  -5 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetRetryCountResponse ) ;
}

/**************************************************************************************************
 *
 * Get Retry Count Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetRetryCountCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetRetryCountCommand, 1 )
        BS_BITFIELD( GetRetryCountCommand,                      "Protocol",            ucProtocol,              0,  -3 ),
        BS_BITFIELD( GetRetryCountCommand,                      "Page Number",         ucPageNumber,            3,  -5 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetRetryCountCommand ) ;
}

void
vSendGetRetryCountCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UCHAR                   ucPageNumber
) {
    GetRetryCountCommand cmd ;
    cmd.ucProtocol = ucProtocol ;
    cmd.ucPageNumber = ucPageNumber ;
    vPackAndSendCommand( pCI, CGI_ModeCommand, MCC_GetRetryCount, &cmd, pGetRetryCountCommand() ) ;
}

/**************************************************************************************************
 *
 * Get Retry Count Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetRetryCountResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetRetryCountResponse, 2 )
        BS_BITFIELD( GetRetryCountResponse,                     "Protocol",            ucProtocol,              0,  -3 ),
        BS_BITFIELD( GetRetryCountResponse,                     "Page Number",         ucPageNumber,            3,  -5 ),
        BS_BITFIELD( GetRetryCountResponse,                     "Retry Count",         ucRetryCount,           12,  -4 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetRetryCountResponse ) ;
}

/**************************************************************************************************
 *
 * Set Seen Count Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetSeenCountCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetSeenCountCommand, 3 )
        BS_BITFIELD( SetSeenCountCommand,                       "Protocol",            ucProtocol,              0,  -3 ),
        BS_BITFIELD( SetSeenCountCommand,                       "Seen Frame Counter",  ucSeenFrameCounter,      8,  -8 ),
        BS_BITFIELD( SetSeenCountCommand,                       "Uniqueness Counter",  ucUniquenessCounter,    16,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetSeenCountCommand ) ;
}

BS_BITSTREAM_INFO *
pSetLargeSeenCountCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetLargeSeenCountCommand, 5 )
        BS_BITFIELD( SetLargeSeenCountCommand,                  "Protocol",            ucProtocol,              0,  -3 ),
        BS_BITFIELD( SetLargeSeenCountCommand,                  "Seen Frame Counter",  uwSeenFrameCounter,      8,  -16 ),
        BS_BITFIELD( SetLargeSeenCountCommand,                  "Uniqueness Counter",  uwUniquenessCounter,    24,  -16 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetLargeSeenCountCommand ) ;
}

void
vSendSetSeenCountCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UWORD                   uwSeenFrameCounter,
    UWORD                   uwUniquenessCounter
) {
    SetLargeSeenCountCommand cmd ;
    cmd.ucProtocol = ucProtocol ;
    cmd.uwSeenFrameCounter = uwSeenFrameCounter ;
    cmd.uwUniquenessCounter = uwUniquenessCounter ;
    vPackAndSendCommand( pCI, CGI_ModeCommand, MCC_SetSeenCount, &cmd, pSetLargeSeenCountCommand() ) ;        
}

/**************************************************************************************************
 *
 * Set Seen Count Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetSeenCountResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetSeenCountResponse, 1 )
        BS_BITFIELD( SetSeenCountResponse,                      "Protocol",            ucProtocol,              0,  -3 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetSeenCountResponse ) ;
}

/**************************************************************************************************
 *
 * Get Seen Count Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetSeenCountCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetSeenCountCommand, 1 )
        BS_BITFIELD( GetSeenCountCommand,                       "Protocol",            ucProtocol,              0,  -3 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetSeenCountCommand ) ;
}

void
vSendGetSeenCountCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol
) {
    GetSeenCountCommand cmd ;
    cmd.ucProtocol = ucProtocol ;
    vPackAndSendCommand( pCI, CGI_ModeCommand, MCC_GetSeenCount, &cmd, pGetSeenCountCommand() ) ;
}

/**************************************************************************************************
 *
 * Get Seen Count Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetSeenCountResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetSeenCountResponse, 3 )
        BS_BITFIELD( GetSeenCountResponse,                      "Protocol",                 ucProtocol,              0,  -3 ),
        BS_BITFIELD( GetSeenCountResponse,                      "Seen Frame Counter",       ucSeenFrameCounter,      8,  -8 ),
        BS_BITFIELD( GetSeenCountResponse,                      "Uniqueness Counter",       ucUniquenessCounter,    16,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetSeenCountResponse ) ;
}

BS_BITSTREAM_INFO *
pGetLargeSeenCountResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetLargeSeenCountResponse, 5 )
        BS_BITFIELD( GetLargeSeenCountResponse,                 "Protocol",                 ucProtocol,              0,  -3 ),
        BS_BITFIELD( GetLargeSeenCountResponse,                 "Seen Frame Counter",       uwSeenFrameCounter,      8,  -16 ),
        BS_BITFIELD( GetLargeSeenCountResponse,                 "Uniqueness Counter",       uwUniquenessCounter,    24,  -16 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetLargeSeenCountResponse ) ;
}

/**************************************************************************************************
 *
 * Set SeGo Write Data Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetSeGoWriteDataCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetSeGoWriteDataCommand, 12 )
        BS_BITFIELD( SetSeGoWriteDataCommand,           "Command Code",         ucCommandCode,              0,  -8 ),
        BS_BITFIELD( SetSeGoWriteDataCommand,           "Address",              ucAddress,              1 * 8,  -8 ),
        BS_BITFIELD( SetSeGoWriteDataCommand,           "Byte Data",            ucByteData,             2 * 8,  -8 ),
        BS_BITFIELD( SetSeGoWriteDataCommand,           "Starting Address",     ucStartingAddress,      3 * 8,  -8 ),
        /*
         * Note that iUnpackBitStream() requires that fields of 32 bits or greater (i.e. byte arrays)
         * must be little-endian. Endianness shouldn't matter for a byte array anyway, so let's just
         * go with the flow and use 8 (little-endian) rather than -8 (big-endian)...
         */
        BS_BITFIELD( SetSeGoWriteDataCommand,           "Page Data",            ucPageData,             4 * 8,   8 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetSeGoWriteDataCommand ) ;
}

/**************************************************************************************************
 *
 * Get SeGo Write Data Command
 *
 **************************************************************************************************/

void
vSendGetSeGoWriteDataCommand(
    CommandInterface        *pCI
) {
    vPackAndSendCommand( pCI, CGI_ModeCommand, MCC_GetSeGoWriteData, NULL, NULL ) ;
}

/**************************************************************************************************
 *
 * Get SeGo Write Data Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetSeGoWriteDataResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetSeGoWriteDataResponse, 12 )
        BS_BITFIELD( GetSeGoWriteDataResponse,          "Command Code",         ucCommandCode,              0,  -8 ),
        BS_BITFIELD( GetSeGoWriteDataResponse,          "Address",              ucAddress,              1 * 8,  -8 ),
        BS_BITFIELD( GetSeGoWriteDataResponse,          "Byte Data",            ucByteData,             2 * 8,  -8 ),
        BS_BITFIELD( GetSeGoWriteDataResponse,          "Starting Address",     ucStartingAddress,      3 * 8,  -8 ),
        /*
         * Note that iUnpackBitStream() requires that fields of 32 bits or greater (i.e. byte arrays)
         * must be little-endian. Endianness shouldn't matter for a byte array anyway, so let's just
         * go with the flow and use 8 (little-endian) rather than -8 (big-endian)...
         */
        BS_BITFIELD( GetSeGoWriteDataResponse,          "Page Data",            ucPageData,             4 * 8,   8 * 8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetSeGoWriteDataResponse ) ;
}

/**************************************************************************************************
 *
 * Allegro Write Page 10 with Gen Ack Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pAllegroWritePage10wGenAckCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamAllegroWritePage10wGenAckCommand, 25 )
        BS_BITFIELD( AllegroWritePage10wGenAckCommand,          "Gen Ack Enable",       ucGenAckEnable,             0,  -1 ),
        BS_BITFIELD( AllegroWritePage10wGenAckCommand,          "Write 10 Enable",      ucWrite10Enable,            1,  -1 ),
        BS_BITFIELD( AllegroWritePage10wGenAckCommand,          "Tag ID",               ulTagId,                1 * 8,  -4 * 8 ),
        BS_BITFIELD( AllegroWritePage10wGenAckCommand,          "Page 10 Data",         ucPage10Data,           5 * 8,  -16 * 8 ),
        BS_BITFIELD( AllegroWritePage10wGenAckCommand,          "A/V Options",          ucAvOptions,           21 * 8,  -8 ),
        BS_BITFIELD( AllegroWritePage10wGenAckCommand,          "Timeout",              ucTimeout,             22 * 8,  -8 ),
        BS_BITFIELD( AllegroWritePage10wGenAckCommand,          "Condition Code",       ucConditionCode,       23 * 8,  -8 ),
        BS_BITFIELD( AllegroWritePage10wGenAckCommand,          "LCD Message Pointer",  ucLcdMessagePointer,   24 * 8,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamAllegroWritePage10wGenAckCommand ) ;
}

/**************************************************************************************************
 *
 * Seen Frame Counter Error Report
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSeenFrameCounterErrorReport( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSeenFrameCounterErrorReport, 3 )
        BS_BITFIELD( SeenFrameCounterErrorReport,       "Protocol",             ucProtocol,             0,  -8 ),
        BS_BITFIELD( SeenFrameCounterErrorReport,       "Seen Count",           uwSeenCount,            8,  -16 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSeenFrameCounterErrorReport ) ;
}

/**************************************************************************************************
 *
 * Seen Frame Counter Report
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSeenFrameCounterReport( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSeenFrameCounterReport, 3 )
        BS_BITFIELD( SeenFrameCounterReport,            "Protocol",             ucProtocol,             0,  -8 ),
        BS_BITFIELD( SeenFrameCounterReport,            "Seen Count",           uwSeenCount,            8,  -16 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSeenFrameCounterReport ) ;
}

/**************************************************************************************************
 *
 * Set IAG Write Data Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetIagWriteDataCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetIagWriteDataCommand, 3 )
        BS_BITFIELD( SetIagWriteDataCommand,            "Agency Id",            ucAgencyId,             1,  -7 ),
        BS_BITFIELD( SetIagWriteDataCommand,            "Plaza Id",             ucPlazaId,              9,  -7 ),
        BS_BITFIELD( SetIagWriteDataCommand,            "Lane Id",              ucLaneId,              19,  -5 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetIagWriteDataCommand ) ;
}

void
vSendIagWriteDataCommand(
    CommandInterface        *pCI,
    UCHAR                   ucAgencyId,
    UCHAR                   ucPlazaId,
    UCHAR                   ucLaneId
) {
    SetIagWriteDataCommand cmd ;
    cmd.ucAgencyId = ucAgencyId ;
    cmd.ucPlazaId = ucPlazaId ;
    cmd.ucLaneId = ucLaneId ;
    vPackAndSendCommand( pCI, CGI_ModeCommand, MCC_SetIagWriteData, &cmd, pSetIagWriteDataCommand() ) ;
}

/**************************************************************************************************
 *
 * Set SeGo Slot Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetSeGoSlotCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetSeGoSlotCommand, 1 )
        BS_BITFIELD( SetSeGoSlotCommand,                "Slot Number",          ucSlotNumber,           0,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetSeGoSlotCommand ) ;
}

void
vSendSetSeGoSlotCommand(
    CommandInterface        *pCI,
    UCHAR                   ucSlotNumber
) {
    SetSeGoSlotCommand cmd ;
    cmd.ucSlotNumber = ucSlotNumber ;
    vPackAndSendCommand( pCI, CGI_ModeCommand, MCC_SetSeGoSlot, &cmd, pSetSeGoSlotCommand() ) ;
}

void
vSendGetSeGoSlotCommand(
    CommandInterface        *pCI
) {
    vPackAndSendCommand( pCI, CGI_ModeCommand, MCC_GetSeGoSlot, NULL, NULL ) ;
}

/**************************************************************************************************
 *
 * Get SeGo Slot Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetSeGoSlotResponse( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetSeGoSlotResponse, 1 )
        BS_BITFIELD( GetSeGoSlotResponse,                "Slot Number",          ucSlotNumber,           0,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamGetSeGoSlotResponse ) ;
}

/**************************************************************************************************
 *
 * Set Neo Seen Count Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetNeoSeenCountCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetNeoSeenCountCommand, 5 )
        BS_BITFIELD( SetNeoSeenCountCommand,                    "Protocol",            ucProtocol,              0,  -8 ),
        BS_BITFIELD( SetNeoSeenCountCommand,                    "Seen Frame Counter",  uwSeenFrameCounter,      8,  -16 ),
        BS_BITFIELD( SetNeoSeenCountCommand,                    "Uniqueness Counter",  uwUniquenessCounter,    24,  -16 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetNeoSeenCountCommand ) ;
}

void
vSendSetNeoSeenCountCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UWORD                   uwSeenFrameCounter,
    UWORD                   uwUniquenessCounter
) {
    SetNeoSeenCountCommand cmd ;
    cmd.ucProtocol = ucProtocol ;
    cmd.uwSeenFrameCounter = uwSeenFrameCounter ;
    cmd.uwUniquenessCounter = uwUniquenessCounter ;
    vPackAndSendCommand( pCI, CGI_ModeCommand, MCC_SetNeoSeenCount, &cmd, pSetNeoSeenCountCommand() ) ;
}

/**************************************************************************************************
 *
 * Set Neo Seen Count Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetNeoSeenCountResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetNeoSeenCountResponse, 1 )
        BS_BITFIELD( SetNeoSeenCountResponse,                   "Protocol",            ucProtocol,              0,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetNeoSeenCountResponse ) ;
}

BS_BITSTREAM_INFO *
pGetNeoSeenCountCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetNeoSeenCountCommand, 1 )
        BS_BITFIELD( GetNeoSeenCountCommand,                    "Protocol",            ucProtocol,              0,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetNeoSeenCountCommand ) ;
}

/**************************************************************************************************
 *
 * Get Neo Seen Count Command
 *
 **************************************************************************************************/

void
vSendGetNeoSeenCountCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol
) {
    GetNeoSeenCountCommand cmd ;
    cmd.ucProtocol = ucProtocol ;
    vPackAndSendCommand( pCI, CGI_ModeCommand, MCC_GetNeoSeenCount, &cmd, pGetNeoSeenCountCommand() ) ;
}

/**************************************************************************************************
 *
 * Get Neo Seen Count Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetNeoSeenCountResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetNeoSeenCountResponse, 5 )
        BS_BITFIELD( GetNeoSeenCountResponse,                   "Protocol",                 ucProtocol,              0,  -8 ),
        BS_BITFIELD( GetNeoSeenCountResponse,                   "Seen Frame Counter",       uwSeenFrameCounter,      8,  -16 ),
        BS_BITFIELD( GetNeoSeenCountResponse,                   "Uniqueness Counter",       uwUniquenessCounter,    24,  -16 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetNeoSeenCountResponse ) ;
}

/**************************************************************************************************
 *
 * Set Tag Authentication Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetTagAuthenticationCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetTagAuthenticationCommand, 3 )
        BS_BITFIELD( SetTagAuthenticationCommand,               "Protocol",                     ucProtocol,              0,  -8 ),
        BS_BITFIELD( SetTagAuthenticationCommand,               "Reserved",                     ucReserved,              8,  -8 ),
        BS_BITFIELD( SetTagAuthenticationCommand,               "Authentication Configuration", ucAuthConfig,           16,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetTagAuthenticationCommand ) ;
}

void
vSendSetTagAuthenticationCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol,
    UCHAR                   ucAuthConfig
) {
    SetTagAuthenticationCommand cmd ;
    cmd.ucProtocol = ucProtocol ;
    cmd.ucAuthConfig = ucAuthConfig ;
    vPackAndSendCommand( pCI, CGI_ModeCommand, MCC_SetTagAuthentication, &cmd, pSetTagAuthenticationCommand() ) ;
}

/**************************************************************************************************
 *
 * Get Tag Authentication Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetTagAuthenticationCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetTagAuthenticationCommand, 2 )
        BS_BITFIELD( GetTagAuthenticationCommand,               "Protocol",            ucProtocol,              0,  -8 ),
        BS_BITFIELD( GetTagAuthenticationCommand,               "Reserved",            ucReserved,              8,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetTagAuthenticationCommand ) ;
}

void
vSendGetTagAuthenticationCommand(
    CommandInterface        *pCI,
    UCHAR                   ucProtocol
) {
    GetTagAuthenticationCommand cmd ;
    cmd.ucProtocol = ucProtocol ;
    vPackAndSendCommand( pCI, CGI_ModeCommand, MCC_GetTagAuthentication, &cmd, pGetTagAuthenticationCommand() ) ;
}

/**************************************************************************************************
 *
 * Get Tag Authentication Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetTagAuthenticationResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetTagAuthenticationResponse, 3 )
        BS_BITFIELD( SetTagAuthenticationCommand,               "Protocol",                     ucProtocol,              0,  -8 ),
        BS_BITFIELD( SetTagAuthenticationCommand,               "Reserved",                     ucReserved,              8,  -8 ),
        BS_BITFIELD( SetTagAuthenticationCommand,               "Authentication Configuration", ucAuthConfig,           16,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetTagAuthenticationResponse ) ;
}


void
vSendAllegroWritePage10wGenAckCommand(
    CommandInterface        *pCI,
    AviAllegroWritePage10wGenAck_Msg *p
) {
    UCHAR ucCommandFlags = 0 ;
    UCHAR ucRetrySetting ;
    
    vBsClear( pCI->pbsCommandBuilder ) ;
    if ( p->bGenAckEnable ) {
        ucCommandFlags = 1 ;
    }
    if ( p->bWritePage10Enable ) {
        ucCommandFlags |= 2 ;
    }
    
    vBsAppendByte( pCI->pbsCommandBuilder, ucCommandFlags ) ;                           /* Operation Enable Flags */
    
    ucRetrySetting = (UCHAR) ( ( pCI->pCfg->ucWritePage10RetryCount & 0x0F ) << 4 ) ;
    ucRetrySetting |= ( pCI->pCfg->ucGenAckRetryCount & 0x0F ) ;
    vBsAppendByte( pCI->pbsCommandBuilder, ucRetrySetting ) ;                           /* Retry counts */
    
    vBsAppendInt16( pCI->pbsCommandBuilder, 0xA003 ) ;                                  /* Transaction Record Type */
    vBsAppendInt16( pCI->pbsCommandBuilder, 200 ) ;                                     /* BitCount */
    
    vBsAppendByte( pCI->pbsCommandBuilder, p->ucOptions ) ;                             /* Options */
    vBsAppendInt16( pCI->pbsCommandBuilder, p->uwPageNumber ) ;                         /* Page Number */
    vBsAppendInt32( pCI->pbsCommandBuilder, p->ulTagID ) ;                              /* Tag ID */
    vBsAppendBytes( pCI->pbsCommandBuilder, p->ucPageData, 16 ) ;                       /* Page 10 Data */
    vBsAppendInt16( pCI->pbsCommandBuilder, 0xF00F ) ;                                  /* Transaction Type for second part */
    vBsAppendInt16( pCI->pbsCommandBuilder, 80 ) ;                                      /* Second BitCount (8 bytes data + 2 *HIDDEN* CRC bytes */
    vBsAppendByte( pCI->pbsCommandBuilder, p->ucAVOptions ) ;                           /* A/V Options */
    vBsAppendInt32( pCI->pbsCommandBuilder, p->ulTagID ) ;                              /* Tag ID AGAIN */
    vBsAppendByte( pCI->pbsCommandBuilder, p->ucTagSquelchTimeout ) ;                   /* Timeout */
    vBsAppendByte( pCI->pbsCommandBuilder, p->ucConditionCode ) ;                       /* Condition Code */
    vBsAppendByte( pCI->pbsCommandBuilder, p->ucLcdMessagePagePointer ) ;               /* LCD Page */
    
    vQueueCommandRequest( pCI, CGI_ModeCommand, MCC_SetAllegroWritePage10wGenAck, pCI->pbsCommandBuilder ) ;
}


void
vProcessModeCommandAsynchronousResponse(
    CommandInterface        *pCI,
    UWORD                   uwResponseCode,
    ByteString              *pbsData,
    BOOLEAN                 bWasBuffered
) {
    switch ( uwResponseCode ) {
        case MCC_AllegroReadResponse : {
            vHandleAllegroReadResponse( pCI, pbsData, bWasBuffered ) ;
            break ;
        }
        case MCC_AllegroWritePage10Response : {
            vHandleAllegroWritePage10Response( pCI, pbsData ) ;
            break ;
        }
        case MCC_StreamlinedWrite : {
            vHandleStreamlinedWriteResponse( pCI, pbsData, bWasBuffered ) ;
            break ;
        }
        case MCC_StreamlinedRead : {
            vHandleStreamlinedReadResponse( pCI, pbsData, bWasBuffered ) ;
            break ;
        }
        case MCC_ReadVerifyPage : {
            vHandleReadVerifyPageResponse( pCI, pbsData, bWasBuffered ) ;
            break ;
        }
        case MCC_GroupSelectEqualsResponse : {
            vHandleGroupSelectEqualsResponse( pCI, pbsData, bWasBuffered ) ;
            break ;
        }
        case MCC_SeenFrameCounterReport : {
            vHandleSeenFrameCounterReport( pCI, pbsData ) ;
            break ;
        }
        case MCC_CvisnReadResponse : {
            vHandleCvisnReadResponse( pCI, pbsData, bWasBuffered ) ;
            break ;
        }
        case MCC_CvisnSeenFrameCounterReport : {
            vHandleCvisnSeenFrameCounterReport( pCI, pbsData ) ;
            break ;
        }   
        case MCC_IagReadWriteAttemptResponse : {
            vHandleIagReadWriteAttemptResponse( pCI, pbsData, bWasBuffered ) ;
            break ;
        }
        case MCC_IagAdjacentLaneWriteFailedResponse : {
            vHandleIagAdjacentLaneWriteFailedResponse( pCI, pbsData, bWasBuffered ) ;
            break ;
        }
        case MCC_IagTagAlreadyProgrammedResponse : {
            vHandleIagTagAlreadyProgrammedResponse( pCI, pbsData ) ;
            break ;
        }
        case MCC_IagSeenFrameCounterReport : {
            vHandleIagSeenFrameCounterReport( pCI, pbsData ) ;
            break ;
        }
        case MCC_IagOrtAdjacentLaneWriteFailedResponse : {
            vHandleIagOrtAdjacentLaneWriteFailedResponse( pCI, pbsData, bWasBuffered ) ;
            break ;
        }
        case MCC_SeenFrameCounterErrorReport : {
            vHandleSeenFrameCounterErrorReport( pCI, pbsData ) ;
            break ;
        }
        case MCC_StreamlinedWriteTimeout : {
            vHandleStreamlinedWriteTimeoutResponse( pCI, pbsData ) ;
            break ;
        }
        case MCC_AllegroWritePage10TimeoutErrorResponse : {
            vHandleAllegroWritePage10TimeoutErrorResponse( pCI, pbsData ) ;
            break ;
        }
        case MCC_AllegroWritePage10TimeoutResponse : {
            vHandleAllegroWritePage10TimeoutResponse( pCI, pbsData ) ;
            break ;
        }
        case MCC_Title21ReadResponse : {
            vHandleTitle21ReadResponse( pCI, pbsData ) ;
            break ;
        }
        case MCC_AtaHalfFrameResponse : {
            vHandleAtaHalfFrameResponse( pCI, pbsData, bWasBuffered ) ;
            break ;
        }
        case MCC_AtaFullFrameResponse : {
            vHandleAtaFullFrameResponse( pCI, pbsData, bWasBuffered ) ;
            break ;
        }
        default : {
            CS_LPRINTF( "No handler for %s Mode Command group asynchronous response.\n", 
                sModeCommandResponse( pCI->pMemory, uwResponseCode ) ) ;
            break ;
        }
    }
}

PRIVATE UWORD
uwModeCommandGroupHandler(
    void                    *pvCGI,
    CommandMessageHeader    *pHdr,
    ByteString              *pbsData
) {
    CommandGroupInterface   *pCGI = pvCGI ;
    CommandInterface        *pCI = pCGI->pvCommandInterface ;
    
    UWORD uwCommandCode ;
    UWORD uwResponseCode ;
    UWORD uwResponseFlags = 0 ;
    pHdr = pHdr ;
    /*
     * All responses from this group use a 16 bit response code.
     */
    uwResponseCode = uwBsGetNextInt16( pbsData ) ;
    uwCommandCode = uwBsGetNextInt16( pbsData ) ;
    vLogCommandResponse( pCI, pCGI, uwResponseCode, uwCommandCode ) ;
    switch( uwResponseCode ) {
        case MCR_AsynchronousCommandInProgress : {
            switch ( uwCommandCode ) {
                case MCC_SetAllegroWritePage10wGenAck : {
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }
            }
            break ;
        }
        case MCR_AsynchronousCommandComplete : {
            switch ( uwCommandCode ) {
                case MCC_SetMode : {
                    /*
                     * Determine if this is a real command completion for the SetMode command
                     * or a mislabeled asynchronous response.   The only way to differentiate
                     * is by checking the amount of data payload.
                     */
                    if ( ulBsBytesRemaining( pbsData ) == 1 ) {
                        SetModeResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pSetModeResponse(), pbsData, &response, sizeof response ) ) {
                            
                            vModeChanged( pCI, response.ucSequenceNumber ) ;
                            

                            if ( pCI->eOpState == OpState_AwaitingModeChange ) {
                                if ( pCI->uwCurrentMode != 0 ) {
                                    vDeclareOperationalEvent( pCI, OpEvent_ReaderStarted ) ;
                                }
                            }

                            if ( pCI->eOpState == OpState_AwaitingReaderIdle ) {
                                if ( pCI->uwCurrentMode == 0 ) {
                                    vDeclareOperationalEvent( pCI, OpEvent_ReaderConfigurationStarting ) ;
                                }
                            }

                            if ( pCI->eOpState == OpState_AwaitingModeCommandStatus ) {
                                vDeclareOperationalEvent( pCI, OpEvent_ModeCommandStatusReported ) ;
                            }
                        }
                        vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    }
                    else {
                        /*
                         * Some of the Mode Command Asynchronous responses are reported as
                         * Asynchronous command completions for the SetMode command.
                         */
                        uwResponseCode = uwBsGetNextInt16( pbsData ) ;
                        vProcessModeCommandAsynchronousResponse( pCI, uwResponseCode, pbsData, FALSE ) ;
                    }
                    break ;
                }
                case MCC_GetMode : {
                    GetModeResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetModeResponse(), pbsData, &response, sizeof response ) ) {
                        vModeChanged( pCI, response.ucSequenceNumber ) ;
                        if ( pCI->eOpState == OpState_AwaitingActiveModeStatus ) {
                            vDeclareOperationalEvent( pCI, OpEvent_ActiveModeStatusReported ) ;
                        }
                        if ( pCI->eOpState == OpState_AwaitingModeCommandsCompletion ) {
                            vDeclareOperationalEvent( pCI, OpEvent_ModeCommandsCompleted ) ;
                        }
                        if ( pCI->eOpState == OpState_AwaitingModeCommandStatus ) {
                            vDeclareOperationalEvent( pCI, OpEvent_ModeCommandStatusReported ) ;
                        }
                        if ( pCI->eOpState == OpState_AwaitingModeCommandSettings ) {
                            vDeclareOperationalEvent( pCI, OpEvent_ModeCommandSettingsReported ) ;
                        }
                    }
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }
                case MCC_SetRetryCount : {
                    SetRetryCountResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pSetRetryCountResponse(), pbsData, &response, sizeof response ) ) {
                    }
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }
                case MCC_GetRetryCount : {
                    GetRetryCountResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetRetryCountResponse(), pbsData, &response, sizeof response ) ) {
                        if ( pCI->eOpState == OpState_AwaitingModeCommandSettings ) {
                            switch ( response.ucProtocol ) {
                                case Allegro_Protocol : {
                                    switch ( response.ucPageNumber ) {
                                        case 9 : {
                                            if ( pCI->pCfg->ucAllegroPage9RetryCount != response.ucRetryCount ) {
                                                vReportConfigurationDifference( pCI, "Allegro Page 9 Retry Count" ) ;
                                            }
                                            break ;
                                        }
                                        case 10 : {
                                            if ( pCI->pCfg->ucAllegroPage10RetryCount != response.ucRetryCount ) {
                                                vReportConfigurationDifference( pCI, "Allegro Page 10 Retry Count" ) ;
                                            }
                                            break ;
                                        }
                                        default : {
                                            break ;
                                        }
                                    }
                                    break ;
                                }
                                case SeGo_Protocol : {
                                    if ( response.ucPageNumber == 10 ) {
                                        if ( pCI->pCfg->ucSeGoPage10RetryCount != response.ucRetryCount ) {
                                            vReportConfigurationDifference( pCI, "SeGo Page 10 Retry Count" ) ;
                                        }
                                    }
                                    if ( response.ucPageNumber == 1 ) {
                                        if ( pCI->pCfg->ucSeGoPage1RetryCount != 0 ) {
                                            if ( pCI->pCfg->ucSeGoPage1RetryCount != response.ucRetryCount ) {
                                                vReportConfigurationDifference( pCI, "SeGo Page 1 Retry Count" ) ;
                                            }
                                        }
                                    }
                                    if ( response.ucPageNumber == 2 ) {
                                        if ( pCI->pCfg->ucSeGoPage2RetryCount != 0 ) {
                                            if ( pCI->pCfg->ucSeGoPage2RetryCount != response.ucRetryCount ) {
                                                vReportConfigurationDifference( pCI, "SeGo Page 2 Retry Count" ) ;
                                            }
                                        }
                                    }
                                    break ;
                                }
                                case Cvisn_Protocol : {
                                    break ;
                                }
                                case Iag_Protocol : {
                                    break ;
                                }
                                case Title21_Protocol : {
                                    if ( response.ucPageNumber == 0 ) {
                                        if ( pCI->pCfg->ucTitle21RetryCount != response.ucRetryCount ) {
                                            vReportConfigurationDifference( pCI, "Title21 Retry Count" ) ;
                                        }
                                    }
                                    break ;
                                }
                                default : {
                                    break ;
                                }
                            }
                        }
                    }
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }
                case MCC_SetSeenCount : {
                    SetSeenCountResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pSetSeenCountResponse(), pbsData, &response, sizeof response ) ) {
                    }
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }
                case MCC_GetSeenCount : {
                    GetLargeSeenCountResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetLargeSeenCountResponse(), pbsData, &response, sizeof response ) ) {
                        
                        if ( pCI->eOpState == OpState_AwaitingModeCommandSettings ) {
                            switch ( response.ucProtocol ) {
                                case Allegro_Protocol : {
                                    if ( pCI->pCfg->uwAllegroSeenFrameCounter != response.uwSeenFrameCounter ) {
                                        vReportConfigurationDifference( pCI, "Allegro Seen Frame Counter" ) ;
                                    }
                                    if ( pCI->pCfg->uwAllegroUniquenessCounter != response.uwUniquenessCounter ) {
                                        vReportConfigurationDifference( pCI, "Allegro Uniqueness Counter" ) ;
                                    }
                                    break ;
                                }
                                case SeGo_Protocol : {
                                    if ( pCI->pCfg->uwSeGoSeenFrameCounter != response.uwSeenFrameCounter ) {
                                        vReportConfigurationDifference( pCI, "SeGo Seen Frame Counter" ) ;
                                    }
                                    if ( pCI->pCfg->uwSeGoUniquenessCounter != response.uwUniquenessCounter ) {
                                        vReportConfigurationDifference( pCI, "SeGo Uniqueness Counter" ) ;
                                    }
                                    break ;
                                }
                                case Cvisn_Protocol : {
                                    if ( pCI->pCfg->uwCvisnSeenFrameCounter != response.uwSeenFrameCounter ) {
                                        vReportConfigurationDifference( pCI, "CVISN Seen Frame Counter" ) ;
                                    }
                                    if ( pCI->pCfg->uwCvisnUniquenessCounter != response.uwUniquenessCounter ) {
                                        vReportConfigurationDifference( pCI, "CVISN Uniqueness Counter" ) ;
                                    }
                                    break ;
                                }
                                case Iag_Protocol : {
                                    if ( pCI->pCfg->uwIagSeenFrameCounter != response.uwSeenFrameCounter ) {
                                        vReportConfigurationDifference( pCI, "IAG Seen Frame Counter" ) ;
                                    }
                                    if ( pCI->pCfg->uwIagUniquenessCounter != response.uwUniquenessCounter ) {
                                        vReportConfigurationDifference( pCI, "IAG Uniqueness Counter" ) ;
                                    }
                                    break ;
                                }
                                case Title21_Protocol : {
                                    if ( pCI->pCfg->uwTitle21SeenFrameCounter != response.uwSeenFrameCounter ) {
                                        vReportConfigurationDifference( pCI, "Title21 Seen Frame Counter" ) ;
                                    }
                                    if ( pCI->pCfg->uwTitle21UniquenessCounter != response.uwUniquenessCounter ) {
                                        vReportConfigurationDifference( pCI, "Title21 Uniqueness Counter" ) ;
                                    }
                                    break ;
                                }
                                case Ata_Protocol : {
                                    if ( pCI->pCfg->uwAtaSeenFrameCounter != response.uwSeenFrameCounter ) {
                                        vReportConfigurationDifference( pCI, "ATA Seen Frame Counter" ) ;
                                    }
                                    if ( pCI->pCfg->uwAtaUniquenessCounter != response.uwUniquenessCounter ) {
                                        vReportConfigurationDifference( pCI, "ATA Uniqueness Counter" ) ;
                                    }
                                    break ;
                                }
                                default : {
                                    break ;
                                }
                            }
                        }
                    }
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }
                case MCC_SetNeoSeenCount : {
                    SetNeoSeenCountResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pSetNeoSeenCountResponse(), pbsData, &response, sizeof response ) ) {
                    }
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }
                case MCC_GetNeoSeenCount : {
                    GetNeoSeenCountResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetNeoSeenCountResponse(), pbsData, &response, sizeof response ) ) {
                        if ( pCI->eOpState == OpState_AwaitingModeCommandSettings ) {
                            switch ( response.ucProtocol ) {
                                case SeGo_Protocol : {
                                    if ( pCI->pCfg->uwNeoSeenFrameCounter != response.uwSeenFrameCounter ) {
                                        vReportConfigurationDifference( pCI, "Neo Seen Frame Counter" ) ;
                                    }
                                    if ( pCI->pCfg->uwSeGoUniquenessCounter != response.uwUniquenessCounter ) {
                                        vReportConfigurationDifference( pCI, "SeGo Uniqueness Counter" ) ;
                                    }
                                    break ;
                                }
                                default : {
                                    break ;
                                }
                            }
                        }
                    }
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }
                case MCC_SetTagAuthentication : {
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }
                case MCC_GetTagAuthentication : {
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }
                case MCC_SetSeGoWriteData : {
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }
                case MCC_GetSeGoWriteData : {
                    GetSeGoWriteDataResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetSeGoWriteDataResponse(), pbsData, &response, sizeof response ) ) {
                        if ( pCI->eOpState == OpState_AwaitingModeCommandSettings ) {
                            if ( response.ucAddress != pCI->pCfg->ucSeGoWriteAddress ) {
                                vReportConfigurationDifference( pCI, "SeGo Write Address" ) ;
                            }
                            if ( response.ucByteData != pCI->pCfg->ucSeGoWriteByteData ) {
                                vReportConfigurationDifference( pCI, "SeGo Write Byte Data" ) ;
                            }
                            if ( response.ucStartingAddress != pCI->pCfg->ucSeGoWriteStartingAddress ) {
                                vReportConfigurationDifference( pCI, "SeGo Write Starting Address" ) ;
                            }
                            if ( memcmp ( response.ucPageData, pCI->pCfg->ucSeGoWritePageData, sizeof pCI->pCfg->ucSeGoWritePageData ) != 0 ) {
                                vReportConfigurationDifference( pCI, "SeGo Write Page Data" ) ;
                            }
                        }
                    }
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }
                case MCC_SetIagWriteData : {
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }
                case MCC_SetSeGoSlot : {
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }
                case MCC_GetSeGoSlot : {
                    GetSeGoSlotResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetSeGoSlotResponse(), pbsData, &response, sizeof response ) ) {
                        if ( pCI->eOpState == OpState_AwaitingModeCommandSettings ) {
                            if ( response.ucSlotNumber != pCI->pCfg->ucSeGoSlot ) {
                                vReportConfigurationDifference( pCI, "SeGo Slot" ) ;
                            }
                        }
                    }
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;                    
                    break ;
                }
                case MCC_GetAllegroWritePage10wGenAck : {    
                    vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
                    break ;
                }

                default : {
                    vProcessModeCommandAsynchronousResponse( pCI, uwCommandCode, pbsData, FALSE ) ;
                    break ;
                }
            }
            break ;
        }
        case MCR_AsynchronousCommandTimeoutError : {
            /*
             * Several timeout and error responses are reported with this ResponseCode
             */
            vProcessModeCommandAsynchronousResponse( pCI, uwCommandCode, pbsData, FALSE ) ;
            break ;
        }
        default : {
            vBsSetIndex( pbsData, (ULONGWORD) ( ulBsIndex( pbsData ) - 2 ) ) ; // Back up over command code
            uwResponseFlags = uwHandleCommonResponses( pCI, pCGI, uwResponseCode, pbsData ) ;
            break ;
        }
    }
    return( uwResponseFlags ) ;
}

UWORD
uwModeCommandGroupInitializer(
    CommandGroupInterface   *pCGI
) {
    CommandInterface        *pCI = (CommandInterface*) pCGI->pvCommandInterface ;
    
    pCGI->pHandler = uwModeCommandGroupHandler ;
    
    pCI->uwCurrentMode = 0 ;
    pCI->uwRequestedMode = pCI->pCfg->uwDefaultMode ;
    pCI->bModeChangeInProgress = FALSE ;
    return( 0 ) ;
}
