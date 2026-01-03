
/*************************************************************************
 *  Replace all occurances of "xx" with your 2 character component ID.
 *  The name of your message file should be xx_msgs.h where "xx" is also
 *  your component ID.
 *************************************************************************
 */

/*************************************************************************
 *  #define all the messages for the component.
 *************************************************************************
 */
#ifndef MH_MSGS_DEFINED

#define MH_MSGS_DEFINED
#define MH_MSG_BASE                     3000

#define MH_INIT_MISSING_TOKENS          MH_MSG_BASE + 0
#define MH_INIT_DUPLICATE_DEST          MH_MSG_BASE + 1
#define MH_INIT_DUPLICATE_DIST          MH_MSG_BASE + 2
#define MH_INIT_DUPLICATE_SHMEM         MH_MSG_BASE + 3
#define MH_READ_FAILURE                 MH_MSG_BASE + 4
#define MH_WRITE_FAILURE                MH_MSG_BASE + 5
#define MH_INIT_ALLOC_ERROR             MH_MSG_BASE + 6
#define MH_INIT_CREATE_DIST_FAILED      MH_MSG_BASE + 7
#define MH_INIT_CREATE_NOTQUEUE_FAILED  MH_MSG_BASE + 8
#define MH_INIT_INVALID_TOKEN           MH_MSG_BASE + 9
#define MH_INIT_NAME_ERROR              MH_MSG_BASE + 10
#define MH_INIT_NAME_NOT_FOUND          MH_MSG_BASE + 11
#define MH_INIT_SHR_MEM_ALLOC_FAIL      MH_MSG_BASE + 12
#define MH_INIT_EMPTY_DIST              MH_MSG_BASE + 13
#define MH_INIT_NO_CONFIG_INFO          MH_MSG_BASE + 14
/*
 * moved from below.  don't know why these are allocated this way, and it
 * must be wrong.  --sdf 14-FEB-1996
 */
#define MH_INIT_UNKNOWN_DEST            MH_MSG_BASE + 4
#define MH_INIT_SHARED_MEM_FAILED  fatal     MH_MSG_BASE + 5

#define MH_PRIORITY_TOO_LOW             MH_MSG_BASE + 15
#define MH_INVALID_DESTID               MH_MSG_BASE + 16
#define MH_INVALID_INDEX                MH_MSG_BASE + 17
#define MH_NOT_TASK                     MH_MSG_BASE + 18 
#define MH_QUEUED_ENTRY_RETURNED        MH_MSG_BASE + 19
#define MH_QUEUED_ENTRY_NOT_RETURNED    MH_MSG_BASE + 20
#define MH_QUEUED_EMPTY_FREE_POOL       MH_MSG_BASE + 21

#define MH_BFR_OFLOW                    MH_MSG_BASE + 22
#define MH_INIT_PROCESS                 MH_MSG_BASE + 23
#define MH_DATA_READ                    MH_MSG_BASE + 24
#define MH_NO_DATA_TO_READ              MH_MSG_BASE + 25
#define MH_UNABLE_ALLOC_MSG             MH_MSG_BASE + 26

#define MH_NETWORK_READ_FAILURE         MH_MSG_BASE + 27
#define MH_NETWORK_WRITE_FAILURE        MH_MSG_BASE + 28
#define MH_NETWORK_OPEN_FAILURE         MH_MSG_BASE + 29
#define MH_NET_HANDLE_CLONING_FAILURE   MH_MSG_BASE + 30
#define MH_NETWORK_READ_REPOST          MH_MSG_BASE + 31
#define MH_NETWORK_WRITE_REPOST         MH_MSG_BASE + 32
#define MH_MESSAGE_TOO_LONG             MH_MSG_BASE + 33
#define MH_RETURN_ERROR                 MH_MSG_BASE + 34
#define MH_NETTALK_DROP_GUARANTEED      MH_MSG_BASE + 35
#define MH_TASK_IN_USE                  MH_MSG_BASE + 36

/* REASON codes for Transaction File Manager */

#define TFM_REASON_BASE                 MH_MSG_BASE + 500

