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
#ifndef CS_MSGS_DEFINED

#define CS_MSGS_DEFINED

#define CS_ARCS_INIT_COMPLETE           CS_MSG_BASE + 0
#define CS_ARCS_PROC_COMPLETE           CS_MSG_BASE + 1
#define CS_MEMORY_STAT                  CS_MSG_BASE + 2
#define CS_TEXT_NOT_FOUND               CS_MSG_BASE + 3
#define CS_INIT_DUPE_CALL               CS_MSG_BASE + 4
#define CS_FAILED_MEMORY_ALLOCATION     CS_MSG_BASE + 5
#define CS_NO_MH_SHMEM                  CS_MSG_BASE + 6
#define CS_REASON_LOCKSTAT_BAD          CS_MSG_BASE + 7
#define CS_REASON_MH_OPEN_FAILED        CS_MSG_BASE + 8
#define CS_REASON_NULL_POINTER          CS_MSG_BASE + 9

#define CS_ARCS_MSG_NOT_FOUND           CS_MSG_BASE + 20 
#define CS_MSGERR_RECURSIVE             CS_MSG_BASE + 21
#define CS_MSGERR_INSERT_OMITTED        CS_MSG_BASE + 22
#define CS_MSGERR_INSERT_SYNTAX_ERROR   CS_MSG_BASE + 23
#define CS_MSGERR_MESSAGE_TOO_LONG      CS_MSG_BASE + 24
#define CS_MSGERR_INSERT_NOT_USED       CS_MSG_BASE + 25

#define CS_CONFIG_NO_GETFIRST           CS_MSG_BASE + 30
#define CS_CONFIG_OPEN_ERR              CS_MSG_BASE + 31
#define CS_CONFIG_IO_PARM_MISSING       CS_MSG_BASE + 32
#define CS_CONFIG_DEBUG_PARM_MISSING    CS_MSG_BASE + 33
#define CS_CONFIG_DEBUG_COMPONENT       CS_MSG_BASE + 34
#define CS_CONFIG_DEBUG_TYPE            CS_MSG_BASE + 35
#define CS_CONFIG_DID_NOT_FIND_KEYWORD  CS_MSG_BASE + 36

#define CS_SYSCALL_ENOENT               CS_MSG_BASE + 50
#define CS_SYSCALL_ENOMEM               CS_MSG_BASE + 51
#define CS_SYSCALL_E2BIG                CS_MSG_BASE + 52
#define CS_SYSCALL_ENOEXEC              CS_MSG_BASE + 53
#define CS_SYSCALL_LAT_ABORT            CS_MSG_BASE + 54
#define CS_SYSCALL_UNKNOWN              CS_MSG_BASE + 55
#define CS_SYSCALL_CMDERR               CS_MSG_BASE + 56

#define CS_IOERR_INVALID_ARCS_NUM       CS_MSG_BASE + 100
#define CS_IOERR_CLOSE                  CS_MSG_BASE + 101
#define CS_IOERR_WRITE                  CS_MSG_BASE + 102
#define CS_IOERR_INVALID_OPENMODE       CS_MSG_BASE + 103
#define CS_IOERR_INVALID_FILETYPE       CS_MSG_BASE + 104
#define CS_IOERR_IOCONTROL_ALLOC        CS_MSG_BASE + 105
#define CS_IOERR_SEEK_FAILURE           CS_MSG_BASE + 106
#define CS_IOERR_FILE_OPENED            CS_MSG_BASE + 107
#define CS_IOERR_EOF                    CS_MSG_BASE + 108
#define CS_IOERR_IOERR                  CS_MSG_BASE + 109
#define CS_IOERR_ARCSFILE_ALLOC         CS_MSG_BASE + 110
#define CS_IOERR_GETPOS                 CS_MSG_BASE + 111
#define CS_IOERR_SETPOS                 CS_MSG_BASE + 112
#define CS_IOERR_GETS                   CS_MSG_BASE + 113
#define CS_IOERR_ALLOC_FILENAME         CS_MSG_BASE + 114
#define CS_IOERR_OPEN_FAILURE           CS_MSG_BASE + 115
#define CS_IOERR_OPEN_WITH_RETRY_FAILED CS_MSG_BASE + 116
#define CS_IOERR_ACCESS_TYPE            CS_MSG_BASE + 117 
#define CS_IOERR_SIZE_FAILURE           CS_MSG_BASE + 118
#define CS_IOERR_FLUSH_FAILURE          CS_MSG_BASE + 119

