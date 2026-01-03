/* MHTFMINT.H - TFM internal definitions. */

#ifndef MHTFMINT
#define MHTFMINT

#define MH_TFM_ALARM "TFMALARM" /* file spec to receive tfm alarms */

/* Device to write to when requesting the creation of an archive. */
#define MH_TFM_ARCHIVE_CREATE "AM_CREATE_ARCHIVE"

#define TFM_TRANS_FILE_NEAR_OVERFLOW      102
#define TFM_TRANS_FILE_OVERFLOW           103
#define TFM_TFM_ABNORMAL_TERMINATION      104
#define TFM_TRANS_FILE_RETRANSMIT_REQUEST 105  /* who knows?*/

typedef struct {
    time_t Start PACKED ;
    time_t Stop  PACKED ;
} TIME_RANGE ;

/*
 *  Reliable Link Status structure.
 *  This is used to describe the state of a reliable link
 *  (specified by Id) within the TFM.
 *
 *  For X = Tail, Ack and Fence, the state variables ulX, ulXGoal and lXLoc
 *  portray the following conditions:
 *
 *  VARIABLES       STATE OF X
 *  ulX    ulXGoal
 *  ==0    ==0      Inactive and just initialized if X=Fence.
 *  ==0    >0       Searching for next ulX with lXLoc at 
 *                  message with unknown RLink Id.
 *  >0     ==0      No search.  Retransmitting if X=Tail.
 *  >0     >0       Searching for next ulX with lXLoc at
 *                  message with known RLink Id.
 *
 */
#define MHTFM_FILE_FORMAT 2

typedef struct {
    CS_LINK_ID  Id PACKED ;             /* reliable link id */
    ULONGWORD   ulState PACKED ;        /* next expected squence number */
    LONGWORD    lStateLoc PACKED ;      /* file location */
    TF_POSITION UpTFPosition PACKED ;   /* upstream TFM position */
    ULONGWORD   ulFence PACKED ;        /* for overflow condition detect */
    LONGWORD    lFenceLoc PACKED ;      /* file location */
    ULONGWORD   ulFenceGoal PACKED ;    /* fence goal */
    TIME_RANGE  TimeRange PACKED ;      /* newest and oldest timestamps */
    UWORD       uwActiveScans PACKED ;  /* # of active scans for this RLink */
/* although not defined here, the date index follows. */
} MH_RLINK_STATUS ;

typedef struct {
    UWORD       uwFileFormat PACKED ;   /* format of current TF/CPF */
    UWORD       uwNumberOfDays PACKED ; /* configured days of data in TF */
    LONGWORD    lTFHead PACKED ;        /* next write position in TF */
    LONGWORD    lTFTail PACKED ;        /* position of oldest msg. in TF */
    LONGWORD    lFence PACKED ;         /* file position to trigger checkpoint */
    ULONGWORD   ulSequence PACKED ;     /* checkpoint (file) sequence number */
    UWORD wNRLinks PACKED ;             /* number of RLinks in use */
    UWORD wNRLinksMax PACKED ;          /* number of RLinks allocated */
    UWORD wIndexOfMinimumRLinkFenceLoc PACKED ; /* lowest fence RLink index */
    MH_RLINK_STATUS RLinkStatuses[1] PACKED ;   /* RLinks */
} MH_CP_BUFFER; /* current format */

/* 
 * Structure tying an RLink id to a state value.
 */
typedef struct {
    CS_LINK_ID Id PACKED ;
    ULONGWORD State PACKED ;
} MH_RLINK_STATE;

/*
 *  Enumerated TFM operation codes.
 */
typedef enum {
    MHTFM_ILLEGAL_OPERATION,
    MHTFM_RETRIEVE_ARCHIVE,
    MHTFM_SHUT_DOWN,
    MHTFM_SUSPEND_TFM,
    MHTFM_CANCEL_REQUEST ,
    MHTFM_RETRANSMIT_ALL,
    MHTFM_TF_STATE_OUT,
    MHTFM_BUMP_ALL,
    MHTFM_BUMP_FENCES_TO_ACKS
} MHTFM_OPERATION ;


/* To avoid the dread "magic numbers" this enum allocates timer id's
   for both the TFM and AM. */
