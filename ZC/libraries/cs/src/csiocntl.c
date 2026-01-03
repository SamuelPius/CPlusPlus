#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsIoControl - ARCS file control
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*
*       RETCODE rCsIoControl (
*           CS_FILE filenum,             /* I  ARCS file number          */
*           UWORD uwFunctionCode,        /* I  control operation         */
*           ULONGWORD ulParam1,          /* I  varable parameter 1       */
*           void *pvArg                  /* IO input output area         */
*       );

*
*-  Description:
*       This function performs control type operations on ARCS files.
*       The input variables are dependent on the control
*       operation.  The supported function codes are:
*
*       function                ulParam1     pvVoidArea
*
*       CSIOCTL_AUXBUF                                  auxillary buffer 
*       CSIOCTL_AUXBUFLEN                               auxillary buf. length 
*       CSIOCTL_STATUS                                  I/O completion status
*       CSIOCTL_TRANSFER_COUNT                          I/O transfer count
*       CSIOCTL_EVENT_NUMBER                            I/O event number
*       CSIOCTL_BLOCKING                                Flag for blocking I/O
*       CSIOCTL_TERM_BITMAP                             Read terminator table
*       CSIOCTL_CANCEL                                  cancel I/O
*       CSIOCTL_REWIND          unused                  rewind 
*       CSIOCTL_SEEK            offset       SEEK_CUR   seek
*                                            SEEK_END
*                                            SEEK_SET
*       CSIOCTL_CLEARERR        unused                  clear err 
*
*-  Algorithm:
*       CALL CsIoGetIOC to get IO_CONTROL associated with filenum
*
*       IF error THEN
*           RETURN RETCODE from CsIoGetIOC
*       ENDIF.
*
*       CALL CsLowxxxControl
*       RETURN RETCODE returned from CsLowxxxControl
*
*-  Implicit Inputs:
*       Common services CVT
*       IO_CONTROL table.
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR, CS_IO_INVALID_ARCS_NUM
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
*       None
*              
*-  Notes:
*       (This note is temporary pending furthur design)
*       Currently the only ARCS files that control is implemented for
*       is for "FILES".  As requirements are defined for MH and device
*       they will be included.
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
MODULE_ID ;

RETCODE
rCsIoControl (
    CS_FILE filenum,                    /* I  ARCS file number          */
    UWORD uwFunctionCode,               /* I  control operation         */
    ULONGWORD ulParam1,                 /* I  varable parameter 1       */
    void      *pvArg                    /* IO varable parameter 2       */
){
    IO_CONTROL *pIoControl ;

    /*******************************************************************
     * locate the IO_CONTROL block for the ARCS file number
     *******************************************************************
     */
    if ( (pIoControl = CsIoGetIOC(filenum)) == NULL) {
        return RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_INVALID_ARCS_NUM) ;
    }

    /*******************************************************************
     * call the low level contol routine determined by open to perform
     * the actual action. the return code from the low level routine
     * is passed back to the caller.
     *******************************************************************
     */
    if (pIoControl->IoFunctions->rCsLowLevelControl != NULL)  {
        return
            (pIoControl->IoFunctions->rCsLowLevelControl(
                pIoControl,
                uwFunctionCode,
                ulParam1,
                pvArg
                )) ;
    }
    else  {
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INVALID_FUNCTION)) ;
    }
}
