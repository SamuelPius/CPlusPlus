#ifdef FILE_PROLOG
***************************************************************************
*-  File: MHTFMRST.C
***************************************************************************
*   Copyright (c) 1993 Science Applications International Corporation
*   All rights reserved.
*
*-  Description: Reset the transaction file to null contents.
*
*+  Contents:
*       rMhTfmResetTF -- Reset Transaction File only.
*       rMhTfmReset - Reset Transaction File Manager.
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

#ifdef PRIVATE_PROLOG
***************************************************************************
*-  Name:  rMhTfmResetTF - Reset Transaction File only.
***************************************************************************
*   Copyright (c) 1993 Science Applications International Corporation
*   All rights reserved.
*
*+  Calling Convention:
*+
*       RETCODE rMhTfmResetTF(void)
*-
*       Macro call:
*           none
*
*-  Description:
*       Reset transaction file.
*
*-  Algorithm:
*       Write END_OF_TRANSACTION_FILE to start of transaction file.
*       RETURN CS_STATUS_SUCCESS.
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*       Transaction file.
*
*-  Return Values:
*       All unhandled error RETCODEs
*       CS_STATUS_SUCCESS
*
*-  Messages Generated:
*       None
*
*-  Notes:
*       None
*
*+  Revision History:
***************************************************************************
#endif
RETCODE rMhTfmResetTF(void){
    RETCODE rStatus =
        RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED) ;

    TFHEAD = TFTAIL = 0;  /* init glob tfm checkpoint info for head/tail */
    
    IF_ERROR_LOG_AND_RETURN(
        rMarkEndOfTransactionFile()
    );
    return rStatus;
}

#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  rMhTfmReset - Reset Transaction File Manager
***************************************************************************
*   Copyright (c) 1993 Science Applications International Corporation
*   All rights reserved.
*
*+  Calling Convention:
*+
*       RETCODE rMhTfmReset(
*           void
*       );
*-
*       Macro call:
*           none
*
*-  Description:
*       Reset transaction file and checkpoint files.
*
*-  Algorithm:
*       CALL rCsInit.
*       Write END_OF_TRANSACTION_FILE to start of transaction file.
*       Zero out check point files.
*       RETURN CS_STATUS_SUCCESS.
*
*-  Implicit Inputs:
*       Transaction file with configured name.
*       Checkpoint file with configured name.
*       Configuration file.
*
*-  Implicit Outputs:
*       Transaction file with configured name.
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
rMhTfmReset(
    void
)   {
    char    sDebug[DEBUG_MSG_SIZE] ;            /* debug buffer */
    RETCODE rStatus = 
        RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED); /* call status */
    ULONGWORD ulCP1Size,ulCP2Size;
    CHAR *sFile;
    UWORD uwType;
    PARSED_STRING ParsedString;

    rStatus = rCsInit() ;                       /* initialize CS */
    if (!CS_SUCCESS(rStatus))  {                /* if failure */
        LOG_ERROR("rCsInit()", rStatus) ;         /* log the error */
        return(rStatus) ;                       /* return w/status */
    }

    if  ((GTFHandle = CsIoOpen(TRANSACTION_FILESPEC, ReadWrite, 0)) ==
        0){
        rCsTranslateFileName(TRANSACTION_FILESPEC,&sFile,&uwType);
        rCsMsgPut(MH_TFM_TF_OPEN_FAILURE,"%s",sFile);
        rStatus=RETURN_CODE(CS_STATUS_ERROR,MH_TFM_TF_OPEN_FAILURE);
        CS_COMMENT("Open Transaction File Error") ;
        return(rStatus) ;
              /* return w/status */
    }

    if(
        (
            GCPHandle = GCPHandle1 = 
                CsIoOpen(CHECKPOINT_FILESPEC1, ReadWrite, 0)
        ) == 0
    ) {
        CS_COMMENT("Open First Checkpoint File Error") ;
/*      return(RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNSPECIFIED)) ; */
        rCsTranslateFileName(CHECKPOINT_FILESPEC1,&sFile,&uwType);
        rCsMsgPut(MH_TFM_CPF_OPEN_FAILURE,"%s",sFile);
        return(RETURN_CODE(CS_STATUS_ERROR,MH_TFM_CPF_OPEN_FAILURE));
              /* return w/status */
       
    }

    if  ((GCPHandle2 = CsIoOpen(CHECKPOINT_FILESPEC2, ReadWrite, 0)) ==
        0){
        CS_COMMENT("Open Second Checkpoint File Error") ;
        rCsTranslateFileName(CHECKPOINT_FILESPEC2,&sFile,&uwType);
        rCsMsgPut(MH_TFM_CPF_OPEN_FAILURE,"%s",sFile);
        return(RETURN_CODE(CS_STATUS_ERROR,MH_TFM_CPF_OPEN_FAILURE));
    }

    /*
     * Moved mem allocation to precede call to MhTfmResetTF because
     * that routine makes references to GpMhTfmCheckPoint struct.
     * Also, added the check if NULL before alloc.
     */
    if ( GpMhTfmCheckPoint == NULL ) {
    
        /*
         * Determine Size of CPF1 before allocating global checkpoint struct.
         */
        IF_ERROR_LOG_AND_RETURN(
            rCsIoControl(GCPHandle1,CSIOCTL_SIZE,0L,&ulCP1Size)
        )

        /* 
         * GpMhTfmCheckPoint = CsMemAlloc(with current size of checkpoint
         * file)
         */
        GpMhTfmCheckPoint = CS_CALLOC((UWORD)ulCP1Size);
        if (GpMhTfmCheckPoint == NULL)  {              /* if failed then */
            rStatus=RETURN_CODE(CS_STATUS_ERROR, MH_TFM_INSUFFICIENT_MEMORY);
            LOG_ERROR("CS_ALLOC()", rStatus);         /* log this error */
            return(rStatus) ;                       /* return w/status */
        } /* end if null after alloc */
    } /* end if null initial check */

    IF_ERROR_LOG_AND_RETURN(rMhTfmResetTF());
   
    GpRLinkStates = &(GpMhTfmCheckPoint->RLinkStatuses[0]);
    rStatus = rCsConfigFindKey(MH_TFM_CPF_INDEX_DAYS_KEY,&ParsedString);
    if(!(CS_SUCCESS(rStatus))) {
        rCsMsgPut(MH_TFM_MISSING_CPF_INDEX_DAYS,"");
        return RETURN_CODE(
            CS_STATUS_ERROR,MH_TFM_MISSING_CPF_INDEX_DAYS
        );
    }