#define CS_M_TOKEN_EXCESS_TOKENS        CS_MSG_BASE + 131
#define CS_M_TOKEN_KEYWORD_NOT_FOUND    CS_MSG_BASE + 132
#define CS_M_TOKEN_REQ_VALUE_MISSING    CS_MSG_BASE + 133
#define CS_M_TOKEN_ILLEGAL_TOKEN        CS_MSG_BASE + 134
#define CS_M_TOKEN_ILLEGAL_ZERO_VALUE   CS_MSG_BASE + 135
#define CS_M_TOKEN_BELOW_BOUNDS_MOD     CS_MSG_BASE + 136
#define CS_M_TOKEN_ABOVE_BOUNDS_MOD     CS_MSG_BASE + 137
#define CS_M_TOKEN_UNREC_BOOLEAN_VALUE  CS_MSG_BASE + 138
#define CS_M_TOKEN_TOO_LONG_TRUNCATED   CS_MSG_BASE + 139
#define CS_M_TOKEN_CONFIG_FILE_ERROR    CS_MSG_BASE + 140

#define CS_REASON_ABORT                 CS_MSG_BASE + 160
#define CS_REASON_CONNECTFAIL           CS_MSG_BASE + 161
#define CS_REASON_INVALID_ITEM_SIZE     CS_MSG_BASE + 162
#define CS_REASON_INVALID_LOGIN         CS_MSG_BASE + 163
#define CS_REASON_LINKABORT             CS_MSG_BASE + 164
#define CS_REASON_LINKDISCONNECT        CS_MSG_BASE + 165
#define CS_REASON_LINKEXIT              CS_MSG_BASE + 166
#define CS_REASON_UNKNOWN_TRANSPORT_TYPE    CS_MSG_BASE + 167
#define CS_REASON_UNKNOWN_NODE          CS_MSG_BASE + 168

#define CS_REASON_TIME_SERVICES_UNINI   CS_MSG_BASE + 170
#define CS_REASON_SYSTEM_SERVICE_ERROR  CS_MSG_BASE + 171
#define CS_REASON_SET_SYSTEM_CLOCK_ERR  CS_MSG_BASE + 172
#define CS_REASON_FAILED_TIME_SERV_INIT CS_MSG_BASE + 173
#define CS_REASON_UNKNOWN_ERROR_CODE    CS_MSG_BASE + 174
#define CS_REASON_INVALID_DEVICE_NAME   CS_MSG_BASE + 175
#define CS_REASON_DEVICE_ALLOCATED      CS_MSG_BASE + 176
#define CS_REASON_DLSTTZ_SET_ERROR      CS_MSG_BASE + 177
/*      123456789012345678901234567890   */

/*
 * some of the following errors are used internally by CS, and others are
 * used externally by calling functions.
 */
