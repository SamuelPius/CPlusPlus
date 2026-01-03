#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_TagConfiguration.c - MPI6000 Tag Transaction Configuration Group functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*
*+  Revision History:
*       25-May-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_groupinterface.h"
#include "mpi6000_tagconfiguration.h"
#include "mpi6000_events.h"


CHAR *
sTagTransactionConfigurationCommand(
    CommandInterface    *pCI,
    TagTransactionConfigurationCommand eTCC
) {
    CS_VALUE_MAP_BEGIN( mapTagTransactionConfigurationCommand )
        CS_VALUE_MAP( "SetTdmParameters",                       TCC_SetTdmParameters ),
        CS_VALUE_MAP( "GetTdmParameters",                       TCC_GetTdmParameters ),
        CS_VALUE_MAP( "SetAsynchronousResponseAppendData",      TCC_SetAsynchronousResponseAppendData ),
        CS_VALUE_MAP( "GetAsynchronousResponseAppendData",      TCC_GetAsynchronousResponseAppendData ),
        CS_VALUE_MAP( "SetTestTagControl",                      TCC_SetTestTagControl ),
        CS_VALUE_MAP( "GetTestTagControl",                      TCC_GetTestTagControl ),
        CS_VALUE_MAP( "SetTagCommandMode",                      TCC_SetTagCommandMode ),
        CS_VALUE_MAP( "GetTagCommandMode",                      TCC_GetTagCommandMode ),
        CS_VALUE_MAP( "SetTransactionConfiguration",            TCC_SetTransactionConfiguration ),
        CS_VALUE_MAP( "GetTransactionConfiguration",            TCC_GetTransactionConfiguration ),
        CS_VALUE_MAP( "SetTransactionStateMachine",             TCC_SetTransactionStateMachine ),
        CS_VALUE_MAP( "GetTransactionStateMachine",             TCC_GetTransactionStateMachine ),
        CS_VALUE_MAP( "SetTxBuffer",                            TCC_SetTxBuffer ),
        CS_VALUE_MAP( "GetTxBuffer",                            TCC_GetTxBuffer ),
        CS_VALUE_MAP( "SetEnDecCommandMode",                    TCC_SetEnDecCommandMode ),
        CS_VALUE_MAP( "GetEnDecCommandMode",                    TCC_GetEnDecCommandMode ),
        CS_VALUE_MAP( "GetTagInterfaceStatus",                  TCC_GetTagInterfaceStatus ),

        CS_VALUE_MAP( "SetDutyCycle",                           TCC_SetDutyCycle ),
        CS_VALUE_MAP( "GetDutyCycle",                           TCC_GetDutyCycle ),
        
        CS_VALUE_MAP( "RunCheckTag",                            TCC_RunCheckTag ),

        CS_VALUE_MAP( "SetMasterSlaveMode",                     TCC_SetMasterSlaveMode ),
        CS_VALUE_MAP( "GetMasterSlaveMode",                     TCC_GetMasterSlaveMode ),

        CS_VALUE_MAP( "SetProtocolSlot",                        TCC_SetProtocolSlot ),
        CS_VALUE_MAP( "GetProtocolSlot",                        TCC_GetProtocolSlot ),
    CS_VALUE_MAP_END

    /*
     * These following values collide in the IAG and ATA configuations
     */
    CS_VALUE_MAP_BEGIN( mapIagTagTransactionConfigurationCommand )
        CS_VALUE_MAP( "SetIagLocalWindowTimeout",               TCC_SetIagLocalWindowTimeout ),
        CS_VALUE_MAP( "GetIagLocalWindowTimeout",               TCC_GetIagLocalWindowTimeout ),
        CS_VALUE_MAP( "SetIagSlot",                             TCC_SetIagSlot ),
        CS_VALUE_MAP( "GetIagSlot",                             TCC_GetIagSlot ),
    CS_VALUE_MAP_END

    CS_VALUE_MAP_BEGIN( mapAtaTagTransactionConfigurationCommand )
        CS_VALUE_MAP( "SetAntennaMux",                          TCC_SetAntennaMux ),
        CS_VALUE_MAP( "GetAntennaMux",                          TCC_GetAntennaMux ),
    CS_VALUE_MAP_END

    CHAR *sMappedName = sMapValueToString( mapTagTransactionConfigurationCommand,(ULONGWORD) eTCC ) ;
    CHAR *sDisplay = pcAllocateTemporaryMemory( pCI->pMemory, 64 ) ;
    if ( sMappedName == NULL ) {
        if ( pCI->pCfg->bReaderSupportsIag ) {
            sMappedName = sMapValueToString( mapIagTagTransactionConfigurationCommand, (ULONGWORD) eTCC ) ;
        }
    }
    if ( sMappedName == NULL ) {
        if ( pCI->pCfg->bReaderSupportsAta ) {
            sMappedName = sMapValueToString( mapAtaTagTransactionConfigurationCommand, (ULONGWORD) eTCC ) ;
        }
    }
    if ( sMappedName != NULL ) {
        sprintf( sDisplay, "%s (0x%04x)", sMappedName, eTCC ) ;
    }
    else {
        sprintf( sDisplay, "0x%04x", eTCC ) ;
    }
    return( sDisplay ) ;
}