#define MH_TFM_INSUFFICIENT_PARAMETERS  TFM_REASON_BASE+1
#define MH_TFM_INSUFFICIENT_MEMORY      TFM_REASON_BASE+2
#define MH_TFM_FENCE_HIGHER_THAN_STATE  TFM_REASON_BASE+3
#define MH_TFM_FENCE_NOT_HIGHER_THAN_CURRENT TFM_REASON_BASE+4
#define MH_TFM_FENCE_HIGHER_THAN_TAIL   TFM_REASON_BASE+5
#define MH_TFM_TRANSACTION_FILE_CORRUPTED   TFM_REASON_BASE+6
#define MH_TFM_UNALLOWABLE_OVERFLOW     TFM_REASON_BASE+7
#define MH_TFM_ALLOWABLE_OVERFLOW       TFM_REASON_BASE+8
#define MH_TFM_FIND_ERROR               TFM_REASON_BASE+9
#define MH_TFM_UNKNOWN_MESSAGE          TFM_REASON_BASE+10
#define MH_TFM_FENCE_HIGHER_THAN_TAIL_GOAL TFM_REASON_BASE+11
#define MH_TFM_RETRANSMIT_START         TFM_REASON_BASE+12
#define MH_TFM_ACK_HIGHER_THAN_STATE    TFM_REASON_BASE+13
#define MH_TFM_ACK_NOT_HIGHER_THAN_CURRENT TFM_REASON_BASE+14
#define MH_TFM_ACK_HIGHER_THAN_TAIL     TFM_REASON_BASE+15
#define MH_TFM_ACK_NOT_HIGHER_THAN_FENCE    TFM_REASON_BASE+16
#define MH_TFM_FAILED_ASSERT            TFM_REASON_BASE+17
#define MH_TFM_TF_OPEN_FAILURE          TFM_REASON_BASE+18
#define MH_TFM_CPF_OPEN_FAILURE        TFM_REASON_BASE+19
#define MH_TFM_BETTER_FENCE_VIOLATION  TFM_REASON_BASE+20
#define MH_TFM_NULL_TO_FENCE_VIOLATION TFM_REASON_BASE+21
#define MH_TFM_NO_RETRANSMIT           TFM_REASON_BASE+22
#define MH_TFM_MAXIMUM_STATE_EXCEEDED  TFM_REASON_BASE+23
#define MH_TFM_FENCE_VIOLATION         TFM_REASON_BASE+24
#define MH_TFM_MISSING_CPF_INDEX_DAYS  TFM_REASON_BASE+25
#define MH_TFM_MISSING_CPF_INDEX_DAYS_VALUE  TFM_REASON_BASE+26
#define MH_TFM_CPF_INDEX_DAYS_LOW      TFM_REASON_BASE+27
#define MH_TFM_CONVERSION_NEEDED       TFM_REASON_BASE+28
#define MH_TFM_NO_ARCHIVE_CREATOR      TFM_REASON_BASE+29


#define MH_AM_MSG_BASE                 TFM_REASON_BASE+40

#define MH_AM_INSUFFICIENT_MEMORY       MH_AM_MSG_BASE+1
#define MH_AM_OPERATOR_FALSE_CANCEL     MH_AM_MSG_BASE+2
#define MH_AM_UNREQUESTED_MOUNT         MH_AM_MSG_BASE+3
#define MH_AM_UNABLE_TO_USE_TAPE        MH_AM_MSG_BASE+4
#define MH_AM_ARCHIVE_CREATION_FAILURE  MH_AM_MSG_BASE+5
#define MH_AM_UNKNOWN_MESSAGE           MH_AM_MSG_BASE+6
#define MH_AM_INSUFFICIENT_PARAMETERS   MH_AM_MSG_BASE+7
#define MH_AM_NO_START_CANDIDATE        MH_AM_MSG_BASE+8

#endif

