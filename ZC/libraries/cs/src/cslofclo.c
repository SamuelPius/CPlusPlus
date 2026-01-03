#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: CsLowFileClose - ARCS low level file close
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*
*       RETCODE CsLowFileClose(
*           IO_CONTROL *pIoControl
*       );
*
*-  Description:
*       This function closes an ARCS file.
*
*-  Algorithm:
*       CALL fclose to close the ARCS file
*
*       IF no error THEN
*           return CS_RC_SUCCESS, CS_RC_SUCCESS
*       ELSE
*           Call CsMsgPut to write message CS_IOERR_CLOSE
*           return CS_RC_ERROR, CS_IOERR_CLOSE;
*       ENDIF.
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       CS_IOERR_CLOSE
*       CS_REASON_UNSPECIFIED
*              
*-  Messages Generated:
*       CS_IOERR_CLOSE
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
*       only from CsIoClose.
*              
*-  Notes:
*       None
*
*+  Revision History:
*   
**************************************************************************
#endif

#include <stdio.h>

#include "cs.h"
#include "csintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

RETCODE
rCsLowFileClose(
    IO_CONTROL *pIoControl
){

    /*******************************************************************
     * Call fclose to the actual file
     *******************************************************************
     */

    if ( !(fclose(pIoControl->Fp)) ) {
        return CS_RETCODE_SUCCESS;
    }
    /*******************************************************************
     * An error occured during the close.  Make a note of it in the
     * log and notify the caller
     *******************************************************************
     */
    else {
        rCsMsgPut(CS_IOERR_CLOSE, "%d", pIoControl->FileNo);
        return RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_CLOSE);
    }

}
