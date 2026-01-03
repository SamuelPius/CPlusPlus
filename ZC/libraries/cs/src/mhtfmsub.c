#ifdef FILE_PROLOG
**************************************************************************
*- File:  mhtfmsub.c - Transaction File Manager shared routines
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved.
*
*-  Description:
*       This file contains all routines specific to the transaction
*       file manager.  The purpose of the transaction file manager
*       is to support retransmission requests within the common 
*       services message handling system .
*
*+  Contents:
**- PRIVATE_PROLOG rMhTfmCpfOpen - Open global file handle for checkpoint file.
+  Revision History:
**************************************************************************
#endif

#include <string.h>
#include <time.h>
#include "cs.h"
#include "csintrnl.h"
#include "mhintrnl.h"
#include "mhtfmint.h"
#include "mhtfmint.p"

static const COMP_ID CompId = MH ;                  /* set the comp. id.*/

#ifdef PRIVATE_PROLOG 
***************************************************************************
*-  Name:  rMhTfmCpfOpen -- Open global file handle for checkpoint file.
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE rMhTfmCpfOpen(char *sCpfName,OPEN_MODE eOpenMode)
*
*-
*       Macro call:
*               none
*
*-  Description:
*       Open global file handle for checkpoint file.  Read it
*       into the checkpoing buffer.
*
*       This also validates the checksum on the checkpoint file
*       being opened.  If it is invalid, its sequence number in
*       the checkpoing buffer is set to 0.
*
*-  Algorithm:
*
*-  Implicit Inputs:
*       GpMhTfmCheckPoint
*
*-  Implicit Outputs:
*       GpMhTfmCheckPoint
*       GCPHandle
*       STDMHOUT
*
*-  Return Values:
*       None
*
*-  Notes:
*       None
*
*+  Revision History:
***************************************************************************
#endif

RETCODE
rMhTfmCpfOpen(
    char *sCpfName,
    OPEN_MODE eOpenMode
){
    char    sDebug[DEBUG_MSG_SIZE] ;            /* debug buffer */
    RETCODE rStatus = 
        RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED); /* call status */
    size_t ItemsRead;                          /* number of items read */
    ULONGWORD ulCPSize;                         /* size of checkpoint file
                                                */
    CHAR *sFile;
    UWORD uwType;

    GCPHandle = CsIoOpen(sCpfName, eOpenMode, 0);
    if  (GCPHandle == 0){
        rCsTranslateFileName(sCpfName,&sFile,&uwType);
        rCsMsgPut(MH_TFM_CPF_OPEN_FAILURE,"%s",sFile);
        rStatus = RETURN_CODE(CS_STATUS_ERROR, MH_TFM_CPF_OPEN_FAILURE);
        return(rStatus) ;
              /* return w/status */
    }
    IF_ERROR_LOG_AND_RETURN(
        rCsIoControl(GCPHandle,CSIOCTL_SIZE,0L,&ulCPSize)
    );

    GpMhTfmCheckPoint = CS_CALLOC((size_t)ulCPSize);
    if (GpMhTfmCheckPoint == NULL)  {              /* if failed then */
        rStatus=RETURN_CODE(CS_STATUS_ERROR, MH_TFM_INSUFFICIENT_MEMORY);
        LOG_ERROR("CS_ALLOC()", rStatus);         /* log this error */
        return(rStatus) ;                       /* return w/status */
    }

    GpRLinkStates = &(GpMhTfmCheckPoint->RLinkStatuses[0]);

    IF_ERROR_LOG_AND_RETURN(
        rCsIoRead(
            GpMhTfmCheckPoint,
            1,
            (size_t)ulCPSize,
            (size_t *)&ItemsRead,
            GCPHandle
        )
    ) ;

/*  IF file format is not current THEN */
    if (GpMhTfmCheckPoint->uwFileFormat != MHTFM_FILE_FORMAT)  {
        rCsMsgPut(
            MH_TFM_CONVERSION_NEEDED,
            "%d%d",
            GpMhTfmCheckPoint->uwFileFormat,
            MHTFM_FILE_FORMAT
        ) ;
        return(RETURN_CODE(CS_STATUS_ERROR,MH_TFM_CONVERSION_NEEDED));
    }