typedef enum {
    MHTFM_START_TIMER_IDS,
    MHTFM_BREAK_TIMER_ID,
    MHTFM_CP_TIMER_ID,
    MHAM_REQUEST_TIMER_ID
} MHTFM_TIMER_ID ;

        
/* 
 *  Start of Transaction File Manager operand structures, 
 *  for above operation codes.
 */
typedef struct {         /* For RETRIEVE */
    CS_LINK_ID Id PACKED ;       /* RLink to retrieve data for. */
    TIME_RANGE TimeRange PACKED ; /* Start,Stop times to retrieve data for */
    PRIORITY RetrievalPriority PACKED ; /* Priority to send retrievals at */
    DESTID GSource PACKED ;  /* The original source of the archive request */
} MHTFM_RETRIEVE_OPERAND ;

typedef struct {         /* For BUMP */
    BOOLEAN bToAck PACKED ;      /* TRUE if bumping fence to CPF's Ack. */
    char sCheckPointFileName[256] PACKED ;
} MHTFM_BUMP_OPERAND;

typedef struct {         /* For CPOut */
    char sCheckPointFileName[256] PACKED ;
} MHTFM_CPOUT_OPERAND;
/* 
 * End of Transaction File Manager operand structures, 
 * for above operation codes.
 */

/*
 *  Structure to invoke an archive manager operation.
 */
typedef struct {
    MHTFM_OPERATION Operation PACKED ;
    union {
        MHTFM_RETRIEVE_OPERAND Retrieve PACKED ;
        MHTFM_BUMP_OPERAND Bump PACKED ;
        MHTFM_BUMP_OPERAND CPOut PACKED ;
    } Operand;
} MHTFM_INVOCATION ;

typedef struct {
    MHTFM_RETRIEVE_OPERAND Operand PACKED ;
    MH_RLINK_STATUS Stat PACKED ;
} MHTFM_DA_TX;

/*
 *  Define the DA_AM_DATA structure to be used to process Archive Mgr.
 *  Retrieved messages.
 */

typedef struct {

    MH_STATUS   MsgHeader  PACKED ;                     /* Raw Message Header */
    UWORD       uwTxId  PACKED ;                /* Transaction Message Id */
    CHAR        cMsgBuffer[MH_MAX_MSG_SIZE]  PACKED ;   /* Buffer for message */

} DA_AM_DATA ;


#define END_OF_TRANSACTION_FILE 0x8000

#define ARCHIVE_CHECKPOINT_FILESPEC "ACPF"  /* filespec of cpf on archive */

#define ANSI_VOLUME_LABEL_SIZE 6+1      /* Null terminated tape volume label */

#define MHAM_BASE 1400
/*
 *  Enumerated Archive Manager operation codes.
 */
typedef enum {
    _MHAM_IPC_MIN,
    _MHAM_ILLEGAL_OPERATION,
    _MHAM_RETRIEVE_ARCHIVE,
    _MHAM_RETRIEVAL_COMPLETE,
    _MHAM_SHUT_DOWN,
    _MHAM_CREATE_ARCHIVE ,
    _MHAM_CANCEL_REQUEST ,
    _MHAM_TAPE_MOUNTED ,
    _MHAM_CREATION_COMPLETE ,
    _MHAM_CREATION_FAILURE ,
    _MHAM_TFM_SUSPENDED ,
    _MHAM_ARCHIVE_TIMER ,
    _MHAM_OPERATOR_CANCEL_REQUEST ,
    _MHAM_OPERATOR_CANCEL,
    _MHAM_OPERATOR_CANNOT_LOCATE_TAPE ,
    _MHAM_ARCHIVE_REQUEST_INACTIVE,
    _MHAM_REQUEST_CANCEL_DENIED,
    _MHAM_REQUEST_CANCELLED,
    _MHAM_ARCHIVE_REQUEST_ACTIVE,
    _MHAM_TFM_REQUEST_ARCHIVE_CREATION,
    _MHAM_TFM_RETRIEVAL_IMPOSSIBLE,
    _MHAM_TFM_RETRIEVAL_FAILURE,
    _MHAM_RETRIEVAL_IMPOSSIBLE,
    _MHAM_RETRIEVAL_FAILURE,
    _MHAM_TFM_RETRIEVAL_INITIATED,
    _MHAM_RETRIEVAL_OUT_OF_RANGE,
    _MHAM_IPC_MAX
} MHAM_OPERATION ;