CHAR *
sTagTransactionConfigurationResponse(
    TemporaryMemory *pMemory,
    TagTransactionConfigurationResponse eTCR
) {
    CS_VALUE_MAP_BEGIN( mapTagTransactionConfigurationResponse )
        CS_VALUE_MAP( "SynchronousCommandComplete",             TCR_SynchronousCommandComplete ),
    CS_VALUE_MAP_END
    
    return( sFormatResponseCode( pMemory, mapTagTransactionConfigurationResponse, (ULONGWORD) eTCR ) ) ;
}

/**************************************************************************************************
 *
 * Set TDM Parameters
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetTdmParametersCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetTdmParametersCommand, 8 )
        BS_BITFIELD( SetTdmParametersCommand,   "TDM Slave",                bTdmSlave,                  7,  -1 ),
        BS_BITFIELD( SetTdmParametersCommand,   "TDM Master",               bTdmMaster,                 6,  -1 ),
        BS_BITFIELD( SetTdmParametersCommand,   "GPS Slave Enable",         bGpsSlaveEnable,            5,  -1 ),
        BS_BITFIELD( SetTdmParametersCommand,   "GPS Master Enable",        bGpsMasterEnable,           4,  -1 ),
        BS_BITFIELD( SetTdmParametersCommand,   "Synchronization Period",   uwSynchronizationPeriod,    8, -16 ),
        BS_BITFIELD( SetTdmParametersCommand,   "Transaction Duration",     uwTransactionDuration,     24, -16 ),
        BS_BITFIELD( SetTdmParametersCommand,   "Transaction Delay",        uwTransactionDelay,        40, -16 ),
        BS_BITFIELD( SetTdmParametersCommand,   "Slave Select Count",       ucSlaveSelectCount,        56,  -8 ),
    BS_BITSTREAM_TABLE_END
    
    return( bitstreamSetTdmParametersCommand ) ;
}

/**************************************************************************************************
 *
 * Get TDM Parameters
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetTdmParametersResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetTdmParametersResponse, 8 )
        BS_BITFIELD( GetTdmParametersResponse,   "TDM Slave",                bTdmSlave,                  7,  -1 ),
        BS_BITFIELD( GetTdmParametersResponse,   "TDM Master",               bTdmMaster,                 6,  -1 ),
        BS_BITFIELD( GetTdmParametersResponse,   "GPS Slave Enable",         bGpsSlaveEnable,            5,  -1 ),
        BS_BITFIELD( GetTdmParametersResponse,   "GPS Master Enable",        bGpsMasterEnable,           4,  -1 ),
        BS_BITFIELD( GetTdmParametersResponse,   "Synchronization Period",   uwSynchronizationPeriod,    8, -16 ),
        BS_BITFIELD( GetTdmParametersResponse,   "Transaction Duration",     uwTransactionDuration,     24, -16 ),
        BS_BITFIELD( GetTdmParametersResponse,   "Transaction Delay",        uwTransactionDelay,        40, -16 ),
        BS_BITFIELD( GetTdmParametersResponse,   "Slave Select Count",       ucSlaveSelectCount,        56,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetTdmParametersResponse ) ;
}

/**************************************************************************************************
 *
 * Set Asynchronous Response Append Data
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetAsynchronousResponseAppendData( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetAsynchronousResponseAppendData, 1 )
        BS_BITFIELD( SetAsynchronousResponseAppendData, "Append Data Control",  bAppendDataControl,      7,  -1 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetAsynchronousResponseAppendData ) ;
}

/**************************************************************************************************
 *
 * Get Asynchronous Response Append Data
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetAsynchronousResponseAppendData( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetAsynchronousResponseAppendData, 1 )
        BS_BITFIELD( GetAsynchronousResponseAppendData, "Append Data Control",  bAppendDataControl,      7,  -1 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetAsynchronousResponseAppendData ) ;
}

/**************************************************************************************************
 *
 * Get Tag Interface Status
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetTagInterfaceStatusResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetTagInterfaceStatusResponse, 4 )
        BS_BITFIELD( GetTagInterfaceStatusResponse, "Module Number",        uwModuleNumber,             0, -16 ),
        BS_BITFIELD( GetTagInterfaceStatusResponse, "Error Number",         uwErrorNumber,             16, -16 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetTagInterfaceStatusResponse ) ;
}

/**************************************************************************************************
 *
 * Set Duty Cycle Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetDutyCycleCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetDutyCycleCommand, 3 )
        BS_BITFIELD( SetDutyCycleCommand,           "Protocol",             ucProtocol,                 0, -8 ),
        BS_BITFIELD( SetDutyCycleCommand,           "Protocol Qualifier",   ucQualifier,                8, -8 ),
        BS_BITFIELD( SetDutyCycleCommand,           "Rx Length",            ucRxLength,                16, -3 ),
        BS_BITFIELD( SetDutyCycleCommand,           "Duty Cycle",           ucDutyCycle,               19, -5 ), 
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetDutyCycleCommand ) ;
}

void
vSendSetDutyCycleCommand(
    CommandInterface    *pCI,
    UCHAR               ucProtocol,
    UCHAR               ucQualifier,
    UCHAR               ucRxLength,
    UCHAR               ucDutyCycle
) {
    SetDutyCycleCommand cmd ;
    cmd.ucProtocol = ucProtocol ;
    cmd.ucQualifier = ucQualifier ;
    cmd.ucRxLength = ucRxLength ;
    cmd.ucDutyCycle = ucDutyCycle ;
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_SetDutyCycle, &cmd, pSetDutyCycleCommand() ) ;
}

/**************************************************************************************************
 *
 * Run Check Tag Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pRunCheckTagCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamRunCheckTagCommand, 1 )
        BS_BITFIELD( RunCheckTagCommand,            "Protocol",             ucProtocol,                 0, -4 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamRunCheckTagCommand ) ;
}

void
vSendRunCheckTagCommand(
    CommandInterface    *pCI,
    UCHAR               ucProtocol
) {
    RunCheckTagCommand cmd ;
    cmd.ucProtocol = ucProtocol ;
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_RunCheckTag, &cmd, pRunCheckTagCommand() ) ;
}

/**************************************************************************************************
 *
 * Set IAG Local Window Timeout Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetIagLocalWindowTimeoutCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetIagLocalWindowTimeoutCommand, 2 )
        BS_BITFIELD( SetIagLocalWindowTimeoutCommand,   "Timeout Window",   uwTimeoutWindow,    0, -16 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetIagLocalWindowTimeoutCommand ) ;
}

void
vSendIagLocalWindowTimeout(
    CommandInterface    *pCI,
    UWORD                uwTimeoutWindow
) {
    SetIagLocalWindowTimeoutCommand cmd ;
    cmd.uwTimeoutWindow = uwTimeoutWindow ;
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_SetIagLocalWindowTimeout, &cmd, pSetIagLocalWindowTimeoutCommand() ) ;
}

/**************************************************************************************************
 *
 * Get IAG Local Window Timeout Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetIagLocalWindowTimeoutResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetIagLocalWindowTimeoutResponse, 2 )
        BS_BITFIELD( GetIagLocalWindowTimeoutResponse,   "Timeout Window",   uwTimeoutWindow,    0, -16 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetIagLocalWindowTimeoutResponse ) ;
}

void
vSendGetIagLocalWindowTimeoutCommand(
    CommandInterface    *pCI
) {
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_GetIagLocalWindowTimeout, NULL, NULL ) ;
}


/**************************************************************************************************
 *
 * Set IAG Slot
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetIagSlotCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetIagSlotCommand, 1 )
        BS_BITFIELD( SetIagSlotCommand,   "Slot",           ucSlot,         0, -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetIagSlotCommand ) ;
}

void
vSendIagSlot(
    CommandInterface    *pCI,
    UCHAR               ucSlot
) {
    SetIagSlotCommand cmd ;
    cmd.ucSlot = ucSlot ;
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_SetIagSlot, &cmd, pSetIagSlotCommand() ) ;
}

/**************************************************************************************************
 *
 * Get IAG Slot
 *
 **************************************************************************************************/

