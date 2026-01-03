#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: rCsConfigGetFirst - get first occurance of a key
**************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include "cs.h"
*
*       RETCODE wCsConfigGetFirst(
*           CHAR *sKey,                 /* I  keyword to find           */
*           PARSED_STRING *pString      /* IO parsed string structure   */
*       );
*
*-  Description:
*       This function finds the first occurance of a keyword in the
*       configuration file.  Usage of this function implies that there
*       may be more occurances of the requested keyword in the configuration
*       file.  Subsequent calls for additional occurances of the keyword
*       should be made via calls to wCsConfigGetNext.  If the caller
*       decides that not make a call to wCsConfigGetNext, it is the callers
*       responsibility to call vCsConfigClose to close the configuration
*       file.
*
*-  Algorithm:
*       Allocate find next context information.
*       IF the allocation fails THEN
*           RETURN RETURN_CODE(CS_STATUS_ERROR,CS_FAILED_MEMORY_ALLOCATION).
*       ENDIF.
*       Store key pointer and PARSED_STRING pointer in CVT
*       CALL CsConfigFindKey to get first occurance of key and RETURN
*           with it''s status.
*
*-  Implicit Inputs:
*       Common services CVT
*              
*-  Implicit Outputs:
*       Common Services CVT
*              
*-  Return Values:
*       Return code from CsConfigFindKey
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
*-  Notes
*       None
*
*+  Revision History:
**************************************************************************
#endif

#include "cs.h"
#include "csintrnl.h"

#define CONFIG_GET \
((CONFIG_GET_NEXT_STRUCT *)pCsCvt->pIoConfigFile->pvProcessSpecficImpureData)

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

extern CS_CVT *pCsCvt;

RETCODE
rCsConfigGetFirst(
    CHAR *sKey,                         /* I  keyword to find            */
    PARSED_STRING *pString              /* IO parsed string structure    */
){
    CONFIG_GET_NEXT_STRUCT *pGetNext ;

    /*********************************************************************
     * Save pointers for get next function
     *********************************************************************
     */
    if ((pGetNext = CS_CALLOC(sizeof(CONFIG_GET_NEXT_STRUCT))) == NULL)  {
        return(RETURN_CODE(CS_STATUS_ERROR,CS_FAILED_MEMORY_ALLOCATION)) ;
    }
    pCsCvt->pIoConfigFile->pvProcessSpecificImpureData = pGetNext ;
    pCsCvt->pIoConfigFile->ProcessSpecificImpureSize = 
        sizeof(CONFIG_GET_NEXT_STRUCT) ;
    pGetNext->sSearchKey    = sKey ;
    pGetNext->pParsedString = pString ;

    /*********************************************************************
     * Find the first key and return to caller.
     *********************************************************************
     */
    return (rCsConfigFindKey(sKey, pString));
}
