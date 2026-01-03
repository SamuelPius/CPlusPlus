#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_host.c - MPI6000 Driver program
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains all of the functions which interface the
*   MPI6000 communication code to the underlying operating system.
*
*+  Revision History:
*       12-Oct-2004     M. Monaco       - Original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_bytestrings.h"
#include "mpi6000_host.h"
#include "mpi6000_hostinterface.h"
#include "mpi6000_interface.h"
#include "mpi6000_console.h" 


#define BASIC_TIMER_INTERVAL                1           /* Clock tick interval in CS ticks */
#define MAX_MPI6000_MESSAGE_SIZE            80          /* Maximum size of incoming UDP packets from MPI6000 */
#define MAX_CLIENT_MESSAGE_SIZE             128         /* Maximum size of incoming client messages */
#define MAX_CONSOLE_MESSAGE_SIZE            256         /* Maximum size of incoming console messages */


#ifdef EXTERNAL_PROLOG
*******************************************************************************
*-  Name: rMpi6000ReadHandler - handler for MPI6000 data input event
*******************************************************************************
*-  Description:
*
*       Handles newly arrived data from the MPI6000.
*
*******************************************************************************
#endif

PRIVATE RETCODE
rMpi6000ReadHandler(
    CSOBJECT        Object,
    RETCODE         rStatus,
    char            *sBuffer,
    CSAPI_IOLEN_T   iLength,
    void            *pvSB
) {
    SB_T            *pSB = pvSB ;
    Object = Object ;
    if ( CS_SUCCESS( rStatus ) ) {
        vProcessMpi6000Bytes( pSB->pvMPI6000, (UCHAR*) sBuffer, (UCHAR) iLength ) ;
    }
    return( CS_RETCODE_SUCCESS ) ;
}

PRIVATE RETCODE
rClientHandler(
    CSOBJECT        Object,
    RETCODE         rStatus,
    char            *sBuffer,
    CSAPI_IOLEN_T   iLength,
    void            *pvSB
) {
    SB_T            *pSB = pvSB ;
    Object = Object ;
    if ( CS_SUCCESS( rStatus ) ) {
        if ( pSB->pvMPI6000 != NULL ) {
            vProcessClientBytes( pSB->pvMPI6000, sBuffer, (ULONGWORD) iLength ) ;
        }
        else {
            CS_LPRINTF( "Client message delivered before initialization completed, discarding.\n" ) ;
        }
    }
    return( CS_RETCODE_SUCCESS ) ;
}

PRIVATE RETCODE
rConsoleHandler(
    CSOBJECT        Object,
    RETCODE         rStatus,
    char            *sBuffer,
    CSAPI_IOLEN_T   iLength,
    void            *pvSB
) {
    SB_T            *pSB = pvSB ;
    Object = Object ;
    if ( CS_SUCCESS( rStatus ) ) {
        ByteString bsMessage ;
        vBsAttachToByteArray( &bsMessage, (UCHAR*) sBuffer, (UCHAR) iLength, (UCHAR) iLength ) ;
        vProcessConsoleMessage( pSB->pvMPI6000, Object, &bsMessage ) ;
    }
    return( CS_RETCODE_SUCCESS ) ;
}


void vProcessMaintPortMessage(
    CommandInterface    *pCI,
    CHAR                *sMsg
) ;

PRIVATE RETCODE
rMaintPortHandler(
    CSOBJECT        Object,
    RETCODE         rStatus,
    char            *sBuffer,
    CSAPI_IOLEN_T   iLength,
    void            *pvSB
) {
    SB_T            *pSB = pvSB ;
    Object = Object ;
    if ( CS_SUCCESS( rStatus ) ) {
        if ( iLength > 0 ) {
            sBuffer[ iLength - 1 ] = 0 ;  // Replace the \n with a NUL
            vProcessMaintPortMessage( pSB->pvMPI6000, sBuffer ) ;            
        }
    }
    if ( pSB->bMaintPortFlowControlEnabled ) {
        return( CS_OBJECT_SUSPEND_READ ) ;
    }
    else {
        return( CS_RETCODE_SUCCESS ) ;
    }
}

PRIVATE RETCODE
rTimerHandler( 
    CSOBJECT        Object,
    RETCODE         rStatus,
    char            *sBuffer,
    CSAPI_IOLEN_T   iLength,
    void            *pvSB
) {
    // unused parameter
    (void)rStatus;
    
    SB_T            *pSB = pvSB ;

    iLength = iLength , sBuffer = sBuffer ;
    vMpi6000PeriodicTimer( pSB->pvMPI6000 ) ;
    rCsWrite( Object, NULL, CS_OBJECT_CURRENT_TIMEOUT ) ;
    return( CS_RETCODE_SUCCESS ) ;
}