#define    MHAM_IPC_MIN (_MHAM_IPC_MIN+MHAM_BASE)
#define    MHAM_ILLEGAL_OPERATION (_MHAM_ILLEGAL_OPERATION+MHAM_BASE)
#define    MHAM_RETRIEVE_ARCHIVE (_MHAM_RETRIEVE_ARCHIVE+MHAM_BASE)
#define    MHAM_RETRIEVAL_COMPLETE (_MHAM_RETRIEVAL_COMPLETE+MHAM_BASE)
#define    MHAM_SHUT_DOWN (_MHAM_SHUT_DOWN+MHAM_BASE)
#define    MHAM_CREATE_ARCHIVE  (_MHAM_CREATE_ARCHIVE +MHAM_BASE)
#define    MHAM_CANCEL_REQUEST  (_MHAM_CANCEL_REQUEST +MHAM_BASE)
#define    MHAM_TAPE_MOUNTED  (_MHAM_TAPE_MOUNTED +MHAM_BASE)
#define    MHAM_CREATION_COMPLETE  (_MHAM_CREATION_COMPLETE +MHAM_BASE)
#define    MHAM_CREATION_FAILURE  (_MHAM_CREATION_FAILURE +MHAM_BASE)
#define    MHAM_TFM_SUSPENDED  (_MHAM_TFM_SUSPENDED +MHAM_BASE)
#define    MHAM_ARCHIVE_TIMER  (_MHAM_ARCHIVE_TIMER +MHAM_BASE)
#define    MHAM_OPERATOR_CANCEL_REQUEST  (_MHAM_OPERATOR_CANCEL_REQUEST +MHAM_BASE)
#define    MHAM_OPERATOR_CANCEL (_MHAM_OPERATOR_CANCEL+MHAM_BASE)
#define    MHAM_OPERATOR_CANNOT_LOCATE_TAPE  (_MHAM_OPERATOR_CANNOT_LOCATE_TAPE +MHAM_BASE)
#define    MHAM_ARCHIVE_REQUEST_INACTIVE (_MHAM_ARCHIVE_REQUEST_INACTIVE+MHAM_BASE)
#define    MHAM_REQUEST_CANCEL_DENIED (_MHAM_REQUEST_CANCEL_DENIED+MHAM_BASE)
#define    MHAM_REQUEST_CANCELLED (_MHAM_REQUEST_CANCELLED+MHAM_BASE)
#define    MHAM_ARCHIVE_REQUEST_ACTIVE (_MHAM_ARCHIVE_REQUEST_ACTIVE+MHAM_BASE)
#define    MHAM_TFM_REQUEST_ARCHIVE_CREATION (_MHAM_TFM_REQUEST_ARCHIVE_CREATION+MHAM_BASE)
#define    MHAM_TFM_RETRIEVAL_IMPOSSIBLE (_MHAM_TFM_RETRIEVAL_IMPOSSIBLE+MHAM_BASE)
#define    MHAM_TFM_RETRIEVAL_FAILURE (_MHAM_TFM_RETRIEVAL_FAILURE+MHAM_BASE)
#define    MHAM_RETRIEVAL_IMPOSSIBLE (_MHAM_RETRIEVAL_IMPOSSIBLE+MHAM_BASE)
#define    MHAM_RETRIEVAL_FAILURE (_MHAM_RETRIEVAL_FAILURE+MHAM_BASE)
#define    MHAM_TFM_RETRIEVAL_INITIATED (_MHAM_TFM_RETRIEVAL_INITIATED+MHAM_BASE)
#define    MHAM_RETRIEVAL_OUT_OF_RANGE (_MHAM_RETRIEVAL_OUT_OF_RANGE+MHAM_BASE)
#define    MHAM_IPC_MAX (_MHAM_IPC_MAX+MHAM_BASE)
        
/* 
 * Start of Archive Manager operand structures, for above operation codes.
 */
