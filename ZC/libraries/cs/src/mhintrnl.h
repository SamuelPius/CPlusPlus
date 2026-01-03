#ifndef _MHINTRNL_H_DEFINED
#define _MHINTRNL_H_DEFINED

#if !defined(_CSINTRNL_H_DEFINED)
#include "csintrnl.h"
#endif

#include <time.h>

#include "mh_msgs.h"
#include "mhnotify.h"
#include "csqueue.h"

#define MH_SM_NAME          "MH_SHARED_MEM"
#define MH_TFM_TASK_NAME    "TFM"
#define MH_TFM_CHECKPOINT_OUT_FILESPEC "CPF"
#define MH_AM_TASK_NAME    "AM"

#define MH_PUTQUE_FIFO  0
#define MH_PUTQUE_LIFO  1

typedef UCHAR PRIORITY; /* message priorities are 0 - 255 */

typedef enum  {                         /* entry types [Note: FIRST/LAST */
    FIRST_ENTRY_TYPE    = 1,            /* _ENTRY_TYPES are for looping. */
    DIST_LIST_FIRST     = FIRST_ENTRY_TYPE,     /* distribution list */
    DIST_LIST_REF,                      /* reference to another dist. list */
    DIST_ROUTE,                         /* route */
    DIST_DEF_ROUTE,                     /* default route */        
    DIST_TASK,                          /* task */
    LAST_ENTRY_TYPE
} ENTRY_TYPE ;

typedef struct {
    UWORD        uwMsgSize   PACKED ;   /* message data length */  
    DESTID       DestId  PACKED ;       /* dest id */
    DESTID       SrcId  PACKED ;        /* source id */
    ULONGWORD    ulSequence  PACKED ;   /* sequence */
    PRIORITY     Priority  PACKED ;     /* priority */
#define TFM_PRIORITY    1
    CS_TIME_T    TimeStamp  PACKED ;    /* message time stamp */
    UCHAR        ucTFMType  PACKED ;    /* TFM function */
#define MH_MSG_TRAILER_PRESENT 0x80     /* set if message trailer present */
#define TFM_TYPE_MASK       0x7f        /* max to isolate TFM type */
#define TFM_TYPE(x)  ((UCHAR)((x)&TFM_TYPE_MASK))
/* flags */
} MH_STATUS ;

typedef struct mhdr {
    OFFSET  oFromSmBaseToNext  PACKED ;         /* Linkage info */
    union {                             /* Data described as one of: */
        struct {
            COUNT       DestCount  PACKED ;     /* destination count */    
            MH_STATUS   MsgDataHdr  PACKED ;    /*   message data header and */
            UCHAR       ucMsgData[1]  PACKED ;  /*      the message data */
        } FirstBlk ;                    /*      (i.e. the 1st block); OR */
        UCHAR    ucMsgData[1]  PACKED ;         /*   just the data (blocks 2-N). */
    } DataDesc ;
} MSGBLK_HDR ;

#define TNBSIZE         ((sizeof(DESTID) + (sizeof(COUNT) * 2) +  \
                        sizeof(MH_NOTIFY_INFO) +  \
                        (sizeof(CHAR) * MH_SIZE_DEST_NAME))  +  \
                        sizeof (UWORD))
typedef struct {                        /* notification queue header */
    DESTID           DestId  PACKED ;           /* dest id for this not. queue */
    COUNT            PriorityCount  PACKED ;    /* number of priorities */
    COUNT            MsgsPending  PACKED ;      /* messages pending */
    MH_NOTIFY_INFO   MhNtfcnInfo  PACKED ;      /* notification event info */
    CHAR             sDestName[MH_SIZE_DEST_NAME]  PACKED ; /* destination name */
    UWORD            uwStatus  PACKED ;         /* task status */
#ifdef QUEUE_ADDRESS_MODULUS            /* if queue alignment required */
    CHAR             cFiller[QUEUE_ADDRESS_MODULUS -
                           (TNBSIZE % QUEUE_ADDRESS_MODULUS)]  PACKED ;
#endif
} TASK_NTFCN_BLOCK ;