void
vSendGetIagSlotCommand(
    CommandInterface    *pCI
) {
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_GetIagSlot, NULL, NULL ) ;
}

BS_BITSTREAM_INFO *
pGetIagSlotResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetIagSlotResponse, 1 )
        BS_BITFIELD( GetIagSlotResponse,   "Slot",           ucSlot,         0, -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetIagSlotResponse ) ;
}


/**************************************************************************************************
 *
 * Set Antenna Mux Command (ATA)
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetAntennaMuxCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetAntennaMuxCommand, 1 )
        BS_BITFIELD( SetAntennaMuxCommand,          "Number Of Antennas",       ucNumberOfAntennas,       6, -2 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetAntennaMuxCommand ) ;
}

void
vSendSetAntennaMuxCommand(
    CommandInterface    *pCI,
    UCHAR               ucNumberOfAntennas
) {
    SetAntennaMuxCommand cmd ;
    cmd.ucNumberOfAntennas = ucNumberOfAntennas ;
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_SetAntennaMux, &cmd, pSetAntennaMuxCommand() ) ;
}

/**************************************************************************************************
 *
 * Get Antenna Mux Response (ATA)
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetAntennaMuxResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetAntennaMuxResponse, 1 )
        BS_BITFIELD( GetAntennaMuxCommand,          "Number Of Antennas",       ucNumberOfAntennas,       6, -2 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetAntennaMuxResponse ) ;
}

void
vSendGetAntennaMuxCommand(
    CommandInterface    *pCI
) {
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_GetAntennaMux, NULL, NULL ) ;
}

/**************************************************************************************************
 *
 * Set Master/Slave Mode Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetMasterSlaveModeCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetMasterSlaveModeCommand, 2 )
        BS_BITFIELD( SetMasterSlaveModeCommand,   "Slave",                    bSlave,                  7,  -1 ),
        BS_BITFIELD( SetMasterSlaveModeCommand,   "Master",                   bMaster,                 6,  -1 ),
        BS_BITFIELD( SetMasterSlaveModeCommand,   "GPS Secondary",            bGpsSecondary,           5,  -1 ),
        BS_BITFIELD( SetMasterSlaveModeCommand,   "GPS Primary",              bGpsPrimary,             4,  -1 ),
        BS_BITFIELD( SetMasterSlaveModeCommand,   "Slave Select Count",       ucSlaveSelectCount,      8,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetMasterSlaveModeCommand ) ;
}

/**************************************************************************************************
 *
 * Get Master/Slave Mode Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetMasterSlaveModeResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetMasterSlaveModeResponse, 2 )
        BS_BITFIELD( GetMasterSlaveModeResponse,  "Slave",                    bSlave,                  7,  -1 ),
        BS_BITFIELD( GetMasterSlaveModeResponse,  "Master",                   bMaster,                 6,  -1 ),
        BS_BITFIELD( GetMasterSlaveModeResponse,  "GPS Secondary",            bGpsSecondary,           5,  -1 ),
        BS_BITFIELD( GetMasterSlaveModeResponse,  "GPS Primary",              bGpsPrimary,             4,  -1 ),
        BS_BITFIELD( GetMasterSlaveModeResponse,  "Slave Select Count",       ucSlaveSelectCount,      8,  -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetMasterSlaveModeResponse ) ;
}

/**************************************************************************************************
 *
 * Set Protocol Slot Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pSetProtocolSlotCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamSetProtocolSlotCommand, 2 )
        BS_BITFIELD( SetProtocolSlotCommand,          "Protocol",       ucProtocol,       0, -8 ),
        BS_BITFIELD( SetProtocolSlotCommand,          "Slot",           ucSlot,           8, -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamSetProtocolSlotCommand ) ;
}

/**************************************************************************************************
 *
 * Get Protocol Slot Command
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetProtocolSlotCommand( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetProtocolSlotCommand, 1 )
        BS_BITFIELD( GetProtocolSlotCommand,          "Protocol",       ucProtocol,       0, -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetProtocolSlotCommand ) ;
}

/**************************************************************************************************
 *
 * Get Protocol Slot Response
 *
 **************************************************************************************************/