void
vSendMpi6000Bytes(
    void            *pvSB,
    void           *pvBuffer,
    UWORD           uwLength
) {
    SB_T            *pSB = pvSB ;
    RETCODE         rStatus ;
    
    rStatus = rCsWrite( pSB->csoMpi6000, (char*) pvBuffer, (CSAPI_IOLEN_T) uwLength ) ;
    if ( !CS_SUCCESS( rStatus ) ) {
        CS_LPRINTF( "Unable to write data to MPI6000 channel, Status = %u, Reason = %u.\n",
            STATUS( rStatus ), REASON( rStatus ) ) ;
    }
}

void
vSendConsoleBytes(
    void            *pvSB,
    CSOBJECT        csoConsole,
    void            *pvBuffer,
    UWORD           uwLength
) {
    SB_T            *pSB = pvSB ;
    RETCODE         rStatus ;
    
    pSB = pSB ;
    rStatus = rCsWrite( csoConsole, (char*) pvBuffer, (CSAPI_IOLEN_T) uwLength ) ;
    if ( !CS_SUCCESS( rStatus ) ) {
        CS_LPRINTF( "Unable to write data to Console channel, Status = %u, Reason = %u.\n",
            STATUS( rStatus ), REASON( rStatus ) ) ;
    }
}

void
vSendClientBytes(
    void            *pvSB,
    void            *pvBuffer,
    UWORD           uwLength
) {
    SB_T            *pSB = pvSB ;
    RETCODE         rStatus ;
    
    rStatus = rCsWrite( pSB->csoClient, (char*) pvBuffer, (CSAPI_IOLEN_T) uwLength ) ;
    if ( !CS_SUCCESS( rStatus ) ) {
        CS_LPRINTF( "Unable to write data to Client channel, Status = %u, Reason = %u.\n",
            STATUS( rStatus ), REASON( rStatus ) ) ;
    }
}

void
vSendDiagPortBytes(
    void            *pvSB,
    void            *pvBuffer,
    UWORD           uwLength
) {
    SB_T            *pSB = pvSB ;
    RETCODE         rStatus ;
    
    rStatus = rCsWrite( pSB->csoDiagPort, (char*) pvBuffer, (CSAPI_IOLEN_T) uwLength ) ;
    if ( !CS_SUCCESS( rStatus ) ) {
        CS_LPRINTF( "Unable to write data to DiagPort channel, Status = %u, Reason = %u.\n",
            STATUS( rStatus ), REASON( rStatus ) ) ;
    }
}

void
vSendMaintPortBytes(
    void            *pvSB,
    void            *pvBuffer,
    UWORD           uwLength
) {
    SB_T            *pSB = pvSB ;
    RETCODE         rStatus ;
    
    rStatus = rCsWrite( pSB->csoMaintPort, (char*) pvBuffer, (CSAPI_IOLEN_T) uwLength ) ;
    if ( !CS_SUCCESS( rStatus ) ) {
        CS_LPRINTF( "Unable to write data to MaintPort channel, Status = %u, Reason = %u.\n",
            STATUS( rStatus ), REASON( rStatus ) ) ;
    }
}

void
vSetMaintenancePortFlowControl(
    void            *pvSB,
    BOOLEAN         bFlowControlEnabled
) {
    SB_T            *pSB = pvSB ;
    if ( ( pSB->bMaintPortFlowControlEnabled ) && ( !bFlowControlEnabled ) ) {
        rCsRead( pSB->csoMaintPort, NULL, CS_OBJECT_CONTINUE_READ, NULL ) ;
    }
    pSB->bMaintPortFlowControlEnabled = bFlowControlEnabled ;
}

void
vRequestShutdown(
    void            *pvSB
) {
    SB_T            *pSB = pvSB ;
    CS_LPRINTF( "Encompass driver shutdown requested.\n" ) ;
    pSB->bShutdownRequested = TRUE ;   
}

ULONGWORD 
ulGetHostTime(
    void
) {
    return( (ULONGWORD) time( NULL ) ) ;
}

PRIVATE CSOBJECT
csoOpenConsole(
    SB_T    *pSB,
    CHAR    *sConsoleName
) {
    RETCODE     rStatus ;
    CSOBJECT    csoConsole ;
    pSB = pSB ;

    csoConsole = csoOpen( sConsoleName, ReadWrite, 0, &rStatus ) ;
    if ( CS_SUCCESS( rStatus ) ) {
        rStatus = rCsSetReadHandler( csoConsole, MAX_CONSOLE_MESSAGE_SIZE, rConsoleHandler ) ;
        if ( !CS_SUCCESS( rStatus ) ) {
            CS_LPRINTF( "Unable to set Console read handler, status = %u.\n", rStatus ) ;
        }
    }
    else {
        CS_LPRINTF( "Unable to open console channel %s.\n", sConsoleName ) ;
    }    
    return( csoConsole ) ;
}


