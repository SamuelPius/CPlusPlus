#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: CsLowFileWrite - ARCS file write
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*
*       RETCODE CsLowFileWrite(
*           P_VOID pvBuffer,            /* O  buffer read data is stored   */
*           size_t size,                /* I  number of bytes in an item   */
*           size_t icount,              /* I  number of items to write     */
*           size_t *ocount,             /* O  number of items written      */ 
*           IO_CONTROL *pIoControl      /* IO pointer to IO_CONTROL        */
*       );
*
*-  Description:
*
*-  Algorithm:
*       Set the event specified in  the DIB.
*       WRITE "count" items of "size" to ARCS file
*       If "count" items not written THEN
*           CALL CsMsgPut(CS_IOERR_WRITE);
*           CALL ferror and store return in pIoControl
*           Return_code CS_STATUS_ERROR, count_of_items_written
*       ELSE
*           Return_code CS_STATUS_SUCCESS, count_of_items_written
*       ENDIF.
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       SUCCESS or ERROR status
*              
*-  Messages Generated:
*       CS_IOERR_WRITE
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
*       This function is internal to common services and is called
*       only from CsIoWrite.
*              
*-  Notes:
*       None
*
*+  Revision History:
*   
**************************************************************************
#endif

#include <stdio.h>

#include "cs.h"                             /* CS definitions */
#include "csintrnl.h"                       /* CS internal definitions */
#include    "csdib.h"                       /* Device Info Block definitions */

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

RETCODE
rCsLowFileWrite(
    P_VOID pvBuffer,                    /* I  buffer read data is stored   */
    size_t size,                        /* I  number of bytes in an item   */
    size_t icount,                      /* I  number of items to write     */
    size_t *ocount,                     /* O  number of items written      */
    IO_CONTROL *pIoControl              /* IO pointer to IO_CONTROL        */
){
    DIB     *pDIB ;                     /* -> Device Info Block */

    pDIB = pIoControl->pvSystemSpecificImpureData ;
    if (pDIB != 0)  {                   /* if have a DIB */
        rCsSetEvent(pDIB->IOPB.uwEventFlag) ;
    }
    /*********************************************************************
     * Perform the requested write. If "count" items were not written,
     * extract the error status for the file.  The staus
     * returned is set to error.
     *********************************************************************
     */
    if ((*ocount = (fwrite(pvBuffer, size, icount, pIoControl->Fp)))
                                != icount) {
        pIoControl->iError = ferror(pIoControl->Fp);
        rCsMsgPut(CS_IOERR_WRITE, "%d %04X",
            pIoControl->FileNo, pIoControl->iError);
        return RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNSPECIFIED);
    }
    return CS_RETCODE_SUCCESS;


}