typedef struct {        /* For RETRIEVE */
    CS_LINK_ID Id PACKED ;  /* RLink to retrieve data for. */
    TIME_RANGE TimeRange PACKED ; /* Start,Stop times to retrieve data for */
    PRIORITY RetrievalPriority PACKED ;
} MHAM_RETRIEVE_OPERAND ;
/* 
 * End of Archive Manager operand structures, for above operation codes.
 */

/*
 *  Structure to invoke an archive manager operation.
 */
typedef struct {
    MHAM_OPERATION Operation PACKED ;
    union {
        MHAM_RETRIEVE_OPERAND Retrieve PACKED ;
    } Operand;
} MHAM_INVOCATION ;

/* Archive manager RLink status */
typedef struct {
    CS_LINK_ID Id PACKED ;
    TIME_RANGE TimeRange PACKED ;
} AM_RLINK_STATUS ;

/* Tape catalogue entry */
/* These are chained together via &RLink[wNRLinks] to form a catalogue. */
typedef struct {
    UCHAR VolumeLabel[ANSI_VOLUME_LABEL_SIZE] PACKED ;
    BOOLEAN bSuspectedBad PACKED ;
    BOOLEAN bKnownBad PACKED ;
    UWORD wNRLinks PACKED ;
    AM_RLINK_STATUS RLink[1] PACKED ;    
} MHAM_TAPE_DESCRIPTOR ;

/* Tape catalogue */
typedef struct {
    ULONGWORD ulSequence PACKED ;
    UWORD uwNumberOfDescriptors PACKED ;
    MHAM_TAPE_DESCRIPTOR Descriptor[1] PACKED ;
} MHAM_TAPE_CATALOGUE ;

#define     MODULO_NORMALIZE(_x,_y,_m) ( ( (_x)+(_m)-(_y) < (_y)-(_x)) ? \
                (_x)+(_m) : (_x) )
#define     MODULO_LESS_THAN(_x,_y,_m) \
                ( MODULO_NORMALIZE(_x,_y,_m) < MODULO_NORMALIZE(_y,_x,_m))
#define     MODULO_DIFFERENCE(_x,_y,_m) \
                ( MODULO_NORMALIZE(_x,_y,_m) - MODULO_NORMALIZE(_y,_x,_m))

#define     MODULO_NORMALIZE2(_x,_y,_m) ( ( (_x)>=(_y) ) ? (_x) : (_x)+(_m) )

#define CHECKPOINT_FILESPEC1  "CPF1" /* checkpoint file1 spec */
#define CHECKPOINT_FILESPEC2  "CPF2" /* checkpoint file2 spec */
#define TRANSACTION_FILESPEC  "TF" /* transaction file spec */
#define MH_TFM_CONFIG_KEY     "TFM_PARAMS"   /* TFM config. key */
#define BREAK_DELAY 1   /*  Configured delay between state transitions. */
#define ALLOWABLE_WRAP  2   /*  Configured number of seconds before TF
                                wrap  is allowable */
#define WRAP_WARNING_SIZE 3   /* Configured number of bytes left the TF 
                                between TFHEAD and the oldest RLinkFenceLoc
                                below which a warning must be issued that
                                an overwrite is imminent */
#define CP_BLOCKING_FACTOR  4   /* Configured size of TF message buffer 
                                   to be filled prior to checkpoint */
#define ARCHIVE_CREATION_POINTS 5 /* Configured number of points in the TF
                                     where an archive tape is to be created
                                     when the TFHEAD crosses. */
#define MH_TFM_SIZE_KEY     "TF_SIZE"   /* TFM size key */
#define MH_TFM_CPF_INDEX_DAYS_KEY "CPF_INDEX_DAYS" /* DateIndex length param */
#define MH_TFM_MODE_CONFIG_KEY  "MODE"      /* TFM mode, "T" or "A" for
                                           TFM or AM mode */
#define TF_SIZE 1    /* Configured size at which to create TF */
#define CPF_INDEX_DAYS 1 /* Configured #days in each DateIndex. */
#define MH_AM_CONFIG_KEY     "AM_PARAMS"   /* AM config. key */
/* no AM parameters yet */

typedef struct  {
    ULONGWORD   ulSequence PACKED ;    /* sequence number */
    TF_POSITION Position PACKED ;      /* associated position */
} DATEIDX_T ;