PRIVATE RETCODE rMpi6000OpenHandler(
    CSOBJECT        Object,
    RETCODE         rStatus,
    char            *sBuffer,
    CSAPI_IOLEN_T   iLength,
    void            *pvSB
) ;

    /*
     * Common Services Objects
     *
     *          SB      Object              Configuration               Size/                       Handler
     *          Name    Handle              Name                        Time                        Function
     *          ----    -------------       --------                    ----                        -------
     */
    CS_OBJ_BEGIN( M6Objects )
        CS_OBJ( SB_T,   csoTimer,           "timer%PeriodicTimer",      BASIC_TIMER_INTERVAL,       rTimerHandler ),
        CS_OBJ( SB_T,   csoDiagPort,        "device%DiagPort",          0,                          NULL ),
        CS_OBJ( SB_T,   csoMaintPort,       "device%MaintPort",         200,                        rMaintPortHandler ),
            CS_OBJ_TERMS( "\n" ),
#ifndef M6DEV
        CS_OBJ( SB_T,   csoMH,               "MH",                      0,                          rClientHandler ),
#endif        
    CS_OBJ_END
    /*
     * Configuration keywords
     *
     *          SB      Structure                       Configuration                   Data            Default
     *          Name    Member                          Name                            Type            Value
     *          ----    ---------                       -------------                   ----            -------
     */                 
    CS_CFG_BEGIN( M6ConfigTable )
        CS_CFG( SB_T,   Cfg.ucProtocol,                 "Protocol",                     CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.sIpAddress,                 "IpAddress",                    CS_KT_STRING,   NULL ),
        CS_CFG( SB_T,   Cfg.uwUdpPortNumber,            "UdpPortNumber",                CS_KT_INTEGER,  58001 ),
        
        CS_CFG( SB_T,   Cfg.ucAllocatedIoBuffers,       "AllocatedIoBuffers",           CS_KT_INTEGER,  30 ),
        CS_CFG( SB_T,   Cfg.uwBasicTimerInterval,       "BasicTimerInterval",           CS_KT_INTEGER,  BASIC_TIMER_INTERVAL ),

        CS_CFG( SB_T,   Cfg.uwStartupDelay,             "StartupDelay",                 CS_KT_INTEGER,  200 ),
        CS_CFG( SB_T,   Cfg.uwPurgeInterval,            "PurgeInterval",                CS_KT_INTEGER,  3500 ),
        CS_CFG( SB_T,   Cfg.uwStatusInterval,           "StatusInterval",               CS_KT_INTEGER,  1500 ),
        CS_CFG( SB_T,   Cfg.uwOperationTimeout,         "OperationTimeout",             CS_KT_INTEGER,  1500 ),
        
        CS_CFG( SB_T,   Cfg.bEnableConsole,             "EnableConsole",                CS_KT_INTEGER,  FALSE ),
        
        CS_CFG( SB_T,   Cfg.bWarmStartEnabled,          "WarmStartEnabled",             CS_KT_INTEGER,  TRUE ),
        CS_CFG( SB_T,   Cfg.bStopReaderOnError,         "StopReaderOnError",            CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.bEnableStartupStateMachine, "EnableStartupStateMachine",    CS_KT_INTEGER,  TRUE ),
        
        CS_CFG( SB_T,   Cfg.uwReaderAckTimeout,         "ReaderAckTimeout",             CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.uwCommPollInterval,         "CommPollInterval",             CS_KT_INTEGER,  1000 ),
        CS_CFG( SB_T,   Cfg.uwAckTimeout,               "AckTimeout",                   CS_KT_INTEGER,  4 ),
        CS_CFG( SB_T,   Cfg.ucMessageIgnoreCount,       "MessageIgnoreCount",           CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucAckSuppressCount,         "AckSuppressCount",             CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucMaxAckTimeouts,           "MaxAckTimeouts",               CS_KT_INTEGER,  3 ),
        CS_CFG( SB_T,   Cfg.uwCommandPauseInterval,     "CommandPauseInterval",         CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.uwCommandTimeout,           "CommandTimeout",               CS_KT_INTEGER,  100 ),
        CS_CFG( SB_T,   Cfg.ucMaxCommandTimeouts,       "MaxCommandTimeouts",           CS_KT_INTEGER,  2 ),
        CS_CFG( SB_T,   Cfg.uwStatusMask,               "StatusMask",                   CS_KT_INTEGER,  0x10 ),
        CS_CFG( SB_T,   Cfg.ulReaderTimeResyncInterval, "ReaderTimeResyncInterval",     CS_KT_INTEGER,  900 ),  /* 900 seconds = 15 minutes */ 
        
        CS_CFG( SB_T,   Cfg.bReaderSupportsBuffering,   "ReaderSupportsBuffering",      CS_KT_INTEGER,  1 ),    /* FALSE for firmware < 0.5.3 */
        CS_CFG( SB_T,   Cfg.bReaderSupportsDiagnostics, "ReaderSupportsDiagnostics",    CS_KT_INTEGER,  1 ),    /* FALSE for firmware < 0.6.3 */
        CS_CFG( SB_T,   Cfg.bReaderSupportsGps,         "ReaderSupportsGps",            CS_KT_INTEGER,  1 ),
        CS_CFG( SB_T,   Cfg.bUploadReaderErrorLog,      "UploadReaderErrorLog",         CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.bVerifyReaderConfiguration, "VerifyReaderConfiguration",    CS_KT_INTEGER,  1 ),
        CS_CFG( SB_T,   Cfg.ucConfigurationRetryLimit,  "ConfigurationRetryLimit",      CS_KT_INTEGER,  3 ),
        
        CS_CFG( SB_T,   Cfg.uwStatusFilterInterval,     "StatusFilterInterval",         CS_KT_INTEGER,  50 ),
          
        CS_CFG( SB_T,   Cfg.bLogActivity,               "LogActivity",                  CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.bLogMPI6000MessageActivity, "LogMPI6000MessageActivity",    CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.bLogMPI6000MessageDetail,   "LogMPI6000MessageDetail",      CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.bLogMPI6000MessageBinary,   "LogMPI6000MessageBinary",      CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.bLogCommandEventActivity,   "LogCommandEventActivity",      CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.bSuppressErrorLogging,      "SuppressErrorLogging",         CS_KT_INTEGER,  FALSE ),
        
        CS_CFG( SB_T,   Cfg.bLogClientMessageActivity,  "LogClientMessageActivity",     CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.bLogClientMessageDetail,    "LogClientMessageDetail",       CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.bLogClientMessageBinary,    "LogClientMessageBinary",       CS_KT_INTEGER,  FALSE ),

        CS_CFG( SB_T,   Cfg.bLogConsoleMessageActivity, "LogConsoleMessageActivity",    CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.bLogConsoleMessageDetail,   "LogConsoleMessageDetail",      CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.bLogConsoleMessageBinary,   "LogConsoleMessageBinary",      CS_KT_INTEGER,  FALSE ),
        
        CS_CFG( SB_T,   Cfg.bLogMaintMessageActivity,   "LogMaintMessageActivity",      CS_KT_INTEGER,  FALSE ),
        
        CS_CFG( SB_T,   Cfg.uwDeviceId,                 "DeviceID",                     CS_KT_INTEGER,  1 ),
        CS_CFG( SB_T,   Cfg.uwDefaultMode,              "DefaultMode",                  CS_KT_INTEGER,  MODE_UNSPECIFIED ),
        
        CS_CFG( SB_T,   Cfg.uwAuditBufferFlushInterval, "AuditBufferFlushInterval",     CS_KT_INTEGER,  100 ),
        CS_CFG( SB_T,   Cfg.bEnableAuditingAtStartup,   "EnableAuditingAtStartup",      CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.sModeChangeDiagnostic,      "ModeChangeDiagnostic",         CS_KT_STRING,   "" ),
        CS_CFG( SB_T,   Cfg.sDiagnosticRequest,         "DiagnosticRequest",            CS_KT_STRING,   "" ),
        CS_CFG( SB_T,   Cfg.pCfgCommands,               "CfgCommand",                   CS_KT_STRLIST + CS_KT_APPEND, NULL ),
        CS_CFG( SB_T,   Cfg.pModeCommands,              "ModeCommand",                  CS_KT_STRLIST + CS_KT_APPEND, NULL ),
        CS_CFG( SB_T,   Cfg.bReportSeenCounts,          "ReportSeenCounts",             CS_KT_INTEGER,  TRUE ),
        CS_CFG( SB_T,   Cfg.bReportSeenCountErrors,     "ReportSeenCountErrors",        CS_KT_INTEGER,  TRUE ),
        CS_CFG( SB_T,   Cfg.bClientSupportsBufferedTags,"ClientSupportsBufferedTransactions",   CS_KT_INTEGER,  TRUE ),
        CS_CFG( SB_T,   Cfg.bForwardDeviceStatus,       "ForwardDeviceStatusToClient",  CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.bHonorReaderResetRequests,  "HonorReaderResetRequests",     CS_KT_INTEGER,  TRUE ),
        CS_CFG( SB_T,   Cfg.bReportClientCommandErrors, "ReportClientCommandErrors",    CS_KT_INTEGER,  TRUE ),
        CS_CFG( SB_T,   Cfg.bReportModeChanges,         "ReportModeChanges",            CS_KT_INTEGER,  TRUE ),
        CS_CFG( SB_T,   Cfg.bAlwaysUseReaderTimeStamp,  "AlwaysUseReaderTimeStamp",     CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.bClientInterfaceEnabled,    "ClientInterfaceEnabled",       CS_KT_INTEGER,  TRUE ),
        CS_CFG( SB_T,   Cfg.bValidateModeRequests,      "ValidateModeRequests",         CS_KT_INTEGER,  TRUE ),
        CS_CFG( SB_T,   Cfg.bSuppressIagPreWriteCRC,    "SuppressIagPreWriteCRC",       CS_KT_INTEGER,  FALSE ),
        
        CS_CFG( SB_T,   Cfg.sSource1Frequency,          "Source1Frequency",             CS_KT_STRING,   "" ),
        CS_CFG( SB_T,   Cfg.sSource2Frequency,          "Source2Frequency",             CS_KT_STRING,   "" ),
        
        CS_CFG( SB_T,   Cfg.ucSource1ACounter,          "Source1ACounter",              CS_KT_INTEGER,  0xFF ),
        CS_CFG( SB_T,   Cfg.ucSource1BCounter,          "Source1BCounter",              CS_KT_INTEGER,  0xFF ),
        CS_CFG( SB_T,   Cfg.ucSource2ACounter,          "Source2ACounter",              CS_KT_INTEGER,  0xFF ),
        CS_CFG( SB_T,   Cfg.ucSource2BCounter,          "Source2BCounter",              CS_KT_INTEGER,  0xFF ),
        
        CS_CFG( SB_T,   Cfg.ucNumberOfAntennas,         "NumberOfAntennas",             CS_KT_INTEGER,  0xFF ),
        
        CS_CFG( SB_T,   Cfg.bReaderSupportsAllegro,     "ReaderSupportsAllegro",        CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucAllegroUplinkAttenuation, "AllegroUplinkAttenuation",     CS_KT_INTEGER,  10 ),
        CS_CFG( SB_T,   Cfg.ucAllegroDownlinkAttenuation,"AllegroDownlinkAttenuation",  CS_KT_INTEGER,  10 ),
        CS_CFG( SB_T,   Cfg.ucAllegroDataDetectValue,   "AllegroDataDetectValue",       CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.uwAllegroSeenFrameCounter,  "AllegroSeenFrameCounter",      CS_KT_INTEGER,  5 ),
        CS_CFG( SB_T,   Cfg.uwAllegroUniquenessCounter, "AllegroUniquenessCounter",     CS_KT_INTEGER,  99 ),
        CS_CFG( SB_T,   Cfg.ucAllegroPage7RetryCount,   "AllegroPage7RetryCount",       CS_KT_INTEGER,  5 ),
        CS_CFG( SB_T,   Cfg.ucAllegroPage9RetryCount,   "AllegroPage9RetryCount",       CS_KT_INTEGER,  5 ),
        CS_CFG( SB_T,   Cfg.ucAllegroPage10RetryCount,  "AllegroPage10RetryCount",      CS_KT_INTEGER,  5 ),
        CS_CFG( SB_T,   Cfg.ucWritePage10RetryCount,    "WritePage10RetryCount",        CS_KT_INTEGER,  5 ),
        CS_CFG( SB_T,   Cfg.ucGenAckRetryCount,         "GenAckRetryCount",             CS_KT_INTEGER,  5 ),
        CS_CFG( SB_T,   Cfg.ucAllegroRxLength,          "AllegroRxLength",              CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucAllegroDutyCycle,         "AllegroDutyCycle",             CS_KT_INTEGER,  0x80 ),

        CS_CFG( SB_T,   Cfg.bReaderSupportsSeGo,        "ReaderSupportsSeGo",           CS_KT_INTEGER,  1 ),
        CS_CFG( SB_T,   Cfg.ucSeGoUplinkAttenuation,    "SeGoUplinkAttenuation",        CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucSeGoDownlinkAttenuation,  "SeGoDownlinkAttenuation",      CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucSeGoDataDetectValue,      "SeGoDataDetectValue",          CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucSeGoSourceControl,        "SeGoSourceControl",            CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.uwSeGoSeenFrameCounter,     "SeGoSeenFrameCounter",         CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.uwNeoSeenFrameCounter,      "NeoSeenFrameCounter",          CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.uwSeGoUniquenessCounter,    "SeGoUniquenessCounter",        CS_KT_INTEGER,  99 ),
        CS_CFG( SB_T,   Cfg.ucSeGoPage1RetryCount,      "SeGoPage1RetryCount",          CS_KT_INTEGER,  5 ),
        CS_CFG( SB_T,   Cfg.ucSeGoPage2RetryCount,      "SeGoPage2RetryCount",          CS_KT_INTEGER,  5 ),
        CS_CFG( SB_T,   Cfg.ucSeGoPage10RetryCount,     "SeGoPage10RetryCount",         CS_KT_INTEGER,  5 ),
        CS_CFG( SB_T,   Cfg.ucSeGoRxLength,             "SeGoRxLength",                 CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucSeGoDutyCycle,            "SeGoDutyCycle",                CS_KT_INTEGER,  0x80 ),
        CS_CFG( SB_T,   Cfg.ucSeGoSlot,                 "SeGoSlot",                     CS_KT_INTEGER,  0xFF ),
        CS_CFG( SB_T,   Cfg.ucSeGoProtocolSlot,         "SeGoProtocolSlot",             CS_KT_INTEGER,  0xFF ),
        CS_CFG( SB_T,   Cfg.ucRfControl,                "RfControl",                    CS_KT_INTEGER,  0xFF ),
        
        CS_CFG( SB_T,   Cfg.ucSeGoWriteAddress,         "SeGoWriteAddress",             CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucSeGoWriteByteData,        "SeGoWriteByteData",            CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucSeGoWriteStartingAddress, "SeGoWriteStartingAddress",     CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.sSeGoWritePageData,         "SeGoWritePageData",            CS_KT_STRING,   "0000000000000000" ),
        
        CS_CFG( SB_T,   Cfg.bReaderSupportsCvisn,       "ReaderSupportsCvisn",          CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.ucCvisnUplinkAttenuation,   "CvisnUplinkAttenuation",       CS_KT_INTEGER,  10 ),
        CS_CFG( SB_T,   Cfg.ucCvisnDownlinkAttenuation, "CvisnDownlinkAttenuation",     CS_KT_INTEGER,  10 ),
        CS_CFG( SB_T,   Cfg.ucCvisnDataDetectValue,     "CvisnDataDetectValue",         CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.uwCvisnSeenFrameCounter,    "CvisnSeenFrameCounter",        CS_KT_INTEGER,  5 ),
        CS_CFG( SB_T,   Cfg.uwCvisnUniquenessCounter,   "CvisnUniquenessCounter",       CS_KT_INTEGER,  99 ),
        
        CS_CFG( SB_T,   Cfg.ucCvisnFcmRxLength,         "CvisnFcmRxLength",             CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucCvisnFcmDutyCycle,        "CvisnFcmDutyCycle",            CS_KT_INTEGER,  0x80 ),
        CS_CFG( SB_T,   Cfg.ucCvisnPreambleRxLength,    "CvisnPreambleRxLength",        CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucCvisnPreambleDutyCycle,   "CvisnPreambleDutyCycle",       CS_KT_INTEGER,  0x80 ), /* Flag for "not set" */
        CS_CFG( SB_T,   Cfg.ucCvisnNormalRxLength,      "CvisnNormalRxLength",          CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucCvisnNormalDutyCycle,     "CvisnNormalDutyCycle",         CS_KT_INTEGER,  0x80 ),
        
        CS_CFG( SB_T,   Cfg.bReaderSupportsIag,         "ReaderSupportsIag",            CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.ucIagUplinkAttenuation,     "IagUplinkAttenuation",         CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucIagDownlinkAttenuation,   "IagDownlinkAttenuation",       CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucIagDataDetectValue,       "IagDataDetectValue",           CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.uwIagSeenFrameCounter,      "IagSeenFrameCounter",          CS_KT_INTEGER,  5 ),
        CS_CFG( SB_T,   Cfg.uwIagUniquenessCounter,     "IagUniquenessCounter",         CS_KT_INTEGER,  99 ),
        CS_CFG( SB_T,   Cfg.ucIagRxLength,              "IagRxLength",                  CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucIagDutyCycle,             "IagDutyCycle",                 CS_KT_INTEGER,  0x80 ),
        
        CS_CFG( SB_T,   Cfg.ucIagAgencyId,              "IagAgencyId",                  CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucIagPlazaId,               "IagPlazaId",                   CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucIagLaneId,                "IagLaneId",                    CS_KT_INTEGER,  0 ),

        CS_CFG( SB_T,   Cfg.uwIagLocalWindowTimeout,    "IagLocalWindowTimeout",        CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucIagDownlinkSlot,          "IagDownlinkSlot",              CS_KT_INTEGER,  1 ),
                
        CS_CFG( SB_T,   Cfg.bReaderSupportsTitle21,     "ReaderSupportsTitle21",        CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.ucTitle21UplinkAttenuation, "Title21UplinkAttenuation",     CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucTitle21DownlinkAttenuation,"Title21DownlinkAttenuation",  CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucTitle21DataDetectValue,   "Title21DataDetectValue",       CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.uwTitle21SeenFrameCounter,  "Title21SeenFrameCounter",      CS_KT_INTEGER,  5 ),
        CS_CFG( SB_T,   Cfg.uwTitle21UniquenessCounter, "Title21UniquenessCounter",     CS_KT_INTEGER, 99 ),
        CS_CFG( SB_T,   Cfg.ucTitle21RxLength,          "Title21RxLength",              CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucTitle21DutyCycle,         "Title21DutyCycle",             CS_KT_INTEGER,  0x80 ),
        
        CS_CFG( SB_T,   Cfg.bReaderSupportsAta,         "ReaderSupportsAta",            CS_KT_INTEGER,  FALSE ),
        CS_CFG( SB_T,   Cfg.ucAtaUplinkAttenuation,     "AtaUplinkAttenuation",         CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucAtaDownlinkAttenuation,   "AtaDownlinkAttenuation",       CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucAtaDataDetectValue,       "AtaDataDetectValue",           CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.uwAtaSeenFrameCounter,      "AtaSeenFrameCounter",          CS_KT_INTEGER,  5 ),
        CS_CFG( SB_T,   Cfg.uwAtaUniquenessCounter,     "AtaUniquenessCounter",         CS_KT_INTEGER, 99 ),
        
        CS_CFG( SB_T,   Cfg.bSetFrequencyInMHz,         "SetFrequencyInMHz",            CS_KT_INTEGER,  TRUE ), /* Only if ATA/SeGo supported */
        CS_CFG( SB_T,   Cfg.bAtaResponseIncludesAntenna,"AtaResponseIncludesAntenna",   CS_KT_INTEGER,  FALSE), /* Dubai does not */
    
        CS_CFG( SB_T,   Cfg.ucLineLoss,                 "LineLoss",                     CS_KT_INTEGER,  0 ),
                
        CS_CFG( SB_T,   Cfg.ucTdmMasterEnable,          "TdmMasterEnable",              CS_KT_INTEGER,  1 ),
        CS_CFG( SB_T,   Cfg.ucTdmSlaveEnable,           "TdmSlaveEnable",               CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucTdmGpsMasterEnable,       "TdmGpsMasterEnable",           CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucTdmGpsSlaveEnable,        "TdmGpsSlaveEnable",            CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.uwTdmSynchronizationPeriod, "TdmSynchronizationPeriod",     CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.uwTdmTransactionDuration,   "TdmTransactionDuration",       CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.uwTdmTransactionDelay,      "TdmTransactionDelay",          CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucTdmSlaveSelectCount,      "TdmSlaveSelectCount",          CS_KT_INTEGER,  0 ),
        
        CS_CFG( SB_T,   Cfg.uwExternalInterruptLeadTime,"ExternalInterruptLeadTime",    CS_KT_INTEGER,  0xFFFF ),
        CS_CFG( SB_T,   Cfg.uwExternalInterruptLagTime, "ExternalInterruptLagTime",     CS_KT_INTEGER,  0xFFFF ),
        CS_CFG( SB_T,   Cfg.ucExternalInterruptPolarity,"ExternalInterruptPolarity",    CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.ucExternalInterruptEventMode,"ExternalInterruptEventMode",  CS_KT_INTEGER,  0 ),
        
        CS_CFG( SB_T,   Cfg.bAllowCheckTagRequests,     "AllowCheckTagRequests",        CS_KT_INTEGER,  1 ),
        CS_CFG( SB_T,   Cfg.bUseRawSeenCountMessage,    "UseRawSeenCountMessage",       CS_KT_INTEGER,  0 ),
        
        CS_CFG( SB_T,   Cfg.ucFirmwarePrefetchBuffers,  "FirmwarePrefetchBuffers",      CS_KT_INTEGER,  10 ),
        CS_CFG( SB_T,   Cfg.ulFirmwareStartInterval,    "FirmwareStartInterval",        CS_KT_INTEGER,  6000 ), /* 60 seconds to get going */
        CS_CFG( SB_T,   Cfg.ulFirmwareDownloadTimeLimit,"FirmwareDownloadTimeLimit",    CS_KT_INTEGER,  6000 ), /* 60 seconds maximum between S-records */
        CS_CFG( SB_T,   Cfg.bUseSingleRecordFetchMode,  "UseSingleRecordFetchMode",     CS_KT_INTEGER,  0 ),
        CS_CFG( SB_T,   Cfg.uwFirmwareDownloadAckTimeout,"FirmwareDownloadAckTimeout",  CS_KT_INTEGER,  1000 ),
        CS_CFG( SB_T,   Cfg.bSendHardResetCommand,      "SendHardResetCommand",         CS_KT_INTEGER,  0 ),
    CS_CFG_END

