#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsLowMHRead - Message Handler low level read routine.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*       #include "mhintrnl.h"
*
*       RETCODE rCsLowMHRead(
*           P_VOID pvBuffer,            /* O  buffer read data is stored   */
*           size_t size,                /* I  number of bytes in item      */
*           size_t icount,              /* I  number of items to read      */
*           size_t *ocount,             /* O  number of items read         */
*           IO_CONTROL *pIoControl      /* IO pointer to IO_CONTROL        */
*       ) ;
*
*-  Description:
*       This function provides, via the Common Services standard IO read,
*       the interface to the Message Handler write function. 
*
*-  Algorithm:
*       Call rMhReceive to receive next message.
*       Return RETCODE from rMhReceive.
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
*       rMhReceive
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

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

RETCODE
rCsLowMHRead(
    P_VOID pvBuffer,                    /* O  buffer read data is stored   */
    size_t size,                        /* I  number of bytes in item      */
    size_t icount,                      /* I  number of items to read      */
    size_t *ocount,                     /* O  number of items read         */
    IO_CONTROL *pIoControl              /* IO pointer to IO_CONTROL        */
){

    /*********************************************************************
     * ensure size is 1
     *********************************************************************
     */
    if (size != sizeof (char) ) {
        return RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INVALID_ITEM_SIZE) ;
    }

    /*********************************************************************
     * if not STDMH then we can't perform the read
     *********************************************************************
     */
    if (pIoControl->FileNo != STDMH) {
        rCsMsgPut(CS_IOERR_ACCESS_TYPE, "%s %s %s",
                    "Read", 
                    pIoControl->pFileInfo->sFileName ,
                    "Write") ;
        return RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_ACCESS_TYPE) ;

    }

    /*********************************************************************
     * go to the message handler for the actual read.
     *********************************************************************
     */
   *ocount = 0 ;
    return rMhReceive(  pIoControl->pvProcessSpecificImpureData,
                        (UWORD)icount,
                        (UCHAR *)pvBuffer,
                        (UWORD *)ocount) ;

}
                                                                