BS_BITSTREAM_INFO *
pGetProtocolSlotResponse( void ) {

    BS_BITSTREAM_TABLE_BEGIN( bitstreamGetProtocolSlotResponse, 2 )
        BS_BITFIELD( SetProtocolSlotCommand,          "Protocol",       ucProtocol,       0, -8 ),
        BS_BITFIELD( SetProtocolSlotCommand,          "Slot",           ucSlot,           8, -8 ),
    BS_BITSTREAM_TABLE_END

    return( bitstreamGetProtocolSlotResponse ) ;
}


void
vSendTDMParameters(
    CommandInterface        *pCI
) {
    SetTdmParametersCommand command ;
    command.bTdmMaster = pCI->pCfg->ucTdmMasterEnable ;
    command.bTdmSlave = pCI->pCfg->ucTdmSlaveEnable ;
    command.bGpsSlaveEnable = pCI->pCfg->ucTdmGpsSlaveEnable ;
    command.bGpsMasterEnable = pCI->pCfg->ucTdmGpsMasterEnable ;
    command.uwSynchronizationPeriod = pCI->pCfg->uwTdmSynchronizationPeriod ;
    command.uwTransactionDuration = pCI->pCfg->uwTdmTransactionDuration ;
    command.uwTransactionDelay = pCI->pCfg->uwTdmTransactionDelay ;
    command.ucSlaveSelectCount = pCI->pCfg->ucTdmSlaveSelectCount ;
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_SetTdmParameters, &command, pSetTdmParametersCommand() ) ;
}