RETCODE
rMpi6000Driver(
        void
) {
    SB_T            *pSB = NULL ; 
    RETCODE         rStatus ;
    CSAPI_IOLEN_T   iIoSize = (CSAPI_IOLEN_T) MAX_MPI6000_MESSAGE_SIZE ;
    /*
     * Initialize CS objects and read configuration
     */    
    rStatus = rCsInitialize( M6Objects, M6ConfigTable, &pSB ) ;
    if ( CS_SUCCESS( rStatus ) )  {
        /*
         * Save a reference to the configuration keyword table for use by
         * the Console interface.  The datalink driver itself does not reference this
         * CSAPI-specific data structure.
         */
        pSB->pCfgTable = M6ConfigTable ;
        /*
         * Open channel to MPI6000 device
         */
        pSB->csoMpi6000 = csoOpen( "device%Mpi6000", ReadWrite, 0, &rStatus ) ;
        if ( !CS_SUCCESS( rStatus ) ) {
            CS_LPRINTF( "Unable to open channel to MPI6000, status = %u.\n", rStatus ) ;
            return( rStatus ) ;
        }
        /*
         * Single-character I/O is used if the protocol type is serial
         */
        if ( pSB->Cfg.ucProtocol != 0 ) {
            iIoSize = (CSAPI_IOLEN_T) 1 ;
        }
        rStatus = rCsSetReadHandler( pSB->csoMpi6000, iIoSize, rMpi6000ReadHandler ) ;
        if ( !CS_SUCCESS( rStatus ) ) {
            CS_LPRINTF( "Unable to set MPI6000 read handler, status = %u.\n", rStatus ) ;
            return( rStatus ) ;
        }
        rStatus = rCsSetOpenHandler( pSB->csoMpi6000, rMpi6000OpenHandler ) ;
        if ( !CS_SUCCESS( rStatus ) ) {
            CS_LPRINTF( "Unable to set MPI6000 open handler, status = %u.\n", rStatus ) ;
            return( rStatus ) ;
        }
        /*
         * Process events until shutdown request or error
         */
        pSB->bShutdownRequested = FALSE ;
        while ( ( CS_SUCCESS( rStatus ) ) && ( !pSB->bShutdownRequested ) ) {
            rStatus = rCsDoEvent() ;
        }
        if ( pSB->bShutdownRequested ) {
            rStatus = CS_RETCODE_SUCCESS ;
        }
    }
    return( rStatus ) ;
}