#define TFHEAD          GpMhTfmCheckPoint->lTFHead    
#define TFTAIL          GpMhTfmCheckPoint->lTFTail
#define NRLINKS         GpMhTfmCheckPoint->wNRLinks 
#define NRLINKS_MAX     GpMhTfmCheckPoint->wNRLinksMax
#define INDEX_DAYS      GpMhTfmCheckPoint->uwNumberOfDays
#define DAYS(_x) (_x/86400L)
#define CPSIZE_WO_CHECKSUM ( (((long)NRLINKS_MAX - 1) * sizeof(MH_RLINK_STATUS)) + \
            sizeof(MH_CP_BUFFER) + ((long)sizeof(DATEIDX_T)*INDEX_DAYS*NRLINKS_MAX) )
#define CHECKSUM        (\
                            (\
                                (ULONGWORD *) \
                                (((UCHAR *)GpMhTfmCheckPoint)+CPSIZE_WO_CHECKSUM)\
                            )[0]\
                        )
#define CPSIZE          (CPSIZE_WO_CHECKSUM+sizeof(CHECKSUM))
#define TF_FREE_SPACE  (MODULO_NORMALIZE2(\
                GpRLinkStates[\
                    GpMhTfmCheckPoint->wIndexOfMinimumRLinkFenceLoc\
                ].lFenceLoc,\
                TFHEAD,\
                GlTFSize\
            ) - TFHEAD) 

#define ARCHIVE_REGION (GulArchiveCreationPoints*TFHEAD/GlTFSize)

/*
 * These "INDEX_TO_RLINK_POINTER" macros translate an index (of
 * an RLink status array) to a pointer to one of the elements of
 * that array.  The computation is "base + index*(element size)".
 * where "element size" is the size of an MH_RLINK_STATUS plus the
 * associated date index (which is INDEX_DAYS DATEIDX_T's).
 */

typedef DESTID RLINK_INDEX ;

#define CP_RLINK_SIZE ((sizeof (MH_RLINK_STATUS))+  \
    ((sizeof (DATEIDX_T))*INDEX_DAYS))

#define RLINK_OFFSET(i) (i*CP_RLINK_SIZE)

#define RELATIVE_INDEX_TO_RLINK_POINTER(i,p) \
    ((MH_RLINK_STATUS *)(((char *)p)+RLINK_OFFSET(i)))

#define INDEX_TO_RLINK_POINTER(i) \
    RELATIVE_INDEX_TO_RLINK_POINTER(i,GpRLinkStates)

#define RLINK_POINTER_TO_INDEX(p)   \
    ((RLINK_INDEX)(((char *)p-(char *)GpRLinkStates)/CP_RLINK_SIZE))

/*
 * note the following assumes dateindex immediately follows RLink status.
 */
#define pDateIndex(_pRL)  ((DATEIDX_T *)(&(((MH_RLINK_STATUS *)_pRL)[1])))

#define NULLIFY_DATEIDX(_pRL,_i)   \
    pDateIndex(_pRL)[_i].Position = MHTFM_POSITION_UNKNOWN ;    \
    pDateIndex(_pRL)[_i].ulSequence = 0

#define DEBUG_MSG_SIZE  256

#define LOG_ERROR(_msg, _err) \
    sprintf(sDebug, \
        "%s:  Error at %d in source file %s, STATUS=%d, REASON=%d\n", \
        _msg, __LINE__, __FILE__, STATUS(_err), REASON(_err)) ; \
    CS_COMMENT(sDebug) ;


#define ASSERT(_logicalvalue) \
    if(!(_logicalvalue)){ \
        sprintf(sDebug, \
  "Assertion false at %d in source file %s\n",\
            __LINE__, __FILE__) ; \
        CS_COMMENT(sDebug) ; \
    }

#define TFM_ASSERT(_logicalvalue,_p)                    \
    if(!(_logicalvalue)){                               \
        if (_p != NULL)  {                              \
            rCsMsgPut(                                  \
                MH_TFM_FAILED_ASSERT,                   \
                "%d%s%d%d%lX%lX%lX%lX%lX%lX%lX",\
                __LINE__,                               \
                __FILE__,                               \
            _p->Id.Source,_p->Id.Destination,           \
            _p->ulState,_p->lStateLoc,                  \
            _p->ulFence,_p->lFenceLoc,_p->ulFenceGoal,  \
            _p->TimeRange.Start,_p->TimeRange.Stop      \
                );                                      \
        }                                               \
            ShowCheckPoint();                           \
        return RETURN_CODE(CS_STATUS_ERROR,MH_TFM_FAILED_ASSERT); \
    }
