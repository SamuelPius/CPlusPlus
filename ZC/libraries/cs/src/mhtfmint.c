#include "cs.h"
#include <stdlib.h>
#include <time.h>
#include "mhintrnl.h"
#include "mhtfmint.h"


#if defined(TFM_ARCHIVE)
MHAM_INVOCATION GMhAmRequest;/* archive management invocation */
BOOLEAN      GbMhAmTerminate ;       /* TRUE if should terminate AM */
#endif

MH_RLINK_STATUS GMhAmRLink; /* The RLink to retrieve archive from */
MHTFM_INVOCATION GMhTfmInvocation; /* TFM invocation */
DESTID GSource;             /* Archive Request source task. */
DESTID GTfmDest;                   /* Encached tfm dest id */

MH_CP_BUFFER    *GpMhTfmCheckPoint ;/* checkpoint buffer */
/*
 * CAUTION: At each potential change of GpMhTfmCheckPoint, such as
 *          at any memory allocation or reallocation of the check point
 *          buffer, GpRLinkStates must be set to address the first 
 *          MH_RLINK_STATUS structure in the checkpoint structure.
 */
MH_RLINK_STATUS *GpRLinkStates ;    /* rlink status vector */
CS_FILE          GCPHandle ;         /* Checkpoint file handle */
CS_FILE          GCPHandle1 ;        /* First checkpoint file */
CS_FILE          GCPHandle2 ;        /* Second checkpoint file */
CS_FILE          GTFHandle ;         /* Transaction file handle */
/* At system installation the transaction file (GTFHandle) contents */
/* must be initialized to be all 0 except for the first word which */
/* must equal END_OF_TRANSACTION_FILE. */

/*
 * Start configuration parameters.
 */
UWORD        GuwIncrementRLinkSize ; /* Increment for CS_REALLOC */
LONGWORD     GlTFMAllowableWrapTime ;/* Seconds before wrap around */
ULONGWORD    GulWrapWarningSize ;
ULONGWORD    GulCheckPointBlockingFactor;
ULONGWORD    GulArchiveCreationPoints;/* Number of places in TF to create ar*/

/*
 * End configuration parameters.
 */
UWORD        GwMhTfmTerminate ;      /* TRUE if should terminate
                                                TFM */
UWORD        GwMhTfmRetransmit ;     /* TRUE if retransmitting */
MH_STATUS    *GpMhTfmMessage ;       /* Maximum length message */
UCHAR        *GpMhTfmBody ;          /* Body of maximum length
                                               message */
MH_STATUS    *GpMhTfmRtMessage ;     /* Maximum length message 
                                                for retransmit */
UCHAR        *GpMhTfmRtBody ;        /* Body of maximum length
                                               message for retransmit */
MH_RLINK_STATUS *GpMhTfmRLink ;     /* RLink status for message */
MH_RLINK_STATUS **GppMhTfmRLinkIndex ;    /* sorted RLink index */
LONGWORD        GlSpaceNeeded = 0; /* see rMhTfmWaitForTFFreeSpace*/
LONGWORD        GlTFSize  ;     /* size of transaction file*/
BOOLEAN         GbCPSet;         /* TRUE if checkpoint timer set */
BOOLEAN         GbNeedCP;       /* TRUE if need to check point */
UWORD           GuwMHWaitEvent ;/* for MH flow control */
BOOLEAN         GbWrapWarn = FALSE;/* Has a wrap warning been issued? */
UWORD           GuwAmTry=0;       /* Which AM retrieval try are we on? */
DESTID          GAmDestId=0;      /* Id for incoming AM req to TFM */
CS_FILE         GTfmAlarmHandle ; /* Channel to send Tfm alarms to */
CS_FILE         GTfmArchiveHandle;/* Channel to send creation requests to*/
