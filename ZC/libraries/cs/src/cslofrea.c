#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsLowFileRead - ARCS low level file read
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*
*       RETCODE rCsLowFileRead(
*           P_VOID pvBuffer,            /* O  buffer read data is stored   */
*           size_t size,                /* I  number of bytes in item      */
*           size_t icount,              /* I  number of items to read      */
*           size_t *ocount,             /* O  number of items read         */ 
*           IO_CONTROL *pIoControl      /* IO pointer to IO_CONTROL        */
*       );
*
*-  Description:
*       This function reads upto "count" items of "size" bytes from
*       the arcs file. CsIoEof or CsIoError should be called to determine
*       if an end of file condition or an error occured if the read failed.
*
*-  Algorithm:
*       Set the event flag specified in the DIB.
*       Read "count" items of "size" from ARCS file
*       If "count" items not read THEN
*           CALL feof and store return in pIoControl
*           CALL ferror and store return in pIoControl
*           Return_code CS_STATUS_ERROR, count_of_items_read
*       ELSE
*           Return_code CS_STATUS_SUCCESS, count_of_items_read
*       ENDIF.
*
*       RETURN Return_code to caller
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       CS_STATUS_SUCCESS
*       CS_STATUS_ERROR
*              
*-  Return Values:
*       None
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
*       This function is internal to common services and is called
*       only from CsIoRead.
*              
*-  Notes:
*       None
*
*+  Revision History:
*   
**************************************************************************
#endif

#include <stdio.h>
#include <string.h>

#include "cs.h"                         /* CS definitions */
#include "csintrnl.h"                   /* internal definitions */
#include    "csdib.h"                   /* Device Info Block definitions */

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

RETCODE
rCsLowFileRead(
    P_VOID pvBuffer,                    /* O  buffer read data is stored   */
    size_t size,                        /* I  number of bytes in item      */
    size_t icount,                      /* I  number of items to read      */
    size_t *ocount,                     /* O  number of items read         */
    IO_CONTROL *pIoControl              /* IO pointer to IO_CONTROL        */
){
    DIB *pDIB ;                         /* -> DIB */
        int     iLen ;

    pDIB = pIoControl->pvSystemSpecificImpureData ;
    if (pDIB != 0)  {                   /*  if there is a DIB */
        rCsSetEvent(pDIB->IOPB.uwEventFlag) ;  /*  set the event flag */
    }
    /*********************************************************************
     * Perform the requested read. If "count" items were not read,
     * extract the eof and error status for the file.  The staus
     * returned is set to error.
     *********************************************************************
     */
    if (pIoControl->Flags.bText)  {     /* if file opened in text mode */
        ((char *)pvBuffer)[0] = 0 ;     /* zap buffer */
        if (fgets((char *)pvBuffer,size*icount,pIoControl->Fp) == NULL)  {
            *ocount = 0 ;
            return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_EOF)) ;
        }
        *ocount = ( iLen = strlen((char *)pvBuffer)) ;
        if (((char *)pvBuffer)[iLen-1] != '\n')  {
            return(RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INVALID_BUFFER)) ;
        }
    }
    else  {
        if ((*ocount = (fread(pvBuffer, size, icount, pIoControl->Fp)))
            != icount)  {
            pIoControl->iEof = feof(pIoControl->Fp);
            pIoControl->iError = ferror(pIoControl->Fp);
            return RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNSPECIFIED);
        }
    }
    return(CS_RETCODE_SUCCESS) ;
}
