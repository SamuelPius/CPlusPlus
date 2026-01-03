#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsLowMHClose - Message Handler low level close.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*
*       RETCODE rCsLowMHClose(
*           IO_CONTROL *pIoControl      /* I IO Control Block */
*       ) ;
*
*
*-  Description:
*       This function is the Message Handler low level close routing.
*
*-  Algorithm:
*       Return CS_STATUS_SUCCESS CS_REASON_UNSPECIFIED
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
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
*       None
*
*+  Revision History:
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
rCsLowMHClose(
    IO_CONTROL *pIoControl
){

    pIoControl++ ;                          /* compiler quiet */
    return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;
}
