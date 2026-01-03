#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_msgs.c - MPI6000 message processing functions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file implements a collection of functions for packing and
*   unpacking MPI6000 messages.
*
*+  Revision History:
*       12-Oct-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_bytestrings.h"
#include "mpi6000_memory.h"
#include "mpi6000_msgs.h"

void
vSerialize_CommandWord(
    ByteString *bs,
    SystemCommandType eSystemCommandType,
    CommandGroupId eCommandGroupId
) {
    UWORD uwSystemCommand = (UWORD) ( ( eCommandGroupId << 8 ) | eSystemCommandType ) ;
    vBsAppendInt16( bs, uwSystemCommand ) ;
}

void
vDeserialize_CommandWord(
    ByteString *bs,
    SystemCommandType *peSystemCommandType,
    CommandGroupId *peCommandGroupId
) {
    UWORD uwSystemCommand = uwBsGetNextInt16( bs ) ;
    *peSystemCommandType = (SystemCommandType) ( uwSystemCommand & SCT_Mask ) ;
    *peCommandGroupId = (CommandGroupId) ( ( uwSystemCommand >> 8 ) & CGI_Mask ) ;
}

void
vSerialize_CommandMessageHeader(
    CommandMessageHeader *pHdr,
    ByteString *bs
) {
    vSerialize_CommandWord( bs, pHdr->eCommandType, pHdr->eCommandGroupId ) ;
    vBsAppendByte( bs, pHdr->ucCmdSeqNum ) ;
}

void
vDeserialize_CommandMessageHeader(
    ByteString *bs,
    CommandMessageHeader *pHdr
) {
    UWORD uwSystemCommand ;
    pHdr->ucMsgSeqNum = ucBsGetNextByte( bs ) ;

    uwSystemCommand = uwBsGetNextInt16( bs ) ;
    pHdr->eCommandType = (SystemCommandType) ( uwSystemCommand & SCT_Mask ) ;
    pHdr->eCommandGroupId = (CommandGroupId) ( ( uwSystemCommand >> 8 ) & CGI_Mask ) ;

    pHdr->ucCmdSeqNum = ucBsGetNextByte( bs ) ;
}

void
vSerialize_Data(
    ByteString *pbsData,
    ByteString *bs
) {
    vBsAppendByteString( bs, pbsData ) ;
}

void
vDeserialize_Data(
    ByteString *bs,
    ByteString *pbsData
) {
    // append rest of data in bs to bsData
    vBsClear( pbsData ) ;
    vBsAppendRemaining( pbsData, bs ) ;
}

void
vSerialize_CommandRequestMsg(
    CommandRequestMsg *pMsg,
    ByteString *bs
) {
    vBsClear( bs ) ;
    vSerialize_CommandMessageHeader( &pMsg->Hdr, bs ) ;
    vSerialize_Data( bs, pMsg->pbsData ) ;    
}

CHAR *
sSystemCommandType(
    TemporaryMemory     *pMemory,
    SystemCommandType   eSCT,
    BOOLEAN             bCommand
) {
    CS_VALUE_MAP_BEGIN( mapSystemCommandType )
        CS_VALUE_MAP( "CommandSequenceNumberResync",    SCT_CommandSequenceNumberResync ),
        CS_VALUE_MAP( "MessageSequenceNumberResync",    SCT_MessageSequenceNumberResync ),
        CS_VALUE_MAP( "SoftwareFlowControl",            SCT_SoftwareFlowControl ),
        CS_VALUE_MAP( "UnsolicitedStatus",              SCT_UnsolicitedStatus ),
    CS_VALUE_MAP_END
    
    BOOLEAN bAck = FALSE ;
    CHAR *sMsgType ;
    
    if ( ( eSCT & SCT_DataAcknowledge ) != 0 ) {
        eSCT = (SystemCommandType) ( eSCT & ~SCT_DataAcknowledge ) ;
        bAck = TRUE ;
    }
    if ( eSCT == SCT_CommandResponse ) {
        if ( bCommand ) {
            sMsgType = "CommandRequest" ;
        }
        else {
            sMsgType = "CommandResponse" ;
        }
    }
    else {
        sMsgType = sFormatMappedValue( mapSystemCommandType, (ULONGWORD) eSCT, pMemory ) ;
    }
    if ( bAck ) {
        CHAR *sResult = pcAllocateTemporaryMemory( pMemory, 48 ) ;
        strcpy( sResult, sMsgType ) ;
        strcat( sResult, " Acknowledge" ) ;
        return( sResult ) ;
    }
    else {
        return( sMsgType ) ;
    }
}

