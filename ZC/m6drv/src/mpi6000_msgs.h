#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_msgs.c - MPI6000 message processing functions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for MPI6000-specific constants
*   and message structures.
*
*+  Revision History:
*       11-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_msgs
#define _mpi6000_msgs

#include "mpi6000_memory.h"

typedef enum {
    SCT_CommandRequest                                  = 0x00,
    SCT_CommandResponse                                 = 0x00,
    SCT_DataAcknowledge                                 = 0x01,
    SCT_CommandSequenceNumberResync                     = 0x02,
    SCT_MessageSequenceNumberResync                     = 0x04,
    SCT_SoftwareFlowControl                             = 0x08,
    SCT_UnsolicitedStatus                               = 0x10,
    SCT_Mask                                            = 0x1F
} SystemCommandType ;

typedef enum {
    CGI_SystemInterface                                 = 0x80,
    CGI_DigitalIo                                       = 0x40,
    CGI_RfTransceiver                                   = 0x20,
    CGI_TagTransactionConfiguration                     = 0x10,
    CGI_ModeCommand                                     = 0x04,
    CGI_Diagnostic                                      = 0x02,
    CGI_Mask                                            = 0xFE
} CommandGroupId ;

typedef enum {
    Allegro_Protocol                                    = 0,
    SeGo_Protocol                                       = 1,
    Iag_Protocol                                        = 2,
    Cvisn_Protocol                                      = 3,
    Title21_Protocol                                    = 4,
    Ata_Protocol                                        = 5
} TransponderProtocol ;

typedef enum {
    GIR_SynchronousCommandComplete                      = 0x8800,
    GIR_SynchronousCommandInProgress                    = 0x8801,

    GIR_AsynchronousCommandComplete                     = 0x4800,
    GIR_AsynchronousCommandInProgress                   = 0x4801,

    GIR_QueuedMsgRateLowSetPointWarning                 = 0x8400,
    GIR_QueuedMsgRateHighSetPointWarning                = 0x8401,

    GIR_SynchronousMessageLengthError                   = 0x8200,
    GIR_SynchronousMessageSequenceError                 = 0x8201,
    GIR_SynchronousMessageQueueFullError                = 0x8202,
    GIR_SynchronousCommandGroupError                    = 0x8203,
    GIR_SynchronousCommandTimeoutError                  = 0x8204,
    GIR_SynchronousCommandNACKError                     = 0x8205,
    GIR_SynchronousCommandFailedError                   = 0x8206,
    GIR_SynchronousSystemCommandError                   = 0x8207,
    GIR_SynchronousSubCommandError                      = 0x8208,
    GIR_SynchronousDataAcknowledgeResponseError         = 0x8209,
    GIR_SynchronousInvalidControlWordError              = 0x820A,

    GIR_AsynchronousMessageLengthError                  = 0x4200,
    GIR_AsynchronousCommandSequenceError                = 0x4201,
    GIR_AsynchronousMessageQueueFullError               = 0x4202,
    GIR_AsynchronousCommandGroupError                   = 0x4203,
    GIR_AsynchronousCommandTimeoutError                 = 0x4204,
    GIR_AsynchronousCommandNACKError                    = 0x4205,
    GIR_AsynchronousCommandFailedError                  = 0x4206,
    GIR_AsynchronousSystemCommandError                  = 0x4207,
    GIR_AsynchronousSubCommandError                     = 0x4208,
    GIR_AsynchronousDataAcknowledgeTimeoutError         = 0x4209,
    GIR_AsynchronousInvalidControlWordError             = 0x420A,
    GIR_AsynchronousInvalidCommandDataError             = 0x420B,
    
    GIR_SynchronousControlDataAcknowledge               = 0x8100,
    GIR_SynchronousControlDataInvalid                   = 0x8101,
    GIR_SynchronousControlSoftwareFlowControlOff        = 0x8102,
    GIR_SynchronousControlSoftwareFlowControlOn         = 0x8104
} GenericInterfaceResponse ;


typedef struct {
    UCHAR ucMsgSeqNum ;
    SystemCommandType eCommandType ;
    CommandGroupId eCommandGroupId ;
    UCHAR ucCmdSeqNum ;
} CommandMessageHeader ;

typedef struct {
    CommandMessageHeader Hdr ;
    UWORD uwCommandCode ;
    ByteString *pbsData ;
} CommandRequestMsg ;

typedef struct {
    CommandMessageHeader Hdr ;
    UWORD uwResponse ;
    ByteString *pbsData ;
} CommandResponseMsg ;

typedef struct {
    CommandMessageHeader Hdr ;
    UWORD uwResponse ;
    UCHAR ucMessageSequenceNumber ;
} DataAcknowledgeMsg ;


void vSerialize_CommandWord(
    ByteString *bs,
    SystemCommandType eSystemCommandType,
    CommandGroupId eCommandGroupId
) ;

void vDeserialize_CommandWord(
    ByteString *bs,
    SystemCommandType *peSystemCommandType,
    CommandGroupId *peCommandGroupId
) ;

void vSerialize_CommandMessageHeader(
    CommandMessageHeader *pHdr,
    ByteString *bs
) ;

void vDeserialize_CommandMessageHeader(
    ByteString *bs,
    CommandMessageHeader *pHdr
) ;

void vSerialize_Data(
    ByteString *pbsData,
    ByteString *bs
) ;

void vDeserialize_Data(
    ByteString *bs,
    ByteString *pbsData
) ;

void vSerialize_CommandRequestMsg(
    CommandRequestMsg *pMsg,
    ByteString *bs
) ;

void vSerialize_CommandResponseMsg(
    CommandResponseMsg *pMsg,
    ByteString *bs
) ;

void vSerialize_DataAcknowledgeMsg(
    DataAcknowledgeMsg *pMsg,
    ByteString *bs
) ;

CHAR *sSystemCommandType(
    TemporaryMemory         *pMemory,
    SystemCommandType       eSCT,
    BOOLEAN                 bCommand
) ;

CHAR *sCommandGroupId(
    TemporaryMemory *pMemory,
    CommandGroupId eCGI
) ;

CHAR *sGenericResponse(
    GenericInterfaceResponse eGIR
) ;

#endif
