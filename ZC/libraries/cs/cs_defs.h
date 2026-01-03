/* cs_defs.h - common services defines */

#if !defined(_CS_DEFS_H_DEFINED)
#define _CS_DEFS_H_DEFINED
/*
 * component ID mnemonic definitions moved to CSCOMPID.H so that everything
 * (definitions and associated table) are in one file.  the table was removed
 * from CSINIT.C and also placed in CSCOMPID.H.
 */
#include    "cscompid.h"
#include    "cstxdef.h"

#define SUCCESS                 0
#define FAIL                    !SUCCESS

#if !defined(TRUE)
#define TRUE                    (0==0)
#endif

#if !defined(FALSE)
#define FALSE                   (!TRUE)
#endif

#define NULL_CHAR               '\0'
#define CS_BEGINNING_OF_TIME    0
#define CS_SECONDS_IN_AN_HOUR   3600
#define CS_TPS                  100      /* ticks per second (CS-wise) */
#define BLANK                   ' '
#define SIZE_FILENAME           64
#define SIZE_DEBUG_BUFF         120
#define SIZE_KEYWORD            16
#define SIZE_DATE               32
#define NEW_LINE                '\n'
#define CARRIAGE_RETURN         '\r'
#define MSG_MAX_LENGTH          240 


#define STRIP_LEFT              0x01
#define STRIP_RIGHT             0x02

#define CS_FLAG_CLEAR           0
#define CS_FLAG_SET             1

#define CS_MSG_DEST_LOG         1
#define CS_MSG_DEST_DISPLAY     2
#define CS_MSG_DEST_NULLDEV     4

#define CS_TOKEN_IS_REQUIRED                    TRUE
#define CS_TOKEN_CAN_BE_DEFAULTED               (! CS_TOKEN_IS_REQUIRED)
#define CS_TOKEN_TAKE_DEFAULT                   "*"
#define CS_TOKEN_REQUIRED_VALUE                 "?"
#define CS_ZERO_TOKENS                          0
#define CS_TOKENS_MATCH                         0
#define CS_M_OPEN_WITH_RETRY_SUCCESS            0       
#define CS_M_TOKEN_SUCCESS                      0
#define CS_CONFIG_KEYWORD_ONLY_COUNT        1

#define CS_STR_EXACT_MATCH                  0
#define CS_NO_IO_PATH                       ""
#define CS_DEVICE_NOT_CONNECTED             0
#define CS_DEVICE_PATH_BUFFER_LENGTH            160

#ifdef VMS
#define CS_MAX_EVENT_NUMBER             63
#define CS_MIN_EVENT_NUMBER             32
#else
#define CS_MAX_EVENT_NUMBER             63
#define CS_MIN_EVENT_NUMBER             0
#endif
#define CS_NULLEVENT                    0xFFFF

#define SHMEM_NAME_MAX                  16

#define TRANSPORT_NAME_MAXSIZE          10      /* transport name size */
#define USERNAME_MAXSIZE                32      /* username size */
#define PASSWORD_MAXSIZE                32      /* password size */

#define DECNET_DEVICE_MAXSIZE           255     /* DECnet device name size */
#define DECNET_NODENAME_MAXSIZE         8       /* DECnet node name size */
#define DECNET_OBJECT_MAXSIZE           8       /* DECnet object name size */

#define TCP_DEVICE_MAXSIZE              256
#define TCP_HOSTNAME_MAXSIZE            256
#define TCP_PORTSTR_MAXSIZE             64

#define MH_MAX_MSG_SIZE                 8192    /* maximum message size */
#define MH_MAX_MSG_BLOCK_SIZE           64      /* message block size */
#define MH_MAX_MSGS                     10      /* maximum messages */
#define MH_DEFAULT_PRIORITIES           1       /* default priorities */
#define MH_SIZE_DEST_NAME               17      /* max size dest name */
/*
 * task status bits visible to applications.  task status is obtained with
 * an I/O control function.  tasks can also alter these bits with I/O control.
 */
#define MH_SEND_DISABLED        0x8000          /* sends disabled to task */
#define MH_TNB_MULTI_USE        0x4000          /* TNB is multi-use */
#define MH_SEND_TFM_RCV_READY   0x2000          /* send Quench to TFM */
#define MH_TAPPER_TASK          0x1000          /* I'm a tapper */
#define MH_MONITOR_MASK         0x00f0          /* all monitoring flags */
#define MH_MONITOR_QUEUE_DEPTH  0x0010          /* monitor queue depths */
#define MH_MONITOR_REOPEN       0x0020          /* reopen monitor file */
#define MH_LINKSTAT_MASK        0x0003          /* link status mask */