/* 
 *  Validate checksum.
 */
    if(
        ulCheckSum32(
            (UCHAR *)GpMhTfmCheckPoint,
            CPSIZE_WO_CHECKSUM
        ) != CHECKSUM
    ) {       /* Checksum is invalid */
        GpMhTfmCheckPoint->ulSequence = 0;
    }
    return rStatus;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: iRLinkIndexCompare - Index qsort comparison routine for RLIndex.
**************************************************************************
*
*-  Description:
*       Given two RLink index pointers, compare the associated RLink
*       source/dest ID values and return their relationship.
*
*-  Return Values:
*       -1, 0, 1 based on relationship
**************************************************************************
#endif

static int
iRLinkIndexCompare(
    const void    *p1,
    const void    *p2
){
    const MH_RLINK_STATUS *pRL1 = *((MH_RLINK_STATUS **)p1) ;
    const MH_RLINK_STATUS *pRL2 = *((MH_RLINK_STATUS **)p2) ;

    if (pRL1->Id.Source == pRL2->Id.Source)  {
        return(pRL1->Id.Destination-pRL2->Id.Destination) ;
    }
    return(pRL1->Id.Source-pRL2->Id.Source) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rMhTfmBuildRLinkIndex - Build the RLink index array.
**************************************************************************
*
*-  Description:
*       Create a pointer array GppMhTfmRLinkIndex containing an indexed sort
*       of all RLinks in GpMhTfmCheckpoint.
*
*-  Return Values:
**************************************************************************
#endif

RETCODE
rMhTfmBuildRLinkIndex(
    void
){
    int     i ;

    GppMhTfmRLinkIndex = CS_REALLOC(GppMhTfmRLinkIndex,
        (NRLINKS+1)*sizeof (*GppMhTfmRLinkIndex)) ;
    if (GppMhTfmRLinkIndex == NULL)  {   /* allocation failure */
        return(RETURN_CODE(CS_STATUS_ERROR,MH_TFM_INSUFFICIENT_MEMORY)) ;
    }
    for (i=0 ; i<NRLINKS ; i++)  {
        GppMhTfmRLinkIndex[i] = INDEX_TO_RLINK_POINTER(i) ;
    }
    qsort(GppMhTfmRLinkIndex,NRLINKS,sizeof *GppMhTfmRLinkIndex,
        iRLinkIndexCompare) ;
    return(CS_RETCODE_SUCCESS) ;
}

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  pFindRLink       -- Find a reliable link status descriptor
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "mhtfmint.h"
*+
*       MH_RLINK_STATUS *pFindRLink (
*           DESTID SrcId,   /* I reliable link source */
*           DESTID DestId   /* I reliable link destination */
*       );
*-
*       Macro call:
*               none
*
*-  Description:
*       Find the MH_RLINK_STATUS structure for a given RLink.
*       Return a pointer otherwise NULL if not found.
*
*-  Algorithm:
*       Search GpRLinkStates for the specified source,destination pair.
*       Return pointer to appropriate structure and NULL if not found.
*
*-  Implicit Inputs:
*       GpRLinkStates 
*
*-  Implicit Outputs:
*       None
*
*-  Return Values:
*       Pointer to sought RLink status.
*       NULL if not found.
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       None
*
*-  Screens Displayed:
*       None
*
*-  Database Tables Accessed:
*       None
*
*-  System Dependencies:
*       None
*
*-  Notes:
*       None
*
*+  Revision History:
***************************************************************************
#endif

MH_RLINK_STATUS *
pFindRLink (
    DESTID SrcId,                       /* I reliable link source */
    DESTID DestId                       /* I reliable link destination */
){
    MH_RLINK_STATUS RLink ;
    MH_RLINK_STATUS *pRLink = &RLink ;
    MH_RLINK_STATUS **ppRLink ;

    if (!SrcId && !DestId)  {
        return(NULL) ;
    }
    RLink.Id.Source = SrcId ;
    RLink.Id.Destination = DestId ;
    ppRLink = bsearch(&pRLink,GppMhTfmRLinkIndex,NRLINKS,
        sizeof *GppMhTfmRLinkIndex,iRLinkIndexCompare) ;
    if (ppRLink == NULL)  {
        return(NULL) ;
    }
    return(*ppRLink) ;
}