void
vSendGetTDMParametersCommand(
    CommandInterface        *pCI
) {
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_GetTdmParameters, NULL, NULL ) ;
}


void
vSendAsychronousResponseAppendDataControl(
    CommandInterface        *pCI,
    BOOLEAN                 bAppendData
) {
    SetAsynchronousResponseAppendData command ;
    command.bAppendDataControl = bAppendData ;
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_SetAsynchronousResponseAppendData, &command, pSetAsynchronousResponseAppendData() ) ;
}


void
vRequestAsynchronousResponseAppendDataControl(
    CommandInterface        *pCI
) {
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_GetAsynchronousResponseAppendData, NULL, NULL ) ;
}

void
vSendSetMasterSlaveModeCommand(
    CommandInterface        *pCI
) {
    SetMasterSlaveModeCommand command ;
    command.bMaster = pCI->pCfg->ucTdmMasterEnable ;
    command.bSlave = pCI->pCfg->ucTdmSlaveEnable ;
    command.bGpsSecondary = pCI->pCfg->ucTdmGpsSlaveEnable ;
    command.bGpsPrimary = pCI->pCfg->ucTdmGpsMasterEnable ;
    command.ucSlaveSelectCount = pCI->pCfg->ucTdmSlaveSelectCount ;
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_SetMasterSlaveMode, &command, pSetMasterSlaveModeCommand() ) ;
}

void
vSendGetMasterSlaveModeCommand(
    CommandInterface        *pCI
) {
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_GetMasterSlaveMode, NULL, NULL ) ;
}


void
vSendSetProtocolSlotCommand(
    CommandInterface    *pCI,
    UCHAR               ucProtocol,
    UCHAR               ucSlot
) {
    SetProtocolSlotCommand cmd ;
    cmd.ucProtocol = ucProtocol ;
    cmd.ucSlot = ucSlot ;
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_SetProtocolSlot, &cmd, pSetProtocolSlotCommand() ) ;
}

void
vSendGetProtocolSlotCommand(
    CommandInterface    *pCI,
    UCHAR               ucProtocol
) {
    GetProtocolSlotCommand cmd ;
    cmd.ucProtocol = ucProtocol ;
    vPackAndSendCommand( pCI, CGI_TagTransactionConfiguration, TCC_GetProtocolSlot, &cmd, pGetProtocolSlotCommand() ) ;
}


