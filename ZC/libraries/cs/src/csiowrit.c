#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: CsIoWrite - ARCS write
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       RETCODE CsIoWrite(
*           const P_VOID pvBuffer,      /* I buffer read data is stored   */
*           size_t size,                /* I number of bytes in an item   */
*           size_t icount,              /* I number of items to write     */
*           size_t *ocount,             /* I number of items written      */
*           CS_FILE filenum             /* I ARCS file number             */
*       );
*
*-  Description:
*       This function passes control to a CsLowxxxxWrite function that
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
*       RETURN (CALL CsLowxxxWrite)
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
*       CS_IO_INVALID_ARCS_NUM
*       The return value from CsLowxxxxWrite is propagated back to the
*       caller.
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
rCsIoWrite(
    const P_VOID pvBuffer,              /* I buffer read data is stored   */
    size_t size,                        /* I number of bytes in an item   */
    size_t icount,                      /* I number of items to write     */
    size_t *ocount,                     /* O number of items written      */      
    CS_FILE filenum                     /* I ARCS file number             */
){

    IO_CONTROL *pIoControl;

    /*******************************************************************
     * locate the IO_CONTROL block for the ARCS file number
     *******************************************************************
     */
    if(!(pIoControl = CsIoGetIOC(filenum))) {
        return RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_INVALID_ARCS_NUM);
    }

    /*******************************************************************
     * call the low level write routine determined by open to perform
     * the actual write. the return code from the low level routine
     * is passed back to the caller.
     *******************************************************************
     */
    if (pIoControl->IoFunctions->rCsLowLevelWrite != NULL)  {
        return
            (pIoControl->IoFunctions->rCsLowLevelWrite(
                pvBuffer, size, icount, ocount, pIoControl));
    }
    else  {
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INVALID_FUNCTION)) ;
    }
}