#define CS_REASON_LOCK_ERROR            CS_MSG_BASE + 188
#define CS_REASON_FAILED_EVENT_GET      CS_MSG_BASE + 189
#define CS_REASON_NO_EVENT              CS_MSG_BASE + 190
#define CS_REASON_INVALID_EVENT         CS_MSG_BASE + 191
#define CS_REASON_CREATED               CS_MSG_BASE + 192
#define CS_REASON_EVENT_WAS_SET         CS_MSG_BASE + 193
#define CS_REASON_EVENT_WAS_CLEAR       CS_REASON_UNSPECIFIED
#define CS_REASON_INSUF_PRIV            CS_MSG_BASE + 194
#define CS_REASON_INSUF_MEMORY          CS_MSG_BASE + 195
#define CS_REASON_NO_CHANNEL            CS_MSG_BASE + 196
#define CS_REASON_INVALID_CHANNEL       CS_MSG_BASE + 197
#define CS_REASON_UNSUPPORTED_CONFIG    CS_MSG_BASE + 198
#define CS_REASON_INSUF_ARG             CS_MSG_BASE + 199
#define CS_REASON_BAD_CONFIG_FORMAT     CS_MSG_BASE + 200
#define CS_REASON_ISR_TABLE_FULL        CS_MSG_BASE + 201
#define CS_REASON_POLL_FULL             CS_MSG_BASE + 202
#define CS_REASON_INVALID_BUFFER        CS_MSG_BASE + 203
#define CS_REASON_INVALID_FUNCTION      CS_MSG_BASE + 204
#define CS_REASON_INVALID_PRIORITY      CS_MSG_BASE + 205
#define CS_REASON_NO_DEVICE             CS_MSG_BASE + 206
#define CS_REASON_PARITY                CS_MSG_BASE + 207
#define CS_REASON_FRAMING               CS_MSG_BASE + 208
#define CS_REASON_OVERRUN               CS_MSG_BASE + 209
#define CS_REASON_CHANNEL_NOT_ASSIGNED  CS_MSG_BASE + 210
#define CS_REASON_INVALID_BIT_NUMBER    CS_MSG_BASE + 211
#define CS_REASON_INVALID_BAUD_RATE     CS_MSG_BASE + 212
#define CS_REASON_INVALID_PARITY        CS_MSG_BASE + 213
#define CS_REASON_INVALID_STOPBITS      CS_MSG_BASE + 214
#define CS_REASON_INVALID_DATABITS      CS_MSG_BASE + 215
#define CS_REASON_IO_WAS_CANCELLED      CS_MSG_BASE + 216
#define CS_REASON_DUPLICATE_DEVICE      CS_MSG_BASE + 217
#define CS_REASON_BAD_STACK_SIZE        CS_MSG_BASE + 218
#define CS_REASON_UNKNOWN_ROUTINE       CS_MSG_BASE + 219
#define CS_REASON_UNEXPECTED_IOERR      CS_MSG_BASE + 220
#define CS_REASON_NO_PROCESS_SLOT       CS_MSG_BASE + 221
#define CS_REASON_INVALID_PID           CS_MSG_BASE + 222
#define CS_REASON_UNKNOWN_SHMEM         CS_MSG_BASE + 223
#define CS_REASON_NO_SUCH_TASK          CS_MSG_BASE + 224
#define CS_REASON_LOCK_FAIL             CS_MSG_BASE + 225
#define CS_REASON_TIMEOUT               CS_MSG_BASE + 226
#define CS_REASON_NOT_QUEUED            CS_MSG_BASE + 227
#define CS_REASON_FILE_NOT_FOUND        CS_MSG_BASE + 228
#define CS_REASON_PATH_NOT_FOUND        CS_MSG_BASE + 229
#define CS_REASON_BAD_NETPATH           CS_MSG_BASE + 230

#define CS_NOS_BASE                     CS_MSG_BASE + 300
/*
 * offsets starting at 400 reserved for status-only - no CsMsgPut calls with
 * those values.
 */
#define __CS_RESERVED_FOR_CS_DEFS_H     CS_MSG_BASE + 400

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

{ GEN_MSG(CS_ARCS_INIT_COMPLETE,
         CS_STATUS_SUCCESS,
         CS_MSG_DEST_LOG,
         "ARCS initialization is complete for task $1.") },

{ GEN_MSG(CS_ARCS_PROC_COMPLETE,
        CS_STATUS_SUCCESS,
        CS_MSG_DEST_LOG,
        "ARCS processing has completed for task $1.\n") },

{ GEN_MSG(CS_MEMORY_STAT,
        CS_STATUS_SUCCESS,
        CS_MSG_DEST_LOG,
        "Memory Allocation not Released Length: $1, File: $2, \
Line: $3.") },