UWORD
uwTagTransactionConfigurationGroupHandler(
    void                    *pvCGI,
    CommandMessageHeader    *pHdr,
    ByteString              *pbsData
) {
    CommandGroupInterface *pCGI = pvCGI ;
    CommandInterface *pCI = pCGI->pvCommandInterface ;
    UWORD uwResponseCode ;
    UWORD uwCommandCode ;
    UWORD uwResponseFlags = 0 ;
    pHdr = pHdr ;
    /*
     * All responses from this group use a 16 bit response code.
     */
    uwResponseCode = uwBsGetNextInt16( pbsData ) ;
    switch ( uwResponseCode ) {
        case TCR_AsynchronousCommandComplete : {
            vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
            uwCommandCode = uwBsGetNextInt16( pbsData ) ;
            switch ( uwCommandCode ) {            
                case TCC_SetTdmParameters : {
                    break ;
                }
                case TCC_GetTdmParameters : {
                    GetTdmParametersResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetTdmParametersResponse(), pbsData, &response, sizeof response ) ) {
                        
                        if ( pCI->eOpState == OpState_AwaitingTagConfigurationSettings ) {

                            if ( response.bTdmMaster != pCI->pCfg->ucTdmMasterEnable ) {
                                vReportConfigurationDifference( pCI, "TDM Master Enable" ) ;
                            }
                            if ( response.bTdmSlave != pCI->pCfg->ucTdmSlaveEnable ) {
                                vReportConfigurationDifference( pCI, "TDM Slave Enable" ) ;
                            }
                            if ( response.bGpsMasterEnable != pCI->pCfg->ucTdmGpsMasterEnable ) {
                                vReportConfigurationDifference( pCI, "TDM GPS Master Enable" ) ;
                            }
                            if ( response.bGpsSlaveEnable != pCI->pCfg->ucTdmGpsSlaveEnable ) {
                                vReportConfigurationDifference( pCI, "TDM GPS Slave Enable" ) ;
                            }
                            
                            if ( response.uwSynchronizationPeriod != pCI->pCfg->uwTdmSynchronizationPeriod ) {
                                vReportConfigurationDifference( pCI, "TDM Synchronization Period" ) ;
                            }
                            if ( response.uwTransactionDelay != pCI->pCfg->uwTdmTransactionDelay ) {
                                vReportConfigurationDifference( pCI, "TDM Transaction Delay" ) ;
                            }
                            if ( response.uwTransactionDuration != pCI->pCfg->uwTdmTransactionDuration ) {
                                vReportConfigurationDifference( pCI, "TDM Transaction Duration" ) ;
                            }
                            if ( response.ucSlaveSelectCount != pCI->pCfg->ucTdmSlaveSelectCount ) {
                                vReportConfigurationDifference( pCI, "TDM Slave Select Count" ) ;
                            }

                            vDeclareOperationalEvent( pCI, OpEvent_TagConfigurationSettingsReported ) ;
                        }
                    }
                    break ;
                }

                case TCC_SetAsynchronousResponseAppendData : {
                    break ;
                }
                case TCC_GetAsynchronousResponseAppendData : {
                    GetAsynchronousResponseAppendData response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetAsynchronousResponseAppendData(), pbsData, &response, sizeof response ) ) {
                        vDeclareOperationalEvent( pCI, OpEvent_TagConfigurationStatusReported ) ;
                    }
                    break ;
                }
                case TCC_GetTagInterfaceStatus : {
                    GetTagInterfaceStatusResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetTagInterfaceStatusResponse(), pbsData, &response, sizeof response ) ) {
                        vDeclareOperationalEvent( pCI, OpEvent_TagConfigurationStatusReported ) ;
                    }
                    break ;
                }
                case TCC_SetDutyCycle : {
                    break ;
                }
                case TCC_SetIagLocalWindowTimeout : {
                    break ;
                }
                case TCC_GetIagLocalWindowTimeout : {
                    /*
                     * This command code is overloaded with TCC_GetAntennaMux.
                     *
                     * It is assumed that IAG configurations will never make use of the
                     * Get/Set Antenna Mux commands and the ReaderSupportIag configurable
                     * is used to differentiate between the message payloads.
                     */
                    
                    if ( pCI->pCfg->bReaderSupportsIag ) {
                        GetIagLocalWindowTimeoutResponse response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetIagLocalWindowTimeoutResponse(), pbsData, &response, sizeof response ) ) {
                            
                            if ( pCI->eOpState == OpState_AwaitingTagConfigurationSettings ) {
                                if ( response.uwTimeoutWindow != pCI->pCfg->uwIagLocalWindowTimeout ) {
                                    vReportConfigurationDifference( pCI, "IAG Local Window Timeout" ) ;
                                }
                            }
                        }
                    }
                    else {
                        GetAntennaMuxCommand response ;
                        if ( bUnpackGroupMessageBitStream( pCI, pGetAntennaMuxResponse(), pbsData, &response, sizeof response ) ) {
                            
                            if ( pCI->eOpState == OpState_AwaitingTagConfigurationSettings ) {
                                if ( response.ucNumberOfAntennas != pCI->pCfg->ucNumberOfAntennas ) {
                                    vReportConfigurationDifference( pCI, "Antenna Mux Setting" ) ;
                                }
                            }                            
                        }
                    }
                    break ;
                }
                case TCC_SetIagSlot : {
                    break ;
                }
                case TCC_GetIagSlot : {
                    GetIagSlotResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetIagSlotResponse(), pbsData, &response, sizeof response ) ) {

                        if ( pCI->eOpState == OpState_AwaitingTagConfigurationSettings ) {
                            if ( response.ucSlot != pCI->pCfg->ucIagDownlinkSlot ) {
                                vReportConfigurationDifference( pCI, "IAG Downlink Slot" ) ;
                            }
                        }
                    }                    
                    break ;
                }

                case TCC_SetMasterSlaveMode : {
                    break ;
                }
                case TCC_GetMasterSlaveMode : {
                    GetMasterSlaveModeResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetMasterSlaveModeResponse(), pbsData, &response, sizeof response ) ) {
                        if ( pCI->eOpState == OpState_AwaitingTagConfigurationSettings ) {

                            if ( response.bMaster != pCI->pCfg->ucTdmMasterEnable ) {
                                vReportConfigurationDifference( pCI, "TDM Master Enable" ) ;
                            }
                            if ( response.bSlave != pCI->pCfg->ucTdmSlaveEnable ) {
                                vReportConfigurationDifference( pCI, "TDM Slave Enable" ) ;
                            }
                            if ( response.bGpsPrimary != pCI->pCfg->ucTdmGpsMasterEnable ) {
                                vReportConfigurationDifference( pCI, "TDM GPS Master Enable" ) ;
                            }
                            if ( response.bGpsSecondary != pCI->pCfg->ucTdmGpsSlaveEnable ) {
                                vReportConfigurationDifference( pCI, "TDM GPS Slave Enable" ) ;
                            }
                            if ( response.ucSlaveSelectCount != pCI->pCfg->ucTdmSlaveSelectCount ) {
                                vReportConfigurationDifference( pCI, "TDM Slave Select Count" ) ;
                            }

                            vDeclareOperationalEvent( pCI, OpEvent_TagConfigurationSettingsReported ) ;
                        }
                    }
                    break ;
                }

                case TCC_SetProtocolSlot : {
                    break ;
                }
                case TCC_GetProtocolSlot : {
                    GetProtocolSlotResponse response ;
                    if ( bUnpackGroupMessageBitStream( pCI, pGetProtocolSlotResponse(), pbsData, &response, sizeof response ) ) {

                        if ( pCI->eOpState == OpState_AwaitingTagConfigurationSettings ) {
                            switch ( response.ucProtocol ) {
                                case SeGo_Protocol : {
                                    if ( response.ucSlot != pCI->pCfg->ucSeGoProtocolSlot ) {
                                        vReportConfigurationDifference( pCI, "SeGo Protocol Slot" ) ;
                                    }
                                }
                            }
                        }
                    }
                    break ;
                }
                default : {
                    vLogNoCommandResponseHandler( pCI, pCGI, uwResponseCode, uwCommandCode ) ;
                    break ;
                }
            }
            break ;
        }
        case TCR_AsynchronousCommandInProgress : {
            uwCommandCode = uwBsGetNextInt16( pbsData ) ;
            vDeclareCommandEvent( pCI, pCGI, CommandEvent_CommandCompleted ) ;
            switch ( uwCommandCode ) {            
                case TCC_RunCheckTag : {
                    /*
                        * Check tag read response expected now.
                        */
                    break ;
                }
                default : {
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
    return( uwResponseFlags ) ;
}

UWORD
uwTagConfigurationGroupInitializer(
    CommandGroupInterface   *pCGI
) {
    pCGI->pHandler = uwTagTransactionConfigurationGroupHandler ;
    return( 0 ) ;
}