PRIVATE RETCODE
rOpenChannels(
    SB_T            *pSB
) {
    RETCODE         rStatus ;
    /*
     * Open channel to client
     */
    pSB->csoClient = csoOpen( "device%Client", ReadWrite, CSIO_NET | CSIO_PACKET, &rStatus ) ;
    if ( !CS_SUCCESS( rStatus ) ) {
        CS_LPRINTF( "Unable to open channel to Client, status = %u.\n", rStatus ) ;
    }
    if ( CS_SUCCESS( rStatus ) ) {
        rStatus = rCsSetReadHandler( pSB->csoClient, MAX_CLIENT_MESSAGE_SIZE, rClientHandler ) ;
        if ( !CS_SUCCESS( rStatus ) ) {
            CS_LPRINTF( "Unable to set Client read handler, status = %u.\n", rStatus ) ;
        }
    }
    /*
     * Open Console channels.
     */
    if ( pSB->Cfg.bEnableConsole ) {
        pSB->csoConsole  = csoOpenConsole( pSB, "Console" ) ;
        pSB->csoConsole2 = csoOpenConsole( pSB, "Console2" ) ;
    }
    /*
     * Allocate and initialize interface data structures
     */
    if ( CS_SUCCESS( rStatus ) ) {
        pSB->pvMPI6000 = pvCreateMpi6000Interface( pSB, &pSB->Cfg ) ;
        if ( pSB->pvMPI6000 != NULL ) {
            /*
            * Start periodic timer used by MPI6000 subsystem
            */
            rStatus = rCsWrite( pSB->csoTimer, NULL, CS_OBJECT_CURRENT_TIMEOUT ) ;
        }
        else {
            rStatus = RETURN_CODE( CS_STATUS_ERROR, CS_REASON_UNSPECIFIED ) ;
        }
    }
    return( rStatus ) ;
}


PRIVATE RETCODE
rMpi6000OpenHandler(
    CSOBJECT        Object,
    RETCODE         rStatus,
    char            *sBuffer,
    CSAPI_IOLEN_T   iLength,
    void            *pvSB
) {
    SB_T            *pSB = pvSB ;

    pSB = pSB ;
    Object = Object ;
    sBuffer = sBuffer ;
    iLength = iLength ;
    
    if ( CS_SUCCESS( rStatus ) ) {
        /*
         * Proceed with initialization, once.
         */
        if ( !pSB->bChannelsOpened ) {
            rStatus = rOpenChannels( pSB ) ;
            pSB->bChannelsOpened = TRUE ;
        }
    }
    return( rStatus ) ;
}

