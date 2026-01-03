#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  NAME: vCsTerm - do termination processing for common services.
***********************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved.
*
*+  Calling Convention
*      #include "cs.h"
*
*       void
*       vCsTerm(
*           void
*       );
*
*-  Description:
*       This function performs termination logic required for the 
*       common services component.  This function is to be called only
*       once prior to task shut down.
*
*-  Algorithm:
*       CALL vCsMemStatReport to generate a memory management report.
*       CALL vCsIoFileClose to close log file
*       CALL vCsIoFileClose to close console
*
*-  Implicit Inputs:
*       Common Services CVT
*
*-  Implicit Outputs:
*       Memory Status report.
*
*-  Return Values:
*       None
*
*-  Messages Generated:
*       None
*
*-  External Calls Referenced:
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
*
*+  Revision History:
***********************************************************************
#endif
#include "cs.h"                           /* common services header       */
#include "csintrnl.h"                     /* common services internal hdr */

/*----------------------------------------------------------------------
 *  SOURCE FILE NAME, COMPILE DATE AND TIME STAMP
 *----------------------------------------------------------------------
 */
MODULE_ID ;

extern CS_CVT *pCsCvt ;
static const COMP_ID CompId = CS ;

void
vCsTerm(
    void 
){

    CS_DEF_FUNCNAME("vCsTerm") ;

    CSDEBUG_ENTER ;

    /********************************************************************
     * produce unfreed memory management
     ********************************************************************
     */
/*    vCsMemStatReport() ;*/
    
    /********************************************************************
     * close CS files
     ********************************************************************
     */
    rCsMsgPut(CS_ARCS_PROC_COMPLETE, "%s", pCsCvt->sTaskId) ;



}    