typedef struct {                        /* notification queue */
    QUEUE        qFreeQueue  PACKED ;           /* free queue */
    QUEUE        qPendingQueue  PACKED ;        /* pending queue */            
} TASK_PRIORITY_Q ;

#define TNQSIZE         (sizeof(QUEUE) + sizeof(OFFSET))
typedef struct {
    QUEUE        qLinkage  PACKED ;             /* queue linkage */
    OFFSET       oMessage  PACKED ;          /* shared memory message loc'n */
#ifdef QUEUE_ADDRESS_MODULUS
    CHAR         cFiller[QUEUE_ADDRESS_MODULUS -
                        (TNQSIZE % QUEUE_ADDRESS_MODULUS)]  PACKED ;
#endif
} TASK_NTFCN_Q ;

#define SMMAPSIZE (sizeof(QUEUE)+((sizeof(OFFSET))*3)+sizeof (DESTID)+ \
    (sizeof (UWORD))+(sizeof (CS_MH_SM_DATA)))

typedef struct  {                       /* shared memory map */
    QUEUE           qFreeBufPool  PACKED ;      /* free buffer pool list head */
    OFFSET          oDistIndex PACKED ;         /* offset to dist index */
    OFFSET          oFirstDist  PACKED ;        /* offset to first dist list */
    OFFSET          oFirstTNB  PACKED ;         /* offset to notify queue */
    DESTID          MhTfmDestId PACKED ;        /* destination id of local TFM */
    UWORD           uwNumDistLists PACKED ;     /* # of distribution lists */
    CS_MH_SM_DATA   CsMhImpureData  PACKED ;    /* CS/MH impure data */
/*
 * do NOT add new fields here - add them in CS_TYPES.H to CS_MH_SM_DATA.
 */
#ifdef QUEUE_ADDRESS_MODULUS
    char        cFiller[QUEUE_ADDRESS_MODULUS-
                       (SMMAPSIZE % QUEUE_ADDRESS_MODULUS)]  PACKED ;
#endif
} MH_SM_MAP ;

typedef struct {                        /* dist list */
    UWORD        LenNext  PACKED ;              /* length to next */
    UWORD        LenPrev  PACKED ;              /* length to previous dist list */
    OFFSET       oRefDist  PACKED ;             /* offset to reference dist */
    DESTID       DestIdLow  PACKED ;            /* low dest id */
    DESTID       DestIdHigh  PACKED ;           /* high dest id */
    ENTRY_TYPE   etType  PACKED ;               /* type for DIST_LIST entry */
    COUNT        NtfcnQIndexes  PACKED ;        /* notify queue index count */
    DESTID       TFMDestId PACKED ;         /* Dest ID of associated TFM */
    CHAR         sDestName[MH_SIZE_DEST_NAME]  PACKED ; /* character dest name */
} DIST_LIST ;

typedef struct {
    UCHAR       *pucMsg  PACKED ;               /* users message buffer address */
    UWORD       uwBfrLen  PACKED ;              /* length of user buffer (bytes) */
    UWORD       *puwMsgLen  PACKED ;            /* actual length of message */
} MH_USER ;

typedef struct {
    RETCODE          rLastReadStatus  PACKED ;  /* RETCODE of last read */   
    MH_STATUS        CurrentStatus  PACKED ;    /* current MH status */
    MH_STATUS        DefaultStatus  PACKED ;    /* default MH status */
    MH_SM_MAP       *pMhSharedMem  PACKED ;     /* address of SM for MH */
    UWORD            uwMhSmSize  PACKED ;       /* size of SM for MH */
    UWORD            uwNtfcnEvent  PACKED ;     /* event number for MH notify */
    DIST_LIST       *pMhTaskDistList  PACKED ;  /* addr. of info re: this task */
    FLAG             MhAstReadFlag  PACKED ;    /* tells if AST is to do read */
    UCHAR            ucMsgPending  PACKED ;     /* tells if AST has read msg. */
    MH_USER          MhUser  PACKED ;           /* user info used for AST reads */
    FLAG             RawDataMode  PACKED ;      /* header in user buffer */
    FLAG             FlagBlock  PACKED ;        /* blocking */
    COUNT            PriorityFilter  PACKED ;   /* recv msgs with priority > filter */
    FLAG             NonGuarFlow PACKED ;   /* allow flow control on nonguar msgs*/
    TF_POSITION      MsgPosition PACKED ;   /* message position in TF */
    ULONGWORD        ulFence PACKED ;       /* TF fence seq # */
    DESTID          *pFailDest PACKED ;     /* -> failed destid list */
    UWORD            uwMaxFailDest PACKED ; /* max number we can store */
    UWORD            uwNumFailDest PACKED ; /* # of entries in list */
} MHIO_IMPURE_DATA ;