/*  IF insufficient parameters THEN */
    if(ParsedString.wNumTokens == 0) {

/*      Error exit. */
        rCsMsgPut(MH_TFM_MISSING_CPF_INDEX_DAYS_VALUE,"");
        return(
            RETURN_CODE(CS_STATUS_ERROR,MH_TFM_MISSING_CPF_INDEX_DAYS_VALUE)
        );

/*  ENDIF. */
    }

/*  Configured date index size. */
    GpMhTfmCheckPoint->uwNumberOfDays = 
        atoi(ParsedString.sToken[CPF_INDEX_DAYS]) ;

    if(GpMhTfmCheckPoint->uwNumberOfDays <= 0) {
        rCsMsgPut(
            MH_TFM_CPF_INDEX_DAYS_LOW,"%d",GpMhTfmCheckPoint->uwNumberOfDays
        );
        return(RETURN_CODE(CS_STATUS_ERROR,MH_TFM_CPF_INDEX_DAYS_LOW));
    }

    GCPHandle = GCPHandle1;
    GpMhTfmCheckPoint->uwFileFormat = MHTFM_FILE_FORMAT; /* Current file format */
    IF_ERROR_LOG_AND_RETURN(rCheckPoint());

    IF_ERROR_LOG_AND_RETURN(
        rCsIoControl(GCPHandle2,CSIOCTL_SIZE,0L,&ulCP2Size)
    )

    /*
     *  Reallocate checkpoint buffer only if necessary. 
     */
    if (ulCP2Size > ulCP1Size) {
        /*      
         * GpMhTfmCheckPoint = CsReAlloc(with current size of checkpoint
         * file); 
         */
        GpMhTfmCheckPoint = 
            CS_REALLOC(
                GpMhTfmCheckPoint,
                (UWORD)ulCP2Size
            );
        if (GpMhTfmCheckPoint == NULL)  {              /* if failed then */
            rStatus=RETURN_CODE(CS_STATUS_ERROR, MH_TFM_INSUFFICIENT_MEMORY);
            LOG_ERROR("CS_REALLOC()", rStatus);     /* log this error */
            return(rStatus) ;                       /* return w/status */
        }
        GpRLinkStates = &(GpMhTfmCheckPoint->RLinkStatuses[0]);
    }
    
    /*  Configured date index size. */
    GpMhTfmCheckPoint->uwNumberOfDays = 
        atoi(ParsedString.sToken[CPF_INDEX_DAYS]) ;
    GCPHandle = GCPHandle2;
    GpMhTfmCheckPoint->uwFileFormat = MHTFM_FILE_FORMAT; /* Current file format */
    IF_ERROR_LOG_AND_RETURN(rCheckPoint());

    return (rStatus);
}
