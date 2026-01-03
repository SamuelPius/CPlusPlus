#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_DigitalIo.c - MPI6000 Digital I/O Command Group functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains functions which implement the Digital I/O
*   Command Group for the MPI6000 driver.
*
*+  Revision History:
*       26-May-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_ITransport.h"
#include "mpi6000_groupinterface.h"
#include "mpi6000_bitstreams.h"
#include "mpi6000_digitalio.h"
#include "mpi6000_events.h"

CHAR *
sDigitalIoCommand(
    TemporaryMemory *pMemory,
    DigitalIoCommand eDIC
) {
    CS_VALUE_MAP_BEGIN( mapDigitalIoCommand )
        CS_VALUE_MAP( "SetRfControl",                           DIC_SetRfControl ),
        CS_VALUE_MAP( "GetRfControl",                           DIC_GetRfControl ),
        CS_VALUE_MAP( "SetExternalInterruptControl",            DIC_SetExternalInterruptControl ),
        CS_VALUE_MAP( "GetExternalInterruptControl",            DIC_GetExternalInterruptControl ),
    CS_VALUE_MAP_END

    return( sFormatConstant( pMemory, mapDigitalIoCommand, (ULONGWORD) eDIC ) ) ;
}

CHAR *
sDigitalIoResponse(
    TemporaryMemory *pMemory,
    DigitalIoResponse eDIR
) {
    CS_VALUE_MAP_BEGIN( mapDigitalIoResponse )
        CS_VALUE_MAP( "LightCurtainResponse",                   DIR_LightCurtainResponse ),
    CS_VALUE_MAP_END

    return( sFormatResponseCode( pMemory, mapDigitalIoResponse, (ULONGWORD) eDIR ) ) ;
}

/**************************************************************************************************
 *
 * Set RF Control Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetRfControlCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetRfControlCommand, 1 )
        BS_BITFIELD( SetRfControlCommand,                   "RF Control",       ucRfControl,            0,   -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetRfControlCommand ) ;
}

void
vSendSetRfControlCommand(
    CommandInterface        *pCI,
    UCHAR                   ucRfControl
) {
    SetRfControlCommand cmd ;
    cmd.ucRfControl = ucRfControl ;
    vPackAndSendCommand( pCI, CGI_DigitalIo, DIC_SetRfControl, &cmd, pSetRfControlCommand() ) ;
}

/**************************************************************************************************
 *
 * Get RF Control Command
 *
 **************************************************************************************************/

void
vSendGetRfControlCommand(
    CommandInterface        *pCI
) {
    vPackAndSendCommand( pCI, CGI_DigitalIo, DIC_GetRfControl, NULL, NULL ) ;
}

/**************************************************************************************************
 *
 * Get RF Control Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetRfControlResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetRfControlResponse, 1 )
        BS_BITFIELD( GetRfControlResponse,               "RF Control",         ucRfControl,           0,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetRfControlResponse ) ;
}

/**************************************************************************************************
 *
 * Set External Interrupt Control Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetExternalInterruptControlCommand( void ) {
   
    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetExternalInterruptControlCommand, 6 )
        BS_BITFIELD( SetExternalInterruptControlCommand,    "Lead Time",        uwLeadTime,             0,  -16 ),
        BS_BITFIELD( SetExternalInterruptControlCommand,    "Lag Time",         uwLagTime,          2 * 8,  -16 ),
        BS_BITFIELD( SetExternalInterruptControlCommand,    "Polarity",         ucPolarity,         4 * 8,   -8 ),
        BS_BITFIELD( SetExternalInterruptControlCommand,    "Event Mode",       ucEventMode,        5 * 8,   -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetExternalInterruptControlCommand ) ;
}

void
vSendSetExternalInterruptControlCommand(
    CommandInterface        *pCI,
    UWORD                   uwLeadTime,
    UWORD                   uwLagTime,
    UCHAR                   ucPolarity,
    UCHAR                   ucEventMode
) {
    SetExternalInterruptControlCommand cmd ;
    cmd.uwLeadTime = uwLeadTime ;
    cmd.uwLagTime = uwLagTime ;
    cmd.ucPolarity = ucPolarity ;
    cmd.ucEventMode = ucEventMode ;
    vPackAndSendCommand( pCI, CGI_DigitalIo, DIC_SetExternalInterruptControl, &cmd, pSetExternalInterruptControlCommand() ) ;
}


UWORD
uwDigitalIoGroupHandler(
    void                    *pvCGI,
    CommandMessageHeader    *pHdr,
    ByteString              *pbsData
) {
    UWORD uwResponseFlags = 0 ;
    UWORD uwCommandCode ;
    CommandGroupInterface   *pCGI = pvCGI ;
    CommandInterface        *pCI = pCGI->pvCommandInterface ;
    
    UWORD                   uwResponseCode = uwBsGetNextInt16( pbsData ) ;
    pHdr = pHdr ;
    switch ( uwResponseCode ) {
        case GIR_AsynchronousCommandComplete : {
            uwCommandCode = uwBsGetNextInt16( pbsData ) ;
            vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;            
            
            switch ( uwCommandCode ) {
                case DIC_SetRfControl : {
                    break ;
                }
                case DIC_GetRfControl : {
                    GetRfControlResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetRfControlResponse(), pbsData, &response, sizeof response ) ) {
                        if ( pCI->eOpState == OpState_AwaitingModeCommandSettings ) {
                            if ( response.ucRfControl != pCI->pCfg->ucRfControl ) {
                                vReportConfigurationDifference( pCI, "RF Control" ) ;
                            }
                        }
                        if ( pCI->eOpState == OpState_AwaitingRfControlStatus ) {
                            if ( response.ucRfControl != pCI->pCfg->ucRfControl ) {
                                vReportConfigurationDifference( pCI, "RF Control" ) ;
                            }

                            vDeclareOperationalEvent( pCI, OpEvent_RfControlStatusReported ) ;
                        }
                    }

                }
                case DIC_SetExternalInterruptControl : {
                    break ;
                }
                case DIC_GetExternalInterruptControl : {
                    break ;
                }
                default : {
                    vLogNoCommandResponseHandler( pCI, pCGI, uwResponseCode, uwCommandCode ) ;
                    break ;
                }
            }
            
            break ;
        }
        case DIR_LightCurtainResponse : {
            vHandleLightCurtainResponse( pCI, pbsData, FALSE ) ;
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
uwDigitalIoGroupInitializer(
    CommandGroupInterface   *pCGI
) {
    pCGI->pHandler = uwDigitalIoGroupHandler ;
    return( 0 ) ;
}

