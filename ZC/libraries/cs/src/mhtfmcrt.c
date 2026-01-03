#ifdef FILE_PROLOG
***************************************************************************
*-  File: MHTFMCRT.C - Create Transaction file & CheckPoint files.
***************************************************************************
*   Copyright (c) 1993 Science Applications International Corporation
*   All rights reserved.
*
*-  Description: Create the transaction file.
*
*+  Contents:
*       rMhTfmCreate - Create Files for Transaction File Manager
*
*+  Revision History:
*       R. Yuen    11/09/93 - alloc GpMhTfmCheckPoint before 
*                             rMarkEndOfTransactionFile.
***************************************************************************
#endif
#define THIS_IS_TFM_UTIL

#include <string.h>
#include "cs.h"
#include "csintrnl.h"
extern CS_CVT *pCsCvt;          /* common services impure data root */
#include "mhintrnl.h"
#include "mhtfmint.h"
#include "mhtfmint.p"
static const COMP_ID CompId = MH ;                  /* set the comp. id.*/

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  rMhTfmCreate - Create Files for Transaction File Manager
***************************************************************************
*   Copyright (c) 1993 Science Applications International Corporation
*   All rights reserved.
*
*+  Calling Convention:
*+
*       RETCODE rMhTfmCreate(void)
*-
*       Macro call:
*           none
*
*-  Description:
*       Create transaction file and checkpoint files.
*
*-  Algorithm:
*       CALL rCsInit.
*       Obtain configured transaction file length.
*       Write a 0 to file at that position.
*       Write zero check point files.
*       RETURN CS_STATUS_SUCCESS.
*
*-  Implicit Inputs:
*       Configuration file.
*
*-  Implicit Outputs:
*       Transaction file with configured name and length.
*       Checkpoint file with configured name.
*
*-  Return Values:
*       All unhandled error RETCODEs
*       CS_STATUS_SEVERE:CS_REASON_UNSPECIFIED
*       CS_STATUS_SUCCESS
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       rCsInit.
*       CsMemAlloc with current size of checkpoint file and assign
*           GpMhTfmCheckPoint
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

RETCODE 
rMhTfmCreate(void){
    char    sDebug[DEBUG_MSG_SIZE] ;            /* debug buffer */
    RETCODE rStatus = 
        RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED); /* call status */
    ULONGWORD ulCP1Size;
    PARSED_STRING  ParsedString ;              /* our config. information*/

    rStatus = rCsInit() ;                       /* initialize CS */
    if (!CS_SUCCESS(rStatus))  {                /* if failure */
        LOG_ERROR("rCsInit()", rStatus) ;         /* log the error */
        return(rStatus) ;                       /* return w/status */
    }

    if  ((GTFHandle = CsIoOpen(TRANSACTION_FILESPEC, Write, 0)) ==
        0){
        CS_COMMENT("Create Transaction File Error") ;
        return(RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNSPECIFIED)) ;
              /* return w/status */
    }

    if  ((GCPHandle1 = CsIoOpen(CHECKPOINT_FILESPEC1, Write, 0)) ==
        0){
        CS_COMMENT("Create First Checkpoint File Error") ;
        return(RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNSPECIFIED)) ;
              /* return w/status */
    }

    if  ((GCPHandle2 = CsIoOpen(CHECKPOINT_FILESPEC2, Write, 0)) ==
        0){
        CS_COMMENT("Create Second Checkpoint File Error") ;
        return(RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNSPECIFIED)) ;
              /* return w/status */
    }

    rStatus = rCsConfigFindKey(                 /* get config. information
                                                */
        MH_TFM_SIZE_KEY,                      /* the key to search on */
        &ParsedString                           /* buffer to place string
                                                */
        ) ;
    if (!(CS_SUCCESS(rStatus)))  {              /* if error */
    /* log the error */
        LOG_ERROR("No Transaction File Size Configured", rStatus) ;
        return(rStatus) ;                       /* return w/status */
    }

    if (ParsedString.wNumTokens == 0)  {        /* if insuf. parameters */
        LOG_ERROR("Absent Transaction File Size Parameter",
            RETURN_CODE(CS_STATUS_ERROR,
                MH_TFM_INSUFFICIENT_PARAMETERS)) ;
    }
/*  Configured transaction file size. */
    GlTFSize = 
        atol(ParsedString.sToken[TF_SIZE]) ;

    if (GlTFSize <= 0)  {        /* if insuf. size */
        LOG_ERROR("Bad Transaction File Size Parameter",
            RETURN_CODE(CS_STATUS_ERROR,
                MH_TFM_INSUFFICIENT_PARAMETERS)) ;
    }

    ulCP1Size = sizeof(MH_CP_BUFFER);  /* determine size of checkpoint file */

    if (GpMhTfmCheckPoint == NULL)  {              /* don't alloc twice */
    
        GpMhTfmCheckPoint = CS_CALLOC((UWORD)ulCP1Size); /* glbl checkpoint */
        
        if (GpMhTfmCheckPoint == NULL)  {              /* if failed then */
            rStatus=RETURN_CODE(CS_STATUS_ERROR, MH_TFM_INSUFFICIENT_MEMORY);
            LOG_ERROR("CS_ALLOC()", rStatus);         /* log this error */
            return(rStatus) ;                       /* return w/status */
        } /* endif */
    } /* endif */

    /*
     * 11/9/93 ry - moved this routine call so that GpMhTfmCheckPoint
     *              is alloc'd before (ref'd within routine).
     */
    TFHEAD = GlTFSize ; /* set checkpoint tf head to size of tf */

    IF_ERROR_LOG_AND_RETURN(rMarkEndOfTransactionFile());

    GpRLinkStates = &(GpMhTfmCheckPoint->RLinkStatuses[0]);
    GCPHandle = GCPHandle1;
    IF_ERROR_LOG_AND_RETURN(rCheckPoint());

    GCPHandle = GCPHandle2;
    IF_ERROR_LOG_AND_RETURN(rCheckPoint());

    return (rStatus);
}