#define POINTER_TO_SM ((MH_SM_MAP *)(pCsCvt->pvMhSharedMemory))
#define DESTID_TO_PSHMEM(_did) POINTER_TO_SM


/*************************************************************************
 * get a message buffer from the free pool (LIFO)
 *************************************************************************
 */
#define MH_ALLOC_MSG_BLK(_pmb,_pSm) \
        Q_REMOVE_FIFO_HEAD(&_pSm->qFreeBufPool, &_pmb) 

/*************************************************************************
 * return a message buffer to the free pool (LIFO)
 *************************************************************************
 */
#define MH_FREE_MSG_BLK(_pmb,_pSm) \
        Q_INSERT_FIFO_HEAD(&_pSm->qFreeBufPool, _pmb) ;

/*************************************************************************
 * get a dist list for a dest id
 *************************************************************************
 */
#define MH_DEST_LIST( _d, _pdl) \
        rMhGetDestList( (DESTID)_d, (DIST_LIST **)&_pdl)

/*************************************************************************
 * get dist list for task
 *************************************************************************
 */
#define MH_TASK_DIST(_pida, _pdl) \
        rMhGetDist(_pida, sCsGetTaskId(), (DIST_LIST **)&_pdl)

/*************************************************************************
 * get a task notification block
 *************************************************************************
 */
#define MH_GET_TNB( _pdl, _idx, _ptnb) \
        rMhGetTaskNb((DIST_LIST *)_pdl, (INDEX)(_idx), \
                        (TASK_NTFCN_BLOCK **)&_ptnb)

/*************************************************************************
 * get queue info
 *************************************************************************
 */
#define MH_GET_QUEUE(_ptnb, _prty, _pqinf) \
        rMhGetQueuedInfo((TASK_NTFCN_BLOCK *)_ptnb, (COUNT)_prty, \
                (OFFSET *)_pqinf) 
        
/*************************************************************************
 * fifo put queue info
 *************************************************************************
 */
#define MH_PUT_QUEUE(_ptnb, _prty, _qinf) \
        rMhPutQueuedInfo((TASK_NTFCN_BLOCK *)_ptnb, (COUNT)_prty, \
                (OFFSET )_qinf, MH_PUTQUE_FIFO) 

/*
 *  Message Handler shared memory address <--> offset conversions
 */
#define MH_SM_ADDRESS(_osm, _psmb)  (void *)((P_SHMEM)(_psmb) + (_osm))
#define MH_SM_OFFSET(_psm, _psmb)  \
        (OFFSET)((P_SHMEM)(_psm) - (P_SHMEM)(_psmb))

/*
 *  Free all shared memory blocks comprising a message
 */
#define MH_FREE_MSG(_ost, _psmb)  {  \
        MSGBLK_HDR *_psm ;  \
        OFFSET      _osm = (_ost) ;  \
        do  {  \
            SHMEM_PTR(_psm) = (MSGBLK_HDR *) MH_SM_ADDRESS(_osm, (_psmb)) ;  \
            _osm = _psm->oFromSmBaseToNext ;  \
            MH_FREE_MSG_BLK(_psm,_psmb) ;  \
        } while (_osm) ;  }

/*
 *  General usage macros
 */