#ifndef max
#define max(a,b) (((a) > (b)) ? (a) : (b))
#endif

#ifndef min
#define min(a,b) (((a) < (b)) ? (a) : (b))
#endif

/*************************************************************************
 * Common Services I/O Control definitions
 *************************************************************************
 */
#define CSIOCTL_GET(_f)     (_f)                /* get function */
#define CSIOCTL_SET(_f)     ((_f)|1)            /* set function */
#define CSIOCTL_CVT_FUNC(_f)  ((_f)<<1)         /* convert to function */
#define CSIOCTL_DEC_FUNC(_f)  ((_f)>>1)         /* decode function */

/*
 * The following macro is used for the "standard" case statement for
 * CS low level control functions.
 */
#define IOCTL_CASE(_n,_t,_var,_arg) \
    case CSIOCTL_DEC_FUNC(_n):  {   \
        if (bSet)  {                \
            _var = (_t)_arg ;       \
        }                           \
        else  {                     \
            *((_t *)pvArg) = (_t)_var ; \
        }                           \
        break ;                     \
    }
                                       
#define CSIOCTL_AUXBUF         CSIOCTL_CVT_FUNC(1) /* auxillary buffer */
#define CSIOCTL_AUXBUFLEN      CSIOCTL_CVT_FUNC(2) /* auxillary buf. length */
#define CSIOCTL_CANCEL         CSIOCTL_CVT_FUNC(3) /* cancel I/O */
#define CSIOCTL_REWIND         CSIOCTL_CVT_FUNC(4) /* rewind */
#define CSIOCTL_SEEK           CSIOCTL_CVT_FUNC(5) /* seek */
#define CSIOCTL_CLEARERR       CSIOCTL_CVT_FUNC(6) /* clear err */
#define CSIOCTL_POSITION       CSIOCTL_CVT_FUNC(7) /* get/set position */
#define CSIOCTL_TIMER          CSIOCTL_CVT_FUNC(8) /* timer */
#define CSIOCTL_PRIORITY       CSIOCTL_CVT_FUNC(10) /* msg priority */
#define CSIOCTL_DEST           CSIOCTL_CVT_FUNC(11) /* dest id */
#define CSIOCTL_SOURCE         CSIOCTL_CVT_FUNC(12) /* source id */
#define CSIOCTL_SEQUENCE       CSIOCTL_CVT_FUNC(13) /* msg sequence */

#define CSIOCTL_GUARANTEED     CSIOCTL_CVT_FUNC(14) /* guaranteed delivery */

/*
 * values for ucTFMType in MH_STATUS.
 */
#if !defined(TFM_VERSION_1)
#define MHTFM_NONE              0   /* No TFM function -- normal message */
#define MHTFM_RELIABLE          1   /* Reliable transmission */
#define MHTFM_SYNC              2   /* sync request (was retransmit) */
#define MHTFM_BUMP_FENCE        3   /* Update transaction file wrap fence */
#define MHTFM_BUMP_FENCE_FWD    4   /* bump fence and forward upstream */
#define MHTFM_RECEIVE_READY     5   /* receive-ready notification */
#define MHTFM_STATE_REQUEST     6   /* Ask adjacent TFM for RLink state */
#define MHTFM_TF_IS_RESET       7   /* tell downstream TFM upstream TF reset */
#define MHTFM_DO_CHECKPOINT     8   /* request TFM to checkpoint */
#define MHTFM_QUERY_CHECKPOINT  10  /* query checkpoint information */
#define MHTFM_MESSAGE_ACCEPTED  15  /* ACK that a message was accepted */
#define MHTFM_NUM_TFMTYPES      16  /* number of TFM types */
#else
#define MHTFM_NONE              0   /* No TFM function -- normal message */
#define MHTFM_RELIABLE          1   /* Reliable transmission */
#define MHTFM_RETRANSMIT        2   /* Retransmit request */
#define MHTFM_BUMP_FENCE        3   /* Update transaction file wrap fence */
#define MHTFM_NO_RETRANSMIT     4   /* Retransmit failure signal */
#define MHTFM_RELIABLE_RESET    5   /* Force reset of link states */
#define MHTFM_STATE_REQUEST     6   /* Ask adjacent TFM for RLink state */
#define MHTFM_FENCE_VIOLATION   7   /* No retransmit from before fence */
#define MHTFM_MAXIMUM_STATE_EXCEEDED 8  /* Future state retransmission reqd */
#define MHTFM_RETRIEVE_ARCHIVE_2     9  /* Last resort disk retrieval. */
#define MHTFM_CANCEL_REQUEST_2  10  /* Cancel last resort disk retrieval. */
#define MHTFM_FENCE_REQUEST     11  /* Request fence from next TFM */
#define MHTFM_BUMP_ACK          12  /* Update transaction commit ack */
#define MHTFM_ACK_REQUEST       13  /* Request ack from next TFM */
#define MHTFM_STATE_RESPONSE    14  /* Request state from next TFM */
#define MHTFM_MESSAGE_ACCEPTED  15  /* ACK that a message was accepted */
#define MHTFM_AM_RETRIEVAL_COMPLETE     128    /* Archive retrieval complete */
#define MHTFM_AM_ILLEGAL_OPERATION      129    /* illegal Archive operation */
#endif

