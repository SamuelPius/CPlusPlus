#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: rCsConfigFindKey -  find a keyword in the config file
**************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include "cs.h"
*
*       RETCODE rCsConfigFindKey(
*           CHAR *sKey,                 /* I  keyword to search for     */
*           PARSED_STRING *pString      /* IO parsed string structure   */
*       );
*
*-  Description:
*
*       The purpose of this function is to return the first occurance
*       of a keyword in the configuration file, and return the
*       configuration record as a parsed string.  This function does not
*       determine if there are multiple keyword with the same name.
*
*       If the keyword is not found in the configuration file, the 
*       wNumTokens in the parsed string structure will be set to zero. 
*
*-  Algorithm:
*       CALL CsConfigOpen to open configuration file
*
*       IF not SUCCESS THEN
*           RETURN error from CsConfigOpen
*       ENDIF.
*
*       WHILE not io error or end of file LOOP
*           CALL CsConfigRead
*           IF not SUCCESS THEN
*                   RETURN error from CsCfgRD
*           ENDIF.
*
*           IF key in record matches requested key THEN
*               IF not doing find first THEN
*                   CALL CsConfigClose
*               ENDIF.
*               RETURN SUCCESS
*           ENDIF.
*       END WHILE.
*
*-  Implicit Inputs:
*       Common Services CVT
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       Return value from CsConfigRead.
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

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID ;

extern CS_CVT *pCsCvt ;

RETCODE
rCsConfigFindKey(
    CHAR *sKey,                         /* I  keyword to search for     */
    PARSED_STRING *pString              /* IO parsed string structure   */
){

    RETCODE rRetCode ;

    /*********************************************************************
     * Open the configuration file.  If an error occurs, pass the error
     * back to the caller.
     *********************************************************************
     */
    if ( !CS_SUCCESS(rRetCode = rCsConfigOpen()) ) {
        return rRetCode ;
    }

    /*********************************************************************
     * Loop reading the configuration file until we find the keyword the
     * caller wants or until an IO error occurs.
     *********************************************************************
     */
    while (!rRetCode) {

        if ( !CS_SUCCESS(rRetCode = rCsConfigRead(pString)) ) {
            vCsConfigClose() ;
            return rRetCode ;
        }
        
        /****************************************************************
         * If the string matches, close the configuration file, if we
         * are not in a find first, find next process, then return to
         * our caller.
         ****************************************************************
         */
        if(bCsStrMatch(pString->sToken[0], sKey)) {
            if(pCsCvt->pIoConfigFile->pvProcessSpecificImpureData == NULL) {
                vCsConfigClose() ;
            }

            return CS_RETCODE_SUCCESS ;
        }
    }

    return CS_RETCODE_SUCCESS ;
}
