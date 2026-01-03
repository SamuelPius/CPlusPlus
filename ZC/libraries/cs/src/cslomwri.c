#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsLowMHWrite - Message Handler low level write routing.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*       #include "mhintrnl.h"
*
*       RETCODE rCsLowMHWrite(
*           P_VOID pvBuffer,            /* I  buffer read data is stored   */
*           size_t size,                /* I  number of bytes in an item   */
*           size_t icount,              /* I  number of items to write     */
*           size_t *ocount,             /* O  number of items written      */
*           IO_CONTROL *pIoControl      /* IO pointer to IO_CONTROL        */
*       ) ;
*
*-  Description:
*       This function provides, via the Common Services standard IO write,
*       the interface to the Message Handler write function. 
*
*-  Algorithm:
*       Set ocount to size * icount.
*       Call rMhSend to receive next message.
*       Return RETCODE from rMhSend.
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       Return status and reason code from rMhReceive.
*              
*-  Messages Generated:
*       None
*              
*+  External Calls Referenced:
*       rMhSend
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
*   
**************************************************************************
#endif

#include "cs.h"
#include "csintrnl.h"
#include "mhintrnl.h"
#ifdef EVL
#include    "nostrace.h"
extern CS_CVT *pCsCvt ;
#endif

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

RETCODE
rCsLowMHWrite(
    P_VOID pvBuffer,                    /* I  buffer read data is stored   */
    size_t size,                        /* I  number of bytes in an item   */
    size_t icount,                      /* I  number of items to write     */
    size_t *ocount,                     /* O  number of items written      */
    IO_CONTROL *pIoControl              /* IO pointer to IO_CONTROL        */
){

    RETCODE rRetCode ;
    MH_STATUS *pMhSts;
    UCHAR   *pTemp_Buffer;

    *ocount = 0 ;

    /*********************************************************************
     * ensure size is 1
     *********************************************************************
     */
    if (size != sizeof (char) ) {
        return RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INVALID_ITEM_SIZE) ;
    }

    pMhSts = &(
        ((MHIO_IMPURE_DATA *)
        (pIoControl->pvProcessSpecificImpureData))->CurrentStatus
    );
/*
 * check for RAW mode and derive appropriate pointers for status and data
 * portions of the message.
 */
    if (((MHIO_IMPURE_DATA *)
        (pIoControl->pvProcessSpecificImpureData))->RawDataMode)  {
        pMhSts = ((MH_STATUS *)pvBuffer);
        pTemp_Buffer = (UCHAR *) pvBuffer;
        pTemp_Buffer +=  sizeof(MH_STATUS);
        pvBuffer = (void *) pTemp_Buffer;
        if ((pMhSts->uwMsgSize+sizeof *pMhSts) != icount)  {
            /* length error */
        }
    }
    else  {
/*
 *  Fill in the message size and timestamp in the current status.  Check for
 *  TFM type MHTFM_NONE, and bump sequence number if so.
 */
        pMhSts->uwMsgSize = icount;
        vCsGetTime(&pMhSts->TimeStamp) ;
        if (pMhSts->ucTFMType == MHTFM_NONE)  {     /* if TFM type NONE */
            pMhSts->ulSequence++ ;                  /* bump sequence number */
        }
    }

    /*********************************************************************
     * go to the message handler for the actual write
     *********************************************************************
     */

#ifdef EVL
    if (!pCsCvt->csflags1.uNoLogMhSend)  {      /* if logging enabled */
        vInsertTraceLog(
            EVC_MH_SEND,
            sizeof (RETCODE)+sizeof (MH_STATUS)+(icount),    /* length */
            T_LONG(0),T_VARBUF(sizeof (MH_STATUS),pMhSts),   /* hdr */
            T_VARBUF(icount,pvBuffer),         /* buffer */
            T_END
        ) ;
    }
#endif


    rRetCode = rMhSend( pIoControl, pMhSts, (UCHAR *)pvBuffer );

    if (CS_SUCCESS(rRetCode)) {
        *ocount = icount ;       
    }

    return rRetCode ;
}