#define MH_STORAGE_AMT(_loc)  \
            (MH_MAX_MSG_BLOCK_SIZE -  \
             ((CHAR *)&(_loc)->DataDesc - (CHAR *)(_loc)))

/*
 *  Conditional return macros.
 */
#define RETURN_IF_REASON(_rc, _rsn, _rsts)  \
            if ( REASON((_rc)) == (_rsn) )  {  \
                return (RETURN_CODE((_rsts), (_rsn))) ;  }

#define RETURN_IF_REASON_NOT(_rc, _rsn, _rsts)  \
            if ( REASON((_rc)) != (_rsn) )  {  \
                return (RETURN_CODE((_rsts), (_rsn))) ;  }

#define IF_ERROR_LOG_AND_RETURN(_err) \
    if(STATUS(rStatus=_err)!=CS_STATUS_SUCCESS){ \
        rCsMsgPut(\
            MH_RETURN_ERROR,\
            "%d %s %d %d",\
            __LINE__,\
            __FILE__,\
            STATUS(rStatus), \
            REASON(rStatus) ) ;\
        return(rStatus) ;\
    }

#define IF_ERROR_LOG_AND_EXIT(_err) \
    if(STATUS(rStatus=_err)!=CS_STATUS_SUCCESS){ \
        rCsMsgPut(\
            MH_RETURN_ERROR,\
            "%d %s %d %d",\
            __LINE__,\
            __FILE__,\
            STATUS(rStatus), \
            REASON(rStatus) ) ;\
        exit(rStatus) ;\
    }

/*************************************************************************
 * MH internal functions
 *************************************************************************
 */
RETCODE
rMhApplInit(
    MHIO_IMPURE_DATA    *pMhGlobal
) ;

RETCODE rMhGetDestList( DESTID, DIST_LIST **) ;
RETCODE rMhGetDestListN( DESTID, DIST_LIST **) ;
RETCODE rMhGetDist(MHIO_IMPURE_DATA *, CHAR *, DIST_LIST **) ;
RETCODE rMhGetDistInternal(MHIO_IMPURE_DATA *, CHAR *, DIST_LIST **) ;

RETCODE rMhGetMsg(
    MHIO_IMPURE_DATA    *pMhGlobal
) ;

RETCODE rMhGetQueuedInfo(TASK_NTFCN_BLOCK *, 
                                                COUNT, OFFSET *) ;
RETCODE rMhGetTaskNb(DIST_LIST *, 
                                INDEX, TASK_NTFCN_BLOCK **) ;
RETCODE rMhInit(void) ;

RETCODE rMhPutQueuedInfo(TASK_NTFCN_BLOCK *, COUNT, OFFSET, UWORD) ;

RETCODE
rMhReceive(
    MHIO_IMPURE_DATA    *pMhGlobal,
    UWORD               uwBfrLen,
    UCHAR               *pucMsg,
    UWORD               *puwMsgLen
) ;

RETCODE
rMhSend(
    IO_CONTROL          *pIoControl,
    MH_STATUS           *pMhSts,
    UCHAR               *pucMsg
) ;

RETCODE
rMhSendMsg(
    IO_CONTROL          *pIoControl,
    MH_STATUS           *pMhSts,
    UCHAR               *pucMsg
) ;

BOOLEAN 
bMhSameNode(
    DESTID              DestId
) ;   /* TRUE if DestId is on this node */

ULONGWORD ulMhNumFreeBuffers(void) ;
void vMhTaskStatus(void) ;
extern FILE *GpMhMonitor ;
extern DESTID GMyDestId ;
extern TASK_NTFCN_BLOCK *GpMyTNB ;
char *sMhMonitorTime(void) ;
char *sMhMonitorMsgHdr(MH_STATUS *) ;
void vMhReceiveQueueEmpty(void) ;

#if defined(MH_SM_LOCK)
RETCODE rMhLockMhSharedMemory(void) ;
RETCODE rMhUnlockMhSharedMemory(void) ;
RETCODE rMhSharedMemoryLockOpen(void) ;
#endif

#endif /* _MHINTERNAL_H_DEFINED */
