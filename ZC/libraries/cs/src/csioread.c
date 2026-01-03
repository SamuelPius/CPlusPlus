#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsIoRead - ARCS read
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*
*       RETCODE rCsIoRead(
*           P_VOID pvBuffer,            /* O buffer read data is stored   */
*           size_t size,                /* I number of bytes in item      */
*           size_t icount,              /* I number of items to read      */
*           size_t *ocount,             /* O number of items read         */
*           CS_FILE filenum             /* I ARCS file number             */
*       );
*
*-  Description:
*       This function passes control to a CsLowxxxxRead function that
*       was determined by CsIoFileOpen.
*
*       "xxxx" is one of the following.
*
*           File   - for disk files
*           Device - for a device
*           MH     - for a message handler node
*
*-  Algorithm:
*       IF filenum not valid THEN
*           RETURN CS_IO_INVALID_ARCS_NUM
*       ENDIF.
*
*       CALL CsLowxxxxRead
*       RETURN RETCODE from CsLowxxxRead
*
*-  Implicit Inputs:
*       Common Services CVT
*       IO_CONTROL table linked list
*       CS_FILE open file table
*              
*-  Implicit Outputs:
*       None.
*              
*-  Return Values:
*       If successful, CS_STATUS_SUCCESS is returned with a reason code
*       equal to the number of full items actually read.
*
*       If unsuccessful, CS_STATUS_ERROR is returned with one of the
*       following reason codes:
*
*       CS_IO_REASON_UNSPECIFIED
*       CS_IO_INVALID_ARCS_NUM
*   
*              
*-  Messages Generated:
*       None.
*              
*+  External Calls Referenced:
*       None.
*              
*-  Screens Displayed:
*       None.
*              
*-  Database Tables Accessed:
*       None.
*              
*-  System Dependencies:
*       None.
*              
*-  Notes:
*       None.
*
*+  Revision History:
*   
**************************************************************************
#endif

#include "cs.h"
#include "csintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */

MODULE_ID;

RETCODE
rCsIoRead(
    P_VOID pvBuffer,                    /* O buffer read data is stored   */
    size_t size,                        /* I number of bytes in item      */
    size_t icount,                      /* I number of items to read      */
    size_t *ocount,                     /* O number of items read         */  
    CS_FILE filenum                     /* I ARCS file number             */
){

    IO_CONTROL *pIoControl ;
    
    /*******************************************************************
     * locate the IO_CONTROL block for the ARCS file number
     *******************************************************************
     */
    if( (pIoControl = CsIoGetIOC(filenum)) == NULL ) {
        return RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_INVALID_ARCS_NUM) ;
    }

    /*******************************************************************
     * call the low level read routine determined by open to perform
     * the actual read. the return code from the low level routine
     * is passed back to the caller.
     *******************************************************************
     */
     return (pIoControl->IoFunctions->rCsLowLevelRead(
            pvBuffer, size, icount, ocount, pIoControl));
}