/*
 * this returns TRUE if a RETCODE from an rCsIoWrite function indicates an
 * MH-related error that will probably go away on a future attempt.
 */
#define MHTFM_TRANSCIENT_MH_ERROR(_rc)                  \
    (REASON(_rc) == MH_QUEUED_EMPTY_FREE_POOL ||              \
     REASON(_rc) == MH_UNABLE_ALLOC_MSG)
/* 
 * MOVE the following from MHTFMINT.P    10/12/94 PCB.
 */
extern DESTID GTfmDest;
extern MH_RLINK_STATUS GMhAmRLink;  /* The RLink to retrieve archive from */
extern MHTFM_INVOCATION GMhTfmInvocation; /* TFM invocation */
extern DESTID GSource;              /* Archive Request source task. */

extern MH_CP_BUFFER    *GpMhTfmCheckPoint ;/* checkpoint buffer */
/*
 * CAUTION: At each potential change of GpMhTfmCheckPoint, such as
 *          at any memory allocation or reallocation of the check point
 *          buffer, GpRLinkStates must be set to address the first 
 *          MH_RLINK_STATUS structure in the checkpoint structure.
 */
extern MH_RLINK_STATUS *GpRLinkStates ;    /* rlink status vector */
extern CS_FILE          GCPHandle ;         /* Checkpoint file handle */
extern CS_FILE          GCPHandle1 ;        /* First checkpoint file */
extern CS_FILE          GCPHandle2 ;        /* Second checkpoint file */
extern CS_FILE          GTFHandle ;         /* Transaction file handle */
/* At system installation the transaction file (GTFHandle) contents */
/* must be initialized to be all 0 except for the first word which */
/* must equal END_OF_TRANSACTION_FILE. */

/*
 * Start configuration parameters.
 */
extern UWORD        GuwIncrementRLinkSize ; /* Increment for CS_REALLOC */
extern LONGWORD     GlTFMAllowableWrapTime ;/* Seconds before wrap around
                                            */
extern ULONGWORD    GulWrapWarningSize ;
extern ULONGWORD    GulCheckPointBlockingFactor;
extern ULONGWORD    GulArchiveCreationPoints;

/*
 * End configuration parameters.
 */
extern UWORD         GwMhTfmTerminate ;     /* TRUE if should terminate
                                                TFM */
extern UWORD         GwMhTfmRetransmit ;    /* TRUE if retransmitting */
extern MH_STATUS    *GpMhTfmMessage ;       /* Maximum length message */
extern UCHAR        *GpMhTfmBody ;          /* Body of maximum length
                                               message */
extern MH_STATUS    *GpMhTfmRtMessage ;     /* Maximum length message 
                                                for retransmit */
extern UCHAR        *GpMhTfmRtBody ;        /* Body of maximum length
                                               message for retransmit */
extern  MH_RLINK_STATUS *GpMhTfmRLink ;     /* RLink status for message */
extern MH_RLINK_STATUS **GppMhTfmRLinkIndex ;    /* sorted RLink index */
extern  LONGWORD        GlSpaceNeeded; /* see rMhTfmWaitForTFFreeSpace*/
extern  LONGWORD        GlTFSize  ;     /* size of transaction file*/
extern  BOOLEAN         GbCPSet;         /* TRUE if checkpoint timer set */
extern  BOOLEAN         GbNeedCP;       /* TRUE if need to check point */
extern  UWORD           GuwMHWaitEvent ;/* for MH flow control */
extern  BOOLEAN         GbWrapWarn;/* Has a wrap warning been issued? */
extern  UWORD           GuwAmTry;   /* Which AM retrieval try are we on? */
extern  DESTID          GAmDestId;  /* Id for incoming AM req to TFM */
extern  CS_FILE         GTfmAlarmHandle ;
extern  CS_FILE         GTfmArchiveHandle;/* Channel to send creation requests to*/

#endif 