/*
 * these are actually NOT TFM type values.  remember that the top bit of
 * ucTFMType is now the "trailer present" flag.
 */
#define MHTFM_AM_RETRIEVAL_COMPLETE     128    /* Archive retrieval complete */
#define MHTFM_AM_ILLEGAL_OPERATION      129    /* illegal Archive operation */

#define CSIOCTL_RESET          CSIOCTL_CVT_FUNC(15) /* reset mh to defaults*/
#define CSIOCTL_MH_SHARED_MEM  CSIOCTL_CVT_FUNC(16) /* MH shared memory */
#define CSIOCTL_TIME_STAMP     CSIOCTL_CVT_FUNC(17) /* time stamp */
#define CSIOCTL_SYSTEM_IPDA    CSIOCTL_CVT_FUNC(18) /* system impure data */
#define CSIOCTL_PROCESS_IPDA   CSIOCTL_CVT_FUNC(19) /* process impure data */
#define CSIOCTL_PURGE          CSIOCTL_CVT_FUNC(20) /* purge read buffer */

#define CSIOCTL_RAW_DATA_MODE  CSIOCTL_CVT_FUNC(22) /* raw data mode */
#define CSIOCTL_SIZE           CSIOCTL_CVT_FUNC(23) /* return file size */
#define CSIOCTL_FLUSH          CSIOCTL_CVT_FUNC(24) /* flush to disk */
#define CSIOCTL_FILTER         CSIOCTL_CVT_FUNC(25) /* recv priority filter */
#define CSIOCTL_LINK_STATUS    CSIOCTL_CVT_FUNC(26) /* link status info. */
#define CSIOCTL_TASK_STATUS    CSIOCTL_CVT_FUNC(27) /* task status get/set */
#define CSIOCTL_FLOW_CONTROL   CSIOCTL_CVT_FUNC(28) /* for nonguaranteed msgs*/
#define CSIOCTL_TF_POSITION    CSIOCTL_CVT_FUNC(29) /* TF position of Msg */
#define CSIOCTL_SEND_FAIL      CSIOCTL_CVT_FUNC(30) /* (mh)send fail tracking */
#define CSIOCTL_TF_FENCE_SEQ   CSIOCTL_CVT_FUNC(31) /* TF fence seq # */
#define CSIOCTL_COMMIT_FILE    CSIOCTL_CVT_FUNC(32) /* commit file data */
/*
 * CSIOCTL_xxx above this line are dependent function definitions,
 * #defines below this line are independent function definitions.  The
 * definition of CSIOCTL_DEPENDENTS is to help add new independent definitions
 * to this file.
 */
#define CSIOCTL_DEPENDENT_FUNCTIONS 116

#define CSIOCTL_STATUS          \
    CSIOCTL_CVT_FUNC(CSIOCTL_DEPENDENT_FUNCTIONS+1) /* I/O completion status */
#define CSIOCTL_TRANSFER_COUNT  \
    CSIOCTL_CVT_FUNC(CSIOCTL_DEPENDENT_FUNCTIONS+2) /* I/O transfer count */
#define CSIOCTL_EVENT_NUMBER    \
    CSIOCTL_CVT_FUNC(CSIOCTL_DEPENDENT_FUNCTIONS+3) /* I/O event number */