{ GEN_MSG(CS_TEXT_NOT_FOUND,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Language dependent text entry <$1> was not found") },

{ GEN_MSG(CS_INIT_DUPE_CALL,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Duplicate call to Common Services Initialization.") },

{ GEN_MSG(CS_FAILED_MEMORY_ALLOCATION,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Failed to allocate memory for config. data structure.") },

{ GEN_MSG(CS_NO_MH_SHMEM,
          CS_STATUS_FATAL,
          CS_MSG_DEST_LOG,
          "Message Handler shared memory has not been allocated.") },

{ GEN_MSG( CS_REASON_MH_OPEN_FAILED,
        CS_STATUS_FATAL,
        CS_MSG_DEST_LOG,
        "Open of STDMHIN/OUT failed.") },

{ GEN_MSG( CS_REASON_NULL_POINTER ,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Error. Null pointer received.") },

{ GEN_MSG( CS_ARCS_MSG_NOT_FOUND ,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Message ID $1 not found in message table.") },

{ GEN_MSG(CS_MSGERR_INSERT_OMITTED,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "$1: Message <$2> was issued, but no value was specified \
for insert number <$3>..") },

{ GEN_MSG(CS_MSGERR_INSERT_SYNTAX_ERROR,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "$1: Message <$2> was issued, but contained the \
invalid insert indicator <$3>.") },

{ GEN_MSG(CS_MSGERR_MESSAGE_TOO_LONG,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "$1: Message <$2> was issued, but its expanded \
length exceeded the <$3> character limit..") },

{ GEN_MSG(CS_MSGERR_INSERT_NOT_USED,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "$1: Message <$2> was issued, but insert number <$3> was \
not used. The value of the unused insert was <$4>.") },
    
{ GEN_MSG(CS_CONFIG_NO_GETFIRST,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Configuration GETNEXT requested before GETFIRST.") },

{ GEN_MSG(CS_CONFIG_OPEN_ERR,
        CS_STATUS_FATAL,
        CS_MSG_DEST_LOG,
        "Unable to open ARCS configuration file $1.") },

{ GEN_MSG(CS_CONFIG_IO_PARM_MISSING,
        CS_STATUS_FATAL,
        CS_MSG_DEST_LOG,
        "Missing parameters in IO configuration record.") },

{ GEN_MSG(CS_CONFIG_DEBUG_PARM_MISSING,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Paramater missing on DEBUG configuration record.") },

{ GEN_MSG(CS_CONFIG_DEBUG_COMPONENT,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "$1 is an invalid component ID on DEBUG configuration record.") },

{ GEN_MSG(CS_CONFIG_DEBUG_TYPE,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "$1 is an invalid DEBUG type.") },

{ GEN_MSG(CS_CONFIG_DID_NOT_FIND_KEYWORD,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Did not find required keyword $1.") },

{ GEN_MSG(CS_SYSCALL_ENOENT,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "External command name $1 not found.") },
        
{ GEN_MSG(CS_SYSCALL_ENOMEM,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Not enough memory to run external command $1.") },

{ GEN_MSG(CS_SYSCALL_E2BIG,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Arg. list for external command $1 is to long.") },

{ GEN_MSG(CS_SYSCALL_ENOEXEC,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Command $1 has a EXEC format error $2.") },

{ GEN_MSG(CS_SYSCALL_LAT_ABORT,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Lat $1 returned an error code $2.") },

{ GEN_MSG(CS_SYSCALL_UNKNOWN,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Unknown error running external command $1, Error Code: $2.") },

{ GEN_MSG(CS_SYSCALL_CMDERR,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Error while executing external command $1, Error Code: $2.") },

{ GEN_MSG(CS_IOERR_INVALID_ARCS_NUM,
          CS_STATUS_ERROR,
          CS_MSG_DEST_LOG,
          "$1 is an invalid ARCS file number.") },

{ GEN_MSG(CS_IOERR_CLOSE,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Unable to close ARCS file $1.") },

{ GEN_MSG(CS_IOERR_WRITE,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Error writing to ARCS file $1, Error: $2.") },

{ GEN_MSG(CS_IOERR_INVALID_OPENMODE,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Invalid Open Mode for file $1.") },

{ GEN_MSG(CS_IOERR_INVALID_FILETYPE,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "$1 is an invalid file type in an ARCS configuration record.") },

{ GEN_MSG(CS_IOERR_IOCONTROL_ALLOC,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Unable to allocate memory for an IO Control Block.") },

{ GEN_MSG(CS_IOERR_SEEK_FAILURE,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "SEEK failure on ARCS file $1.") },

{ GEN_MSG(CS_IOERR_FILE_OPENED,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Attempt to open ARCS file $1 when it is currently opened.") },

{ GEN_MSG(CS_IOERR_EOF,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Unexpected EOF on ARCS file $1.") },

{ GEN_MSG(CS_IOERR_IOERR,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "IO Error on ARCS file $1.") },

{ GEN_MSG(CS_IOERR_ARCSFILE_ALLOC,
        CS_STATUS_FATAL,
        CS_MSG_DEST_LOG,
        "Unable to allocate ARCS file table.") },

{ GEN_MSG(CS_IOERR_GETPOS,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "GETPOS error on ARCS File $1, Error: $2.") },

{ GEN_MSG(CS_IOERR_SETPOS,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "SETPOS error on ARCS File $1, Error: $2.") },

{ GEN_MSG(CS_IOERR_GETS,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Unable to do GETS on file $1.") },

{ GEN_MSG(CS_IOERR_ALLOC_FILENAME,
        CS_STATUS_FATAL,
        CS_MSG_DEST_LOG,
        "Unable to allocate ARCS file name table.") },

{ GEN_MSG(CS_IOERR_OPEN_FAILURE,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Open of file $1 failed.") },

{ GEN_MSG( CS_IOERR_OPEN_WITH_RETRY_FAILED,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "An open with retries has failed to open a connection." ) },

{ GEN_MSG(CS_IOERR_ACCESS_TYPE,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "$1 attempted when $2 is open for $3.") },

{ GEN_MSG(CS_IOERR_SIZE_FAILURE,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "SIZE failure on ARCS file $1.") },

{ GEN_MSG(CS_IOERR_FLUSH_FAILURE,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "FLUSH failure on ARCS file $1.") },


{ GEN_MSG( CS_M_TOKEN_EXCESS_TOKENS,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "More tokens were found then expected by the program.") },

{ GEN_MSG( CS_M_TOKEN_KEYWORD_NOT_FOUND,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Configuration keyword not found.") },

{ GEN_MSG( CS_M_TOKEN_REQ_VALUE_MISSING,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "A configuration token that is required is missing.") },

{ GEN_MSG( CS_M_TOKEN_ILLEGAL_TOKEN,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "An illegal token value has been detected.") },

{ GEN_MSG( CS_M_TOKEN_ILLEGAL_ZERO_VALUE,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "The config. token has a zero numeric value which is illegal.") },

{ GEN_MSG( CS_M_TOKEN_BELOW_BOUNDS_MOD,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "The config token value is below the lower bound and \
has been adjusted.") },

{ GEN_MSG( CS_M_TOKEN_ABOVE_BOUNDS_MOD,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "The config token value is above the upper bound and \
has been adjusted.") },

{ GEN_MSG( CS_M_TOKEN_UNREC_BOOLEAN_VALUE,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "An unrecognized token BOOLEAN value has been found.") },

{ GEN_MSG( CS_M_TOKEN_TOO_LONG_TRUNCATED,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "The config token string is too long and has been truncated.") },

{ GEN_MSG( CS_M_TOKEN_CONFIG_FILE_ERROR,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "An error has been returned from rCsConfigFindKey when reading \
the configuration file.") },

{ GEN_MSG( CS_REASON_ABORT,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "An operation was aborted.") },

{ GEN_MSG( CS_REASON_CONNECTFAIL,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "The connection to a network object timed out or failed.") },

{ GEN_MSG( CS_REASON_INVALID_ITEM_SIZE,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "An incorrect item size was specified.") },

{ GEN_MSG( CS_REASON_INVALID_LOGIN,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "The access control information was found to be invalid at the remote \
node.") },

{ GEN_MSG( CS_REASON_LINKABORT,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "The network partner task aborted the logical link.") },

{ GEN_MSG( CS_REASON_LINKDISCONNECT,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "The network partner task disconnected the logical link.") },

{ GEN_MSG( CS_REASON_LINKEXIT,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "The network partner task exited.") },

{ GEN_MSG( CS_REASON_UNKNOWN_TRANSPORT_TYPE,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Unknown networking transport type.") },

{ GEN_MSG( CS_REASON_TIME_SERVICES_UNINI,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Error. Time Services call before Time Services initialized.") },

{ GEN_MSG( CS_REASON_SYSTEM_SERVICE_ERROR,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Error. System Service call failed.") },

{ GEN_MSG( CS_REASON_SET_SYSTEM_CLOCK_ERR,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Error. Failed to set system clock.") },

{ GEN_MSG( CS_REASON_FAILED_TIME_SERV_INIT,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Error. Failed to initialize CS Time Services.") },

{ GEN_MSG( CS_REASON_UNKNOWN_ERROR_CODE ,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "($1) <== Unknown system dependent error status code .") },

{ GEN_MSG( CS_REASON_DLSTTZ_SET_ERROR,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Error: Failed to set DLSTTz shared memory ") },
{ GEN_MSG( CS_REASON_LOCK_ERROR,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Lock ($1) error for ($2).") },
/* $1 - Dequeue or Enqueue                      */
/* $2 - Action the lock was for                 */

{ GEN_MSG( CS_REASON_FAILED_EVENT_GET,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Failed to get event for ($1).") },

{ GEN_MSG( CS_REASON_LOCK_FAIL,
        CS_STATUS_ERROR,
        CS_MSG_DEST_LOG,
        "Lock failure code (%s)==>%lx.") },


#endif
 
