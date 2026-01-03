#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_groupinterface.h - MPI6000 Command Group Interface definitions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for symbols exported by the
*   mpi6000_groupinterface.c module.
*
*+  Revision History:
*       20-Jan-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_groupinterface
#define _mpi6000_groupinterface

/*
 * Prerequisites
 */
#include "mpi6000_memory.h"
#include "mpi6000_bytestrings.h"
#include "mpi6000_queues.h"
#include "mpi6000_lists.h"
#include "mpi6000_timers.h"

#include "mpi6000_msgs.h"

#include "mpi6000_interface.h"

/*
 * Exports
 */
typedef UWORD (*CommandGroupHandler)(
    void                    *pvCGI,
    CommandMessageHeader    *pHdr,
    ByteString              *pbsData
) ;

typedef struct {
    CHAR                    *sName ;
    CommandGroupId          eCommandGroupId ;
    CommandState            eCommandState ;
    UCHAR                   ucInCmdSeqNum ;
    UCHAR                   ucOutCmdSeqNum ;
    SyncState               eSyncState ;            /* Sync State of command sequence numbers */
    ObjectQueue             *pWriteQueue ;    
    BOOLEAN                 bFlowControlEnabled ;
    BOOLEAN                 bCommandPauseInProgress ;
    CommandGroupHandler     pHandler ;
    Timer                   *pAckTimer ;
    Timer                   *pCommandCompletionTimer ;
    Timer                   *pCommandPauseTimer ;
    UCHAR                   ucAckTimeouts ;
    UCHAR                   ucCommandTimeouts ;
    void                    *pvCommandInterface ;
    BOOLEAN                 bLogSequenceNumberActivity ;

    CommandGroupStats       Stats ;    
    void                    *pvGroupSB ;
} CommandGroupInterface ;

typedef UWORD (*CommandGroupInitializer)(
    CommandGroupInterface   *pCGI
) ;

    
/*
 * Generic Message Definitions
 */
 
typedef struct {
    UCHAR       ucExpectedMessageSequenceNumber ;
    UCHAR       ucReceivedMessageSequenceNumber ;
} MessageSequenceErrorResponse ;

typedef struct {
    UWORD       uwExpectedMessageLength ;
    UWORD       uwReceivedMessageLength ;
} MessageLengthErrorResponse ;

typedef struct {
    UCHAR       ucExpectedCommandSequenceNumber ;
    UCHAR       ucReceivedCommandSequenceNumber ;
} CommandSequenceErrorResponse ;

typedef struct {
    UWORD       uwSubCommand ;
} SubCommandErrorResponse ;

/*
 * Generic Command Definitions
 */
typedef struct {
    UCHAR       ucNewMessageSequenceNumber ;
} MessageSequenceResyncCommand ;

BS_BITSTREAM_INFO *pMessageSequenceResyncCommand( void ) ;
   

/*
 * Exported functions
 */

CommandGroupInterface *pCreateCommandGroupInterface(
    CommandInterface            *pCI,
    CHAR                        *sName,
    CommandGroupId              eId,
    CommandGroupInitializer     puwfInitializer
) ;

void vInitializeCommandRequestQueue(
    CommandInterface        *pCI
) ;

CommandGroupInterface *pFindCommandGroupInterface(
    CommandInterface        *pCI,
    CommandGroupId          eId
) ;

ByteString *pbsGetActiveIoBuffer(
    CommandGroupInterface   *pCGI
) ;

void vQueueCommandRequest(
    CommandInterface        *pCI,
    CommandGroupId          eCommandGroupId,
    UWORD                   uwCommandCode,
    ByteString              *pbsData
) ;

CommandQueueEntry *pQueueCommandRequestMsg(
    CommandInterface        *pCI,
    CommandGroupId          eCommandGroupId,
    SystemCommandType       eCommandType,
    UWORD                   uwCommandCode,
    ByteString              *pbsData
) ;