#ifdef GEN_MESSAGE_TEXT
/*************************************************************************
 * Generate the message text.  Each entry is of the following format:
 *
 *  { GEN_MSG(msg_id, msg_status, msg_dest, msg_text) },
 *
 *      msg_id      - A message ID that has been defined above.
 *      msg_status  - Same status used in the RETCODE processing:
 *                      CS_STATUS_SUCCESS
 *                      CS_STATUS_ERROR         
 *                      CS_STATUS_SEVERE        
 *                      CS_STATUS_FATAL         
 *
 *      msg_dest    - The destination of the message and is one or all
 *                    of the following:
 *                      CS_MSG_DEST_LOG
 *                      CS_MSG_DEST_DISPLAY
 *      msg_text    - The text of the message.  Message inserts are
 *                    specified as $n, where "n" is the position number
 *                    of the parameter for a call to vCsMsgPut to display
 *                    a message.  For example the message number is
 *                    CS_IOERR_ERR and the text is a follows:
 *
 *                    "IO Error $1 reading file $2"
 *
 *                   The call to vCsMsgPut would be:
 *
 *                    vCsMsgPut( CS_IOERR_ERR,
 *                               "%d %s",
 *                               wIoErrNo, sFileName ) ;
 *
 *  The complete GEN_MSG statement for the above message would look like:
 *
 *      { GEN_MSG( CS_IOERR_ERR,   
 *                 CS_STATUS_ERROR 
 *                 CS_MSG_DEST_LOG, 
 *                 "IO Error $1 reading file $2" ) } ,
 *
 *
 *  Note: The curly braces and the ending comma is required.
 *************************************************************************
 */

{ GEN_MSG( MH_INIT_MISSING_TOKENS,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG ,
           "Parameters missing from <$1>, <$2> parameters are required." ) },


{ GEN_MSG( MH_INIT_DUPLICATE_DEST,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG ,
           "Destination ID <$1> on <$2 $3> was previously specified." ) },

{ GEN_MSG( MH_INIT_DUPLICATE_DIST,
           CS_STATUS_ERROR,                     
           CS_MSG_DEST_LOG ,
           "Distribution ID on <$1 $2> was previously specified." ) },

{ GEN_MSG( MH_INIT_DUPLICATE_SHMEM,
           CS_STATUS_FATAL,
           CS_MSG_DEST_LOG ,
           "Duplicate MH shared memory name." ) },

{ GEN_MSG( MH_READ_FAILURE,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG,
           "Task is unable to read messages from the Message Handler.") },

{ GEN_MSG( MH_WRITE_FAILURE,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG,
           "Task is unable to write messages to the Message Handler.") },

{ GEN_MSG( MH_INIT_ALLOC_ERROR,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG ,
           "Memory allocation failure for <$1>." ) },

{ GEN_MSG( MH_INIT_INVALID_TOKEN,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG ,
           "<$1> is invalid when used with <$2>." ) },

{ GEN_MSG( MH_INIT_NAME_ERROR,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG ,
           "<$1> is not a $2 in <$3 $4>." ) },

{ GEN_MSG( MH_INIT_NAME_NOT_FOUND,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG ,
           "$1 <$2> not found in <$3 $4>." ) },

{ GEN_MSG( MH_INIT_SHR_MEM_ALLOC_FAIL,
           CS_STATUS_FATAL,
           CS_MSG_DEST_LOG ,
           "Unable to allocate shared memory, Reason: $1." ) },

{ GEN_MSG( MH_INIT_EMPTY_DIST,
           CS_STATUS_WARNING,
           CS_MSG_DEST_LOG,
           "Dist list <$1> has no notification queues.") },


{ GEN_MSG( MH_INIT_NO_CONFIG_INFO,
           CS_STATUS_FATAL,
           CS_MSG_DEST_LOG ,
           "Configuration file missing data to create $1.") }, 

{ GEN_MSG( MH_PRIORITY_TOO_LOW,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG,
           "Priority <$1> for message is below 1.") },

{ GEN_MSG( MH_INVALID_DESTID,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG,
          "Unable to find a DIST LIST for destination $1 <$2>.") },


{ GEN_MSG( MH_INVALID_INDEX,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG,
           "Distribution list <$1> does not have index <$2>.") },

{ GEN_MSG( MH_NOT_TASK,
           CS_STATUS_WARNING,
           CS_MSG_DEST_LOG,
           "Task <$1> will not be a user of Message Handler.") },

{ GEN_MSG( MH_QUEUED_EMPTY_FREE_POOL,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG,
           "Task <$1> has no free priority <$2> free queues.") },

{ GEN_MSG( MH_NETWORK_READ_FAILURE,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG,
           "Task is unable to read messages from the network.") },

