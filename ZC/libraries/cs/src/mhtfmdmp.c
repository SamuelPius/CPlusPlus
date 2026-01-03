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
*-  Name:  rMhTfmDumpRLink - Dump the RLink state vector for the TFM
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International
Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*+
*       RETCODE rMhTfmDumpRLink(
*             void
*   );
*-
*       Macro call:
*       none
*
*-  Description:
*       Dump the RLink state vector.
*
*-  Algorithm:
*   RETURN CS_STATUS_SUCCESS.
*
*-  Implicit Inputs:
*       Transaction file with configured name.
*   Checkpoint file with configured name.
*   Configuration file.
*
*-  Implicit Outputs:
*       Transaction file with configured name.
*   Checkpoint file with configured name.
*
*-  Return Values:
*   All unhandled error RETCODEs
*   CS_STATUS_SEVERE:CS_REASON_UNSPECIFIED
*   CS_STATUS_SUCCESS
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*    rCsInit.
*       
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
*   None
*
*+  Revision History:
***************************************************************************
#endif

RETCODE 
rMhTfmDumpRLink(
      void
)   {
    char    sDebug[DEBUG_MSG_SIZE] ;            /* debug buffer */
    RETCODE rStatus = 
        RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED);                           /* call status */
    int i,j;
    MH_RLINK_STATUS *pRLink;
    MH_STATUS MessageHeader;

    rStatus = rCsInit() ;                       /* initialize CS */
    if (!CS_SUCCESS(rStatus))  {                /* if failure */
        LOG_ERROR("rCsInit()", rStatus) ;         /* log the error */
        return(rStatus) ;                       /* return w/status */
    }
    IF_ERROR_LOG_AND_RETURN(rMhTfmOpen(ReadWrite));
    
    ShowCheckPoint();
    for(i=0;i<NRLINKS;i++){
        pRLink = INDEX_TO_RLINK_POINTER(i) ;
        ShowRLink(pRLink) ;
        for(j=0;j<INDEX_DAYS;j++){
            if(pDateIndex(pRLink)[j].Position!=-1){
                IF_ERROR_LOG_AND_RETURN(
                    rMhTfmReadMessageHeader(pDateIndex(pRLink)[j].Position,
                    &MessageHeader)
                    );
                CS_COMMENT_BEGIN
                "%3d %lX => #%lX, UTC %lX",
                j,
                pDateIndex(pRLink)[j].Position,
                MessageHeader.ulSequence,
                CS_UTC_TIME(MessageHeader.TimeStamp)
                CS_COMMENT_END
            }else{
                CS_COMMENT_BEGIN
                "%3d %lX",
                j,
                pDateIndex(pRLink)[j].Position
                CS_COMMENT_END
            }
            if((DAYS(pRLink->TimeRange.Stop)%INDEX_DAYS)==j){
                CS_COMMENT("*");
            }
        }
    }
    return (rStatus);
}
