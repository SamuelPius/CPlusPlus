#ifdef FILE_PROLOG
**************************************************************************
*- File:  mhtfsrch.c - Transaction File searching routines.
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       This file contains routines which search the TF for messages.
*
*+  Contents:
*+  Revision History:
**************************************************************************
#endif

#include <string.h>
#include <time.h>
#include "cs.h"
#include "csintrnl.h"
#include "mhintrnl.h"
#include "mhtfmint.h"
#include "mhtfsrch.h"
#include "mhtfmint.p"

#define TFSRCH_CACHE_TTL    15  /* cache Time To Live in seconds */

void
vMhTfmScanFree(
    TF_SCAN_CONTROL *pScan
){
    if (pScan->pucBuffer != NULL)  {
        CS_FREE(pScan->pucBuffer) ;
    }
    if (pScan->stSearchDataSize != 0)  {
        CS_FREE(pScan->pvSearchData) ;
    }
    CS_FREE(pScan) ;
}

TF_SCAN_CONTROL *
pMhTfmScanAlloc(
    size_t  stNumRLinks,
    size_t  stScanBufferSize
){
    TF_SCAN_CONTROL *pScan ;

    pScan = CS_MALLOC(sizeof *pScan+
        (stNumRLinks*sizeof (MH_RLINK_SYNC_INFO))) ;
    if (pScan != NULL)  {
        memset(pScan,0,sizeof *pScan) ;     /* zero out critical stuff */
        pScan->stNumRLinks = stNumRLinks ;  /* remember allocated size */
        if (stScanBufferSize != 0)  {       /* if a scan buffer is desired */
            pScan->pucBuffer = CS_MALLOC(stScanBufferSize) ;
            if (pScan->pucBuffer == NULL)  {
                CS_FREE(pScan) ;
                pScan = NULL ;
            }
            else  {
                pScan->stBufferSize = stScanBufferSize ;
            }
        }
    }
    return(pScan) ;
}

static TF_SCAN_CONTROL *
pMhTfmAllocateSearch(
    void    *pvSearchData,                  /* I -> search data */
    size_t  stSearchDataSize,               /* I  - size of search data */
    size_t  stNumRLinks,                    /* I  - number of RLinks */
    size_t  stScanBufferSize                /* I  - scan buffer size */
){
    TF_SCAN_CONTROL *pScan ;
       
    pScan = pMhTfmScanAlloc(stNumRLinks,stScanBufferSize) ;
    if (pScan == NULL)  {
        return(NULL) ;
    }
    /*
     * if SearchDataSize is non-zero, allocate a buffer and optionally copy
     * the pvSearchData buffer into the newly allocated buffer.
     */
    if (stSearchDataSize != 0)  {
        pScan->pvSearchData = CS_MALLOC(stSearchDataSize) ;
        if (pScan->pvSearchData == NULL)  {
            vMhTfmScanFree(pScan) ;
            return(NULL) ;
        }
        pScan->stSearchDataSize = stSearchDataSize ;
        if (pvSearchData != NULL)  {
            memcpy(pScan->pvSearchData,pvSearchData,stSearchDataSize) ;
        }
    }
    else  {
        pScan->pvSearchData = pvSearchData ;    /* might be a NULL pointer */
    }
    return(pScan) ;
}

static void
vMhTfmAddRLinksToScan(
    TF_SCAN_CONTROL *pScan,
    RETCODE (*rGetRLink)(TF_SCAN_CONTROL *,void *,int,MH_RLINK_SYNC_INFO *)
){
    int     i ;
    MH_RLINK_SYNC_INFO *pSync ;

    /*
     * for each RLink, call rGetRLink to fill in the scan info.  a
     * non-success return indicates the RLink is not to be included in the
     * scan.
     */
    pSync = pScan->RLSyncMsg.RLScan ;
    for (i=0 ; i<(int)pScan->stNumRLinks ; i++)  {
        if (CS_SUCCESS((*rGetRLink)(pScan,pScan->pvSearchData,i,pSync)))  {
            pScan->RLSyncMsg.uwNumRLinks++ ;    /* count another entry */
            if (pSync->Position)  {             /* scan is active */
                pScan->stActiveRLinks++ ;       /* count another one */
            }
            pSync++ ;
        }
    }
}

RETCODE
rMhTfmPrepareSearch(
    void    *pvSearchData,                  /* I -> search data */
    size_t  stSearchDataSize,               /* I  - size of search data */
    size_t  stNumRLinks,                    /* I  - number of RLinks */
    RETCODE (*rGetRLink)(TF_SCAN_CONTROL *,void *,int,MH_RLINK_SYNC_INFO *),
    size_t  stScanBufferSize,               /* I  - scan buffer size */
    TF_SCAN_CONTROL **ppScan                /* O ->-> resulting scan info */
){
    TF_SCAN_CONTROL *pScan ;

    if ((pScan=pMhTfmAllocateSearch(pvSearchData,stSearchDataSize,
        stNumRLinks,stScanBufferSize)) == NULL)  {
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_MEMORY)) ;
    }

    vMhTfmAddRLinksToScan(pScan,rGetRLink) ;    /* add the RLink info */

    *ppScan = pScan ;                       /* store pointer to result */
    return(CS_RETCODE_SUCCESS) ;
}