{ GEN_MSG( MH_NETWORK_WRITE_FAILURE,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG,
           "Task is unable to write messages to the network.") },

{ GEN_MSG( MH_NETWORK_OPEN_FAILURE,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG,
           "Task is unable to open the network.") },

{ GEN_MSG( MH_NET_HANDLE_CLONING_FAILURE,
           CS_STATUS_ERROR,
           CS_MSG_DEST_LOG,
           "Task is unable to clone the network write handle.") },

{ GEN_MSG( MH_NETWORK_READ_REPOST,
            CS_STATUS_WARNING,
            CS_MSG_DEST_LOG,
            "Network read error, reposting Network read.") },

{ GEN_MSG( MH_NETWORK_WRITE_REPOST,
            CS_STATUS_WARNING,
            CS_MSG_DEST_LOG,
            "Network write error, reposting network write.") },

{ GEN_MSG( MH_MESSAGE_TOO_LONG,
            CS_STATUS_WARNING,
            CS_MSG_DEST_LOG,
            "Message length: $1 exceeds maximum allowed: $2.") },

{ GEN_MSG( MH_RETURN_ERROR,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
  "Returning with error at $1 in source file $2, STATUS=$3, REASON=$4.") },

{ GEN_MSG( MH_NETTALK_DROP_GUARANTEED,
           CS_STATUS_WARNING,
           CS_MSG_DEST_LOG,
           "Dropping guaranteed message for source $1 and destination $2 at $3.")
    },

{ GEN_MSG( MH_TFM_FENCE_HIGHER_THAN_STATE,
        CS_STATUS_WARNING,
        CS_MSG_DEST_LOG,
    "The requested fence is higher than the current state." ) } ,

{ GEN_MSG( MH_TFM_FENCE_NOT_HIGHER_THAN_CURRENT,
        CS_STATUS_WARNING,
        CS_MSG_DEST_LOG,
    "The requested fence isn't higher than current fence." ) },

{ GEN_MSG( MH_TFM_FENCE_HIGHER_THAN_TAIL,
        CS_STATUS_WARNING,
        CS_MSG_DEST_LOG,
    "The requested fence is higher than the active retransmission." ) },

{ GEN_MSG( MH_TFM_TRANSACTION_FILE_CORRUPTED,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
    "The transaction file and/or it's checkpoint files are corrupt.") },

{ GEN_MSG( MH_TFM_FENCE_HIGHER_THAN_TAIL_GOAL,
        CS_STATUS_WARNING,
        CS_MSG_DEST_LOG,
    "The requested fence is higher than start of retransmission." ) },

{ GEN_MSG( MH_TFM_RETRANSMIT_START,
           CS_STATUS_WARNING,
           CS_MSG_DEST_LOG,
           "Initiating retransmission for source $1 and destination $2 at $3.")
    },

{ GEN_MSG( MH_TFM_ACK_HIGHER_THAN_STATE,
        CS_STATUS_WARNING,
        CS_MSG_DEST_LOG,
"The requested ack ($1,$2):$3 is higher than the current state $4." ) } ,

{ GEN_MSG( MH_TFM_ACK_NOT_HIGHER_THAN_CURRENT,
        CS_STATUS_WARNING,
        CS_MSG_DEST_LOG,
"The requested ack ($1,$2):$3 isn't higher than current ack $4." ) },

{ GEN_MSG( MH_TFM_ACK_HIGHER_THAN_TAIL,
        CS_STATUS_WARNING,
        CS_MSG_DEST_LOG,
"The requested ack ($1,$2):$3 is higher than the active retransmission $4." ) },

{ GEN_MSG( MH_TFM_ACK_NOT_HIGHER_THAN_FENCE,
        CS_STATUS_WARNING,
        CS_MSG_DEST_LOG,
"The requested ack ($1,$2):$3 is't higher than fence $4." ) },

{ GEN_MSG( MH_TFM_FAILED_ASSERT,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
    "Assertion failed at line $1 in file $2.  RLink State:\n($3,$4) (S$5,$6) (T$7,$8,G$9) (A$10,$11,G$12) (F$13,$14,G$15) (S$16,$17)"
 ) },