#define CSIOCTL_BLOCKING        \
    CSIOCTL_CVT_FUNC(CSIOCTL_DEPENDENT_FUNCTIONS+4) /* Flag for blocking I/O */
#define CSIOCTL_TERM_BITMAP     \
    CSIOCTL_CVT_FUNC(CSIOCTL_DEPENDENT_FUNCTIONS+5) /* Read terminator table */
#define CSIOCTL_IMMEDIATE     \
    CSIOCTL_CVT_FUNC(CSIOCTL_DEPENDENT_FUNCTIONS+6) /* Immediate I/O */
#define CSIOCTL_IGNORE_WRITE_ECHO   \
    CSIOCTL_CVT_FUNC(CSIOCTL_DEPENDENT_FUNCTIONS+7) /* ignore write echo */

#define MODULE_ID typedef int ___defunct_module_id___
                                                                        
#define CS_DEF_FUNCNAME(x)  static const char sFuncName[] = x
#define __CS_FUNCNAME__     sFuncName

/*
 * NOS defines
 *************************************************************************
 */
#define CS_MAX_CONFIG           256
#define CS_MAX_CONFIG_ARGS      64      /* for NOSSYSIN.C, DIO */

/*
 * If the below memory macros change the __FILE__ to a non-static reference
 * then CSMEM.C will need to be modified as we just copy the filename pointer
 * into the memory block.
 */
/*************************************************************************
 * Allocate a block of memory via CS memory mgt.
 *************************************************************************
 */
#define CS_MALLOC(x) (pvCsMemAlloc(x, __FILE__, __LINE__))

/*************************************************************************
 * Allocate and set to nulls a block of memory via CS memory mgr.
 *************************************************************************
 */
#define CS_CALLOC(x) (pvCsClrAlloc(x, __FILE__, __LINE__))

/*************************************************************************
 * reallocate a block of memory
 *************************************************************************
 */
#define CS_REALLOC(x, y) (pvCsMemRealloc(x,y,__FILE__, __LINE__))

/*************************************************************************
 * Free a block of memory allocated by CS memory mgt.
 *************************************************************************
 */
#define CS_FREE(x) (vCsMemFree(x, __FILE__, __LINE__))

/*************************************************************************
 * function entry
 *************************************************************************
 */
#define CS_ENTER(x)                                                     \
        if(CompIdTable[CompId].uDbugEntryExit)                          \
                vCsFunctionEnter(CompId, x, __FILE__, __LINE__)

/*************************************************************************
 * function exit
 *************************************************************************
 */
#define CS_EXIT(x,y)                                                    \
        if(CompIdTable[CompId].uDbugEntryExit)                          \
                vCsFunctionExit(CompId, x, y, __LINE__)

/*************************************************************************
 * dump memory
 *************************************************************************
 */
#define CS_DUMP(a,b,c)                                                  \
        if(CompIdTable[CompId].uDbugDump)                               \
                vCsDump(CompId, a, b, c)

/*************************************************************************
 * debugging comment
 *************************************************************************
 */
#define CS_COMMENT_DO   (CompIdTable[CompId].uDbugComment)

#define CS_COMMENT(a)                               \
                if(CS_COMMENT_DO)                   \
                    vCsDebugComment(CompId,__FILE__, __LINE__, 0,"%s",a)