void vPushSystemCommandMsg(
    CommandInterface        *pCI,
    CommandGroupId          eCommandGroupId,
    SystemCommandType       eCommandType,
    ByteString              *pbsData
) ;

void vSendNextQueuedMessage(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI
) ;


void vSendDataAcknowledgeMsg(
    CommandInterface        *pCI,
    CommandMessageHeader    *pHdr
) ;

void vMessageAckTimeoutHandler(
    void        *pvCGI,
    UWORD       uwTimerId 
) ;

void vCommandCompletionTimeoutHandler(
    void        *pvCGI,
    UWORD       uwTimerId 
) ;

void vResetCommandGroupInterface(
    CommandGroupInterface *pCGI
) ;

void vReleaseCommandQueueEntry(
    CommandGroupInterface   *pCGI,
    CommandQueueEntry       *pCQEr
) ;

void vReleaseIoBuffers(
    CommandGroupInterface *pCGI
) ;

CHAR * sCommandCode(
    CommandInterface        *pCI,
    CommandGroupId          eCommandGroupId,
    UWORD                   uwCommand
) ;

CHAR * sResponseCode(
    CommandInterface        *pCI,
    CommandGroupId          eCommandGroupId,
    UWORD                   uwResponse
) ;

void vLogCommandResponse(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    UWORD                   uwResponseCode,
    UWORD                   uwCommandCode
) ;

void vLogNoCommandResponseHandler(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    UWORD                   uwResponseCode,
    UWORD                   uwCommandCode
) ;

UWORD uwHandleCommonResponses(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    UWORD                   uwResponseCode,
    ByteString              *pbsData
) ;

void vHandleCommonUnsolicitedResponses(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    UWORD                   uwResponseCode,
    ByteString              *pbsMsg
) ;

void vSetCommandState(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    CommandState            eNewCommandState
) ;

void vSetCommandSyncState(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    SyncState               newSyncState
) ;

void vPackAndSendCommand(
    CommandInterface    *pCI,
    CommandGroupId      eGroupId,
    UWORD               uwCommandCode,
    void                *pvStruct,
    BS_BITSTREAM_INFO   *pBitStreamDefinition
) ;

BOOLEAN bUnpackGroupMessageBitStream(
    CommandInterface        *pCI,
    BS_BITSTREAM_INFO       *pBitStreamInfo,
    ByteString              *pbsBitStreamData,
    void                    *pvStruct,
    size_t                  stStructSize
) ;

void vDeclareCommandEvent(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    CommandEvent            eCommandEvent
) ;

UWORD uwSystemInterfaceGroupInitializer(
    CommandGroupInterface   *pCGI
) ;

UWORD uwDigitalIoGroupInitializer(
    CommandGroupInterface   *pCGI
) ;

UWORD uwRfTransceiverGroupInitializer(
    CommandGroupInterface   *pCGI
) ;

UWORD uwTagConfigurationGroupInitializer(
    CommandGroupInterface   *pCGI
) ;

UWORD uwTagTransactionGroupInitializer(
    CommandGroupInterface   *pCGI
) ;

UWORD uwTagSequenceGroupInitializer(
    CommandGroupInterface   *pCGI
) ;

UWORD uwDiagnosticInterfaceGroupInitializer(
    CommandGroupInterface   *pCGI
) ;

void vSetIncomingCommandSequenceNumber(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    UCHAR                   ucNewSequenceNumber
) ;

void vIncrementIncomingCommandSequenceNumber(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI
) ;

void vSetOutgoingCommandSequenceNumber(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI,
    UCHAR                   ucNewSequenceNumber
) ;

void vIncrementOutgoingCommandSequenceNumber(
    CommandInterface        *pCI,
    CommandGroupInterface   *pCGI
) ;


void vResetCommandGroupStatistics(
    CommandGroupInterface   *pCGI
) ;

void vQueueSequenceNumberResyncMsg(
    CommandInterface        *pCI,
    CommandGroupId          eCommandGroupId,
    SystemCommandType       eCommandType,
    UCHAR                   ucNewSequenceNumber
) ;

#endif