CHAR *
sCommandGroupId(
    TemporaryMemory *pMemory,
    CommandGroupId eCGI
) {
    CS_VALUE_MAP_BEGIN( mapCommandGroupId )
        CS_VALUE_MAP( "SystemInterface",                CGI_SystemInterface ),
        CS_VALUE_MAP( "Digital I/O",                    CGI_DigitalIo ),
        CS_VALUE_MAP( "Mode Command",                   CGI_ModeCommand ),
        CS_VALUE_MAP( "RfTransceiver",                  CGI_RfTransceiver ),
        CS_VALUE_MAP( "TagTransactionConfiguration",    CGI_TagTransactionConfiguration ),
        CS_VALUE_MAP( "Diagnostic",                     CGI_Diagnostic ),
        CS_VALUE_MAP( "Mask",                           CGI_Mask ),
    CS_VALUE_MAP_END

    return( sFormatMappedValue( mapCommandGroupId, (ULONGWORD) eCGI, pMemory ) ) ;
}

CHAR *
sGenericResponse(
    GenericInterfaceResponse eGIR
) {
    CS_VALUE_MAP_BEGIN( mapGenericInterfaceResponse )
        CS_VALUE_MAP( "GIR_SynchronousControlDataAcknowledge",          GIR_SynchronousControlDataAcknowledge ),
        CS_VALUE_MAP( "GIR_AsynchronousCommandComplete",                GIR_AsynchronousCommandComplete ),
        CS_VALUE_MAP( "GIR_AsynchronousCommandInProgress",              GIR_AsynchronousCommandInProgress ),

        CS_VALUE_MAP( "GIR_SynchronousCommandComplete",                 GIR_SynchronousCommandComplete ),
        CS_VALUE_MAP( "GIR_SynchronousCommandInProgress",               GIR_SynchronousCommandInProgress ),

        CS_VALUE_MAP( "GIR_SynchronousMessageLengthError",              GIR_SynchronousMessageLengthError ),
        CS_VALUE_MAP( "GIR_SynchronousMessageSequenceError",            GIR_SynchronousMessageSequenceError ),
        CS_VALUE_MAP( "GIR_SynchronousMessageQueueFullError",           GIR_SynchronousMessageQueueFullError ),
        CS_VALUE_MAP( "GIR_SynchronousCommandGroupError",               GIR_SynchronousCommandGroupError ),
        CS_VALUE_MAP( "GIR_SynchronousCommandTimeoutError",             GIR_SynchronousCommandTimeoutError ),
        CS_VALUE_MAP( "GIR_SynchronousCommandNACKError",                GIR_SynchronousCommandNACKError ),
        CS_VALUE_MAP( "GIR_SynchronousCommandFailedError",              GIR_SynchronousCommandFailedError ),
        CS_VALUE_MAP( "GIR_SynchronousSystemCommandError",              GIR_SynchronousSystemCommandError ),
        CS_VALUE_MAP( "GIR_SynchronousSubCommandError",                 GIR_SynchronousSubCommandError ),
        CS_VALUE_MAP( "GIR_SynchronousDataAcknowledgeResponseError",    GIR_SynchronousDataAcknowledgeResponseError ),
        CS_VALUE_MAP( "GIR_SynchronousInvalidControlWordError",         GIR_SynchronousInvalidControlWordError ),

        CS_VALUE_MAP( "GIR_AsynchronousMessageLengthError",             GIR_AsynchronousMessageLengthError ),
        CS_VALUE_MAP( "GIR_AsynchronousCommandSequenceError",           GIR_AsynchronousCommandSequenceError ),
        CS_VALUE_MAP( "GIR_AsynchronousMessageQueueFullError",          GIR_AsynchronousMessageQueueFullError ),
        CS_VALUE_MAP( "GIR_AsynchronousCommandGroupError",              GIR_AsynchronousCommandGroupError ),
        CS_VALUE_MAP( "GIR_AsynchronousCommandTimeoutError",            GIR_AsynchronousCommandTimeoutError ),
        CS_VALUE_MAP( "GIR_AsynchronousCommandNACKError",               GIR_AsynchronousCommandNACKError ),
        CS_VALUE_MAP( "GIR_AsynchronousCommandFailedError",             GIR_AsynchronousCommandFailedError ),
        CS_VALUE_MAP( "GIR_AsynchronousSystemCommandError",             GIR_AsynchronousSystemCommandError ),
        CS_VALUE_MAP( "GIR_AsynchronousSubCommandError",                GIR_AsynchronousSubCommandError ),        
        CS_VALUE_MAP( "GIR_AsynchronousDataAcknowledgeTimeoutError",    GIR_AsynchronousDataAcknowledgeTimeoutError ),
        CS_VALUE_MAP( "GIR_AsynchronousInvalidCommandDataError",        GIR_AsynchronousInvalidCommandDataError ),

        CS_VALUE_MAP( "GIR_SynchronousControlDataInvalid",              GIR_SynchronousControlDataInvalid ),
        CS_VALUE_MAP( "GIR_SynchronousControlSoftwareFlowControlOff",   GIR_SynchronousControlSoftwareFlowControlOff ),
        CS_VALUE_MAP( "GIR_SynchronousControlSoftwareFlowControlOn",    GIR_SynchronousControlSoftwareFlowControlOn ),    
    CS_VALUE_MAP_END

    CHAR *sMappedName = sMapValueToString( mapGenericInterfaceResponse,(ULONGWORD) eGIR ) ;
    return( sMappedName ) ;
}