#define CS_COMMENT_BEGIN                            \
                if(CS_COMMENT_DO)                   \
                    vCsDebugComment(CompId,__FILE__, __LINE__, 0,
#define CS_COMMENT_END );
#define CS_MSG_BEGIN \
                vCsDebugComment( CompId,__FILE__, __LINE__,
#define CS_MSG_END );

#define CS_LPRINTF vCsLogPrintF

#define CS_CLPRINTF if (CS_COMMENT_DO)  vCsLogPrintF
/*
 * debugging section macros.  example usage:
 *
 * CS_DEBUG_BEGIN("FOO1")
 *      CS_LPRINTF("The value is %u",ucFooBar) ;
 * CS_DEBUG_END
 *
 * the value of ucFooBar will be printed when debugging variable "FOO1" is
 * TRUE.
 */

/*
 * can be used as an lvalue to control or status debugging within
 * the debug section.
 */
#define CS_DEBUG_STATE (*pCsDebugVar)
/*
 * start of named debugging section.  _id is a quoted string.
 */
typedef UCHAR DEBUGVAR_T ;

#define CS_DEBUG_BEGIN(_id)  {                      \
    static UCHAR ucRegistered = FALSE ;             \
    static DEBUGVAR_T *pCsDebugVar ;                \
    if (!ucRegistered)  {                           \
        vCsDebugRegister(_id,&pCsDebugVar) ;        \
        ucRegistered = TRUE ;                       \
    }                                               \
    if (CS_DEBUG_STATE)  {
/*
 * end of debugging section.
 */
#define CS_DEBUG_END  } }
#define CS_DEBUG_MEMSIZE_DEFAULT    4096
#define CS_DEBUG_MEM_PREFIX         "_DBGVAR_"

/*************************************************************************
 * ARCS specifc status codes | reason codes
 *************************************************************************
 */
#define CS_ERRCHK(x,y) if (!CS_SUCCESS(rc=(x))) {   \
    return(rCsLogRetcodeMsg(CompId,rc,y)) ; }

/*************************************************************************
 * STATUS - Extracts the STATUS portion of a return code.
 *************************************************************************
 */
#define STATUS(_c)          ((UWORD)(_c))

/*************************************************************************
 * REASON - Extracts the REASON portion of a return code.
 *************************************************************************
 */
#define REASON(_c)          ((UWORD)((_c)>>16))

/*************************************************************************
 * RETURN_CODE - Given a STATUS and REASON, constructs a return code.
 *************************************************************************
 */
#define RETURN_CODE(_a,_b)  (((UWORD)(_a))|(((RETCODE)(_b))<<16))

/*************************************************************************
 * ARCS valid status codes
 *************************************************************************
 */
#define CS_STATUS_SUCCESS       0               /* status value on SUCCESS */
#define CS_STATUS_WARNING       1               /* status value on WARNING */
#define CS_STATUS_ERROR         2               /* status value on ERROR */
#define CS_STATUS_SEVERE        3               /* status value on SEVERE */
#define CS_STATUS_FATAL         4               /* status value on FATAL */

#define CS_REASON_UNSPECIFIED   0               /* unspecified reason value */
#define CS_RETCODE_SUCCESS  \
        RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED)

#define CS_RETCODE_ERROR(_x) \
        RETURN_CODE(CS_STATUS_ERROR, (_x))

#define CS_MSG_BASE             2000            /* base CS reason code */
/*
 * reason codes which do not have associated message text.
 */
#define CS_MSG_REASON_OFFSET    400
#define __CSRCB(x)              ((x)+CS_MSG_BASE+CS_MSG_REASON_OFFSET)

#define CS_REASON_NONEXISTENT   __CSRCB(0)  /* entity does not exist */
#define CS_REASON_EOF           __CSRCB(1)  /* end of file */

/*************************************************************************
 * macros to test for particular status values which are commonly
 * used in return codes generated by common services routines.  given a
 * return code, they return a true/false indication of whether the STATUS
 * component of the specified return code matches the value implied by
 * the macro name.
 *************************************************************************
 */
#define CS_SUCCESS(_x)          (STATUS(_x) == CS_STATUS_SUCCESS)
#define CS_WARNING(_x)          (STATUS(_x) == CS_STATUS_WARNING)
#define CS_ERROR(_x)            (STATUS(_x) == CS_STATUS_ERROR)
#define CS_SEVERE(_x)           (STATUS(_x) == CS_STATUS_SEVERE)
#define CS_FATAL(_x)            (STATUS(_x) == CS_STATUS_FATAL)
/*
 * Portability.
 * FAR, HUGE keywords.
 * YIELD macro.
 * Exit statuses for success and failure.
 */
#if !defined(WNT)
#if !defined(HUGE)
#define HUGE
#endif

#if !defined(FAR)
#define FAR
#endif
#endif

#define YIELD

#ifdef VMS
#include    <stsdef.h>
#define EXST_SUCCESS            (STS$K_SUCCESS|STS$M_INHIB_MSG)
#define EXST_FAILURE            (STS$K_ERROR|STS$M_INHIB_MSG)
#endif

#if defined(CS_UNIX_IO) || defined(WNT)
#if !defined(WNT)
#include <stdlib.h>
#endif
#define EXST_SUCCESS EXIT_SUCCESS
#define EXST_FAILURE EXIT_FAILURE
#define CS_UNIX_SUCCESS 0
#endif

#if defined(NOS)
#undef FAR
#undef HUGE
#undef YIELD
#define FAR far
#define HUGE huge
#define YIELD vCsYield()
#define EXST_SUCCESS            \
            RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)
