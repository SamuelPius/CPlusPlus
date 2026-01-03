/* MHTFSRCH.H - TFM Search definitions. */

/*
 * this information is used both inside the TFM to conduct a scan, and also
 * in TFM-aware applications to construct a sync message which is subequently
 * sent to a TFM.  note that this is organized as an image of a raw message
 * which can be sent through the message handler.
 */
typedef struct  {
    MH_STATUS   Header PACKED ;         /* sync message header */
    UWORD       uwTxId PACKED ;         /* transaction ID */
    DESTID      ReqDestId PACKED ;      /* requestor DESTID */
    UWORD       uwNumRLinks PACKED ;    /* # of entries in RLScan */
    MH_RLINK_SYNC_INFO RLScan[1] PACKED ;  /* per-RLink sync info */
} RLINK_SYNC_MSG ;

#define RLINK_SYNC_MSG_SIZE_NRLINKS(_n)     \
    (((sizeof (RLINK_SYNC_MSG)-             \
    sizeof (MH_STATUS)))+                   \
    ((((int)(_n))-1)*sizeof (MH_RLINK_SYNC_INFO)))
/*
 * this macro computes the size of a sync message with valid uwNumRLinks.
 */

#define RLINK_SYNC_MSG_SIZE(_m)             \
    RLINK_SYNC_MSG_SIZE_NRLINKS((_m).uwNumRLinks)

typedef struct _tf_scan_control {
/*
 * these structures must be allocated on a QUEUE_ADDRESS_MODULUS address
 * boundary.  for most systems, it doesn't matter, but for VMS it does.  this
 * is guaranteed as long as these structures are always created using
 * [CS_][C|M]ALLOC.
 */
    QUEUE       Q ;                 /* scan queue linkage */
    TF_POSITION ScanStart ;         /* originally computed scan start point */
    TF_POSITION HeadStart ;         /* TFHEAD value at start of scan */
    TF_POSITION ScanStop ;          /* scan stop position */
    TF_POSITION BufPosition ;       /* TF position of byte in pucBuffer[0] */
    UCHAR       *pucBuffer ;        /* -> scan buffer */
    size_t      stBufferSize ;      /* allocated size of buffer */
    size_t      stBufferUsed ;      /* # of bytes used in buffer */
    size_t      stBufferIndex ;     /* current index */
    size_t      stSearchDataSize ;  /* zero if not dynamically allocated */
    size_t      stNumRLinks ;       /* # of RLinks allocated in RLSyncMsg */
    void        *pvSearchData ;     /* -> search data */
    RETCODE     (*rProcessMsg)(
        struct _tf_scan_control *,MH_STATUS *,MH_RLINK_STATUS *) ;
    RETCODE (*rUserGetRLink)(void *,int,MH_RLINK_SYNC_INFO *) ;
    time_t      RequestTime ;       /* time TFM started processing request */
    size_t      stActiveRLinks ;    /* # of active RLinks in scan */
    ULONGWORD   ulNumRetransmit ;   /* # of messages retransmitted */
    MH_RLINK_SYNC_INFO *pOldestRLinkSync ;  /* -> oldest RLink sync info */
                                    /* for use in validation of start point */
    DATEIDX_T   *pDateIndexUsed ;   /* -> date index entry used */
    BOOLEAN     bValidated ;        /* the scan was validated */
    UCHAR       ucSyncType ;        /* type of sync message */
#define TFSC_SYNC   0               /* sync (or retransmit) */
#define TFSC_ACK    1               /* TFM1 fence bump */
#define TFSC_FENCE  2               /* TFM1 ACK bump */
    RLINK_SYNC_MSG RLSyncMsg PACKED ;   /* RLink sync msg */
} TF_SCAN_CONTROL ;

RETCODE
rMhTfmSyncRequest(
    void    *pvSearchData,                  /* I -> search data */
    size_t  stNumRLinks,                    /* I  - number of RLinks */
    RETCODE (*rGetRLink)(void *,int,MH_RLINK_SYNC_INFO *)
) ;

RETCODE
rMhTfmPrepareSearch(
    void    *pvSearchData,                  /* I -> search data */
    size_t  stSearchDataSize,               /* I  - size of search data */
    size_t  stNumRLinks,                    /* I  - number of RLinks */
    RETCODE (*rGetRLink)(TF_SCAN_CONTROL *,void *,int,MH_RLINK_SYNC_INFO *),
    size_t  stScanBufferSize,               /* I  - scan buffer size */
    TF_SCAN_CONTROL **ppScan                /* O ->-> resulting scan info */
) ;

void
vMhTfmScanFree(
    TF_SCAN_CONTROL *pScan
) ;

TF_SCAN_CONTROL *
pMhTfmScanAlloc(
    size_t  stNumRLinks,
    size_t  stScanBufferSize
) ;