static RETCODE
rMhTfmGetUserRLink(
    TF_SCAN_CONTROL *pScan,                 /* I -> scan info */
    void    *pvSearchData,                  /* I -> user search data */
    int     iRLink,                         /* I -  RLink index */
    MH_RLINK_SYNC_INFO *pInfo               /* O -> RLink sync info */
){
    return((*(pScan->rUserGetRLink))(pvSearchData,iRLink,pInfo)) ;
}

#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: rMhTfmSyncRequest - Format and send a sync request to TFM.
**************************************************************************
*
*-  Description:
*       This routine is called by TFM-aware applications to generate a
*       sync message to the TFM.  The sync message contains a list of
*       all RLinks of interest to the caller.  For each RLink, the RLink
*       Id, expected sequence number, and associated TF position are
*       sent.
*
*-  Return Values:
*       CS_REASON_INSUF_MEMORY      - Couldn''t allocate necessary structures.
**************************************************************************
#endif

RETCODE
rMhTfmSyncRequest(
    void    *pvSearchData,                  /* I -> search data */
    size_t  stNumRLinks,                    /* I  - number of RLinks */
    RETCODE (*rUserGetRLink)(void *,int,MH_RLINK_SYNC_INFO *)
){
    RETCODE rc = CS_RETCODE_SUCCESS ;
    TF_SCAN_CONTROL *pScan ;
    BOOLEAN bRaw ;
    MH_STATUS *pMsg ;
    size_t  stLen ;
    static TF_SCAN_CONTROL *pLastScan = NULL ;

    if ((pScan=pMhTfmAllocateSearch(pvSearchData,0,
        stNumRLinks,0)) == NULL)  {
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_MEMORY)) ;
    }
    pScan->rUserGetRLink = rUserGetRLink ;  /* point to user routine */
    vMhTfmAddRLinksToScan(pScan,rMhTfmGetUserRLink) ;   /* add RLink info */
    if (pScan->RLSyncMsg.uwNumRLinks != 0)  {   /* we have some RLinks */
        /*
         * see if this is the same as the last scan we sent.
         */
        if (pLastScan != NULL)  {
            if (pScan->RLSyncMsg.uwNumRLinks ==
                pLastScan->RLSyncMsg.uwNumRLinks)  {
                if ((CS_GET_UTC_TIME <=
                    (CS_UTC_TIME(pLastScan->RLSyncMsg.Header.TimeStamp)+
                        TFSRCH_CACHE_TTL)) &&
                    (memcmp(pScan->RLSyncMsg.RLScan,
                    pLastScan->RLSyncMsg.RLScan,
                    pScan->RLSyncMsg.uwNumRLinks*
                    sizeof (MH_RLINK_SYNC_INFO)) == 0))  { /* same as last */
                    vMhTfmScanFree(pScan) ;     /* drop it */
                    if (GpMhMonitor != NULL)  {
                        fprintf(GpMhMonitor,"%s D %u\n",
                        sMhMonitorTime(),
                        GMyDestId) ;
                    }
                    return(CS_RETCODE_SUCCESS) ;
                }
            }
        }
        /*
         * now we have most of a valid sync message - build the header, fill
         * in the header and requestor ID, and launch the message.
         */
        rCsIoControl(STDMHOUT,CSIOCTL_GET(CSIOCTL_SOURCE),0,
            &pScan->RLSyncMsg.ReqDestId) ;
        /*
         * save current raw mode setting for STDMHOUT and set it to raw mode.
         */
        rCsIoControl(STDMHOUT,CSIOCTL_GET(CSIOCTL_RAW_DATA_MODE),0,&bRaw) ;
        rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_RAW_DATA_MODE),TRUE,NULL) ;

        pMsg = &pScan->RLSyncMsg.Header ;   /* get header pointer */
        pMsg->uwMsgSize = RLINK_SYNC_MSG_SIZE(pScan->RLSyncMsg) ;
        /*
         * this looks wierd, but remember there is only one place this message
         * can go - to the local TFM.  when the message is sent, the MH send
         * logic will route it directly to the TFM because ucTFMType is
         * not MHTFM_NONE.
         */
        pMsg->SrcId = 0 ;                   /* no source ID */
        pMsg->DestId = 0 ;                  /* no dest ID */
        pMsg->ulSequence = 0 ;              /* no sequence number */
        pMsg->Priority = 255 ;              /* highest priority */
        CS_UTC_TIME(pMsg->TimeStamp) = CS_GET_UTC_TIME ;    /* request time */
        pMsg->ucTFMType = MHTFM_SYNC ;      /* sync message */
        rc = rCsIoWrite(pMsg,1,sizeof *pMsg+pMsg->uwMsgSize,&stLen,STDMHOUT) ;
        /*
         * restore original raw mode state on STDMHOUT.
         */
        rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_RAW_DATA_MODE),bRaw,NULL) ;
        if (CS_SUCCESS(rc))  {
            if (pLastScan != NULL)  {       /* had a last */
                vMhTfmScanFree(pLastScan) ; /* drop it */
            }
            pLastScan = pScan ;             /* this is new last */
            pScan = NULL ;
        }
    }
    if (pScan != NULL)  {
        vMhTfmScanFree(pScan) ;             /* drop scan info */
    }
    return(rc) ;
}
