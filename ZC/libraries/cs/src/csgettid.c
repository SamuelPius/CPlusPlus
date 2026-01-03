#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: sCsGetTaskId
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       CHAR *sCsGetTaskId(
*           void
*       ) ;
*
*-  Description:
*       This function returns a pointer to the task id for the current
*       task.
*
*-  Algorithm:
*       Return task id from the common services CVT.
*
*-  Implicit Inputs:
*       Common Services CVT
*              
*-  Implicit Outputs:
*       None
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

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

extern CS_CVT *pCsCvt ;

CHAR 
*sCsGetTaskId(
    void
){
    
        return (CHAR *)pCsCvt->sTaskId ;
}