{ GEN_MSG( MH_TFM_TF_OPEN_FAILURE,
                CS_STATUS_ERROR,
                CS_MSG_DEST_LOG,
        "Failure to open transaction file $1." ) },

{ GEN_MSG( MH_TFM_CPF_OPEN_FAILURE,
                CS_STATUS_ERROR,
                CS_MSG_DEST_LOG,
        "Failure to open checkpoint file $1." ) },

{ GEN_MSG( MH_TFM_BETTER_FENCE_VIOLATION,
                CS_STATUS_ERROR,
                CS_MSG_DEST_LOG,
"Recovering RLink($1,$2) has a better fence $2 previous best fence $3.")},

{ GEN_MSG( MH_TFM_NULL_TO_FENCE_VIOLATION,
                CS_STATUS_ERROR,
                CS_MSG_DEST_LOG,
"Nullifying RLink($1,$2) to best fence $3 and discarding $4 thru $5.")},

{ GEN_MSG( MH_TFM_NO_RETRANSMIT           ,
                CS_STATUS_ERROR,
                CS_MSG_DEST_LOG,
"RLink($1,$2) has no data at all.  Retransmit request bounced: $4.")},

{ GEN_MSG( MH_TFM_MAXIMUM_STATE_EXCEEDED  ,
                CS_STATUS_ERROR,
                CS_MSG_DEST_LOG,
"RLink($1,$2) has a maximum state of $3.  Retransmit request bounced: $4.")},

{ GEN_MSG( MH_TFM_FENCE_VIOLATION         ,
                CS_STATUS_ERROR,
                CS_MSG_DEST_LOG,
"RLink($1,$2) has a fence of $3.  Retransmit request violating fence: $4.")},

{ GEN_MSG( MH_TFM_MISSING_CPF_INDEX_DAYS         ,
                CS_STATUS_ERROR,
                CS_MSG_DEST_LOG,
"The configuration keyword CPF_INDEX_DAYS is missing.")},

{ GEN_MSG( MH_TFM_MISSING_CPF_INDEX_DAYS_VALUE         ,
                CS_STATUS_ERROR,
                CS_MSG_DEST_LOG,
"The configuration keyword CPF_INDEX_DAYS is missing its numeric value.")},

{ GEN_MSG( MH_TFM_CPF_INDEX_DAYS_LOW         ,
                CS_STATUS_ERROR,
                CS_MSG_DEST_LOG,
"The configuration keyword CPF_INDEX_DAYS has a value of $1 which is too low.")},

{ GEN_MSG( MH_TFM_CONVERSION_NEEDED         ,
                CS_STATUS_ERROR,
                CS_MSG_DEST_LOG,
"The transaction files must be converted from format $1 to format $2.")},

{ GEN_MSG( MH_TFM_NO_ARCHIVE_CREATOR        ,
                CS_STATUS_ERROR,
                CS_MSG_DEST_LOG,
  "The archive creation task has not been started.")},

{ GEN_MSG( MH_AM_INSUFFICIENT_MEMORY,
           CS_STATUS_FATAL,
           CS_MSG_DEST_LOG,
           "Insufficient memory for task Archive Manager.") },

{ GEN_MSG( MH_AM_OPERATOR_FALSE_CANCEL,
           CS_STATUS_WARNING,
           CS_MSG_DEST_LOG,
           "Operator cancelled nonexistent Archive request.") },

{ GEN_MSG( MH_AM_UNREQUESTED_MOUNT,
           CS_STATUS_WARNING,
           CS_MSG_DEST_LOG,
           "Archive tape mounted without an active Archive request.") },

{ GEN_MSG( MH_AM_UNABLE_TO_USE_TAPE,
           CS_STATUS_WARNING,
           CS_MSG_DEST_LOG,
           "Tape <$1> failed to fulfill Archive request.") },

{ GEN_MSG( MH_AM_ARCHIVE_CREATION_FAILURE,
           CS_STATUS_WARNING,
           CS_MSG_DEST_LOG,
           "Failed to create Archive on Tape <$1>.") },

{ GEN_MSG( MH_AM_UNKNOWN_MESSAGE,
           CS_STATUS_WARNING,
           CS_MSG_DEST_LOG,
           "Archive Manager Operation <$1> unknown.") },

#endif
