#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: vCsTaskId - get current taskid 
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       "cs.h"
*       "csintrnl.h"
*
*       void vCsTaskId(
*           void
*       );
*
*-  Description:
*       This function extracts the taskid.
*
*-  Algorithm:
*
*-  Implicit Inputs:
*       None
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

#include <stdlib.h>

#include "cs.h"
#include "csintrnl.h"

#ifdef NOS
#include "nos.h"
#endif

#define DEFAULT_TASK    "ARCS"
/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

extern CS_CVT *pCsCvt ;

void
vCsTaskId(
    void
){
    
    char *sEnv ;

#ifdef NOS
    wNOSGetTaskName(&sEnv) ;
    sCsStrnCpy(pCsCvt->sTaskId, sEnv, sizeof(pCsCvt->sTaskId)) ;
#else
    if ( (sEnv = getenv(ARCS_TASKID_ENV)) != NULL) {
        sCsStrnCpy(pCsCvt->sTaskId, sEnv, sizeof(pCsCvt->sTaskId)) ;
    }
    else {
        sCsStrnCpy(pCsCvt->sTaskId, DEFAULT_TASK, sizeof(DEFAULT_TASK)) ;
    }
#endif
}