#define EXST_FAILURE            \
            RETURN_CODE(CS_STATUS_ERROR,CS_REASON_UNSPECIFIED)
#endif  /* defined(NOS) */

#define CS_EXST(rc) (CS_SUCCESS(rc)?EXST_SUCCESS:EXST_FAILURE)

/*************************************************************************
 * Time Services Macros
 *************************************************************************
 */
#define CS_DLST             0x01
#define CS_NOT_DLST             0x00
#define CS_DLST_MASK            0x01
#define CS_INVALID_DLST_MASK        0x02
#define CS_TZ_MASK          0xFC
#define CS_TIME_SERVICES_KEYWORD    "TIME_SERVICES"
#define CS_TOKEN_TIME_ZONE      1
#define CS_TOKEN_OBSERVE_DLST       2
/*      123456789012345678901234567890 */

/* The argument x is of type CS_TIME_T */
/* The argument y is of type time_t*      */
/* The argument z is of type time_t      */
/* The argument _DLSTTZ is of type TIME_OFFSETS  */ 

#if defined(CS_TIME_VIA_CS) || defined(NOS)
#define CS_TIME(y)  (CsGetLocalTime(y))
#else
#define CS_TIME(y)  (time(y))
#endif

#define CS_LOCAL_TIME(x) \
    ((time_t)(CS_UTC_TIME((x))+\
    (((-(CS_TIME_ZONE((x))))+CS_IS_DLST((x)))*CS_SECONDS_IN_AN_HOUR)))

#define CS_IS_DLST(x)   ( ((( (x).DLSTTz ) & CS_DLST)?1:0) )

#define CS_IS_DLST_C(_DLSTTZ)   ( ((( _DLSTTZ ) & CS_DLST)?1:0) )

#define CS_INVALID_DLST(x) \
    ( ((( (x).DLSTTz) & CS_INVALID_DLST_MASK)?1:0) )

#define CS_INVALID_DLST_C(_DLSTTZ) \
    ( ((( _DLSTTZ ) & CS_INVALID_DLST_MASK)?1:0) )

#define CS_TIME_ZONE(x) ((char)(((TIME_OFFSETS)((x).DLSTTz))>>2))

#define CS_TIME_ZONE_C(_DLSTTZ) ((char)(((TIME_OFFSETS)(_DLSTTZ))>>2))

#define CS_DLST_TZ  ((CsGetDLSTTz()))

#define CS_OBSERVE_DLST_AT_HOME ((bCsObserveDLSTAtHome()))

#define CS_UTC_TIME(x)    ((x).CalendarTime)

#define CS_SET_UTC_TIME(x,z)    (((x).CalendarTime=(z)))

#define CS_SET_DLST_TZ(x,_DLSTTZ)    (((x).DLSTTz=(_DLSTTZ)))

#define CS_LOCAL_TO_UTC( z,_DLSTTZ )\
    ((time_t)((z)+ \
    ((CS_TIME_ZONE_C((_DLSTTZ))-CS_IS_DLST_C((_DLSTTZ)))* \
    CS_SECONDS_IN_AN_HOUR)))

#define CS_GET_UTC_TIME (CsGetUTCTime())

/* 
 *  The following macros are not intended for general use. Only those functions
 *  that are manipulating CS Time Services should have any use of these macros.
 */
#define CS_SET_TZ( _c, TZ) ((TIME_OFFSETS)(((_c)&(~CS_TZ_MASK))|((TZ)<<2)))

#define CS_SET_DLST(_c,_BIS) \
    ((TIME_OFFSETS)(((_c)&(CS_TZ_MASK))|((_BIS)?CS_DLST:CS_NOT_DLST)))

#define CS_SET_INVALID_DLST(_c) ((TIME_OFFSETS)((_c)|(CS_INVALID_DLST_MASK)))

/*************************************************************************
 * message table generation
 *************************************************************************
 */
#define GEN_MSG(_msgid, _mstatus, _mattr, _mtext) \
    _msgid,     \
    _mstatus,   \
    _mattr,     \
    _mtext

/*************************************************************************
 * text table generation
 *************************************************************************
 */
#define GEN_TEXT(_txtid, _txttext) \
    _txtid, \
    _txttext

#endif
