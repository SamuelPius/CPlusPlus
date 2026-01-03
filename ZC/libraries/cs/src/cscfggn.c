#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: rCsConfigGetNext - get next occurance of keyword
**************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*           #include "cs.h"
*
*           RETCODE rCsConfigGetNext(
*               void
*           );
*
*-  Description:
*       This function is called to retrieve additional occurances
*       of a keyword.  A previous wCsConfigGetFirst must be made
*       prior to calling this function.  The keyword to search for
*       and the parsed string structure from the get first call
*       is used by this function.
*
*       This function will close the configuration file when it reaches
*       end of file.  If the caller decides to terminate get next
*       processing before eof, it will be the callers responsibility
*       to call wCsConfigClose, to close the configuration file.
*
*-  Algorithm:
*       IF get first not done THEN
*           RETURN CS_CFG_NO_GETFIRST
*       ENDIF.
*
*       WHILE not io error or end of file LOOP
*           CALL CsConfigRead
*
*           IF not SUCCESS THEN
*               IF end of file THEN
*                   CALL CsConfigClose
*               ENDIF.
*                   RETURN error from CsConfigRead
*           ENDIF.
*
*           IF keyword matches requested key THEN
*               Set return_code SUCCESS
*           ENDIF.
*           
*       END WHILE.
*
*-  Implicit Inputs:
*       Keyword from wCsConfigGetFirst
*              
*-  Implicit Outputs:
*       PARSED_STRING from wCsConfigGetFirst
*              
*-  Return Values:
*       SUCCESS                 - Success
*       CS_CONFIG_NO_GETFIRST   - Get first not done.
*       CS_IOERR_IOERR          - Error from CsConfigRead
*              
*-  Messages Generated:
*       CS_CFG_NO_GETFIRST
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
MODULE_ID;

extern CS_CVT *pCsCvt;

RETCODE
rCsConfigGetNext(
    void
){

    RETCODE rRetCode = CS_RETCODE_SUCCESS ;
    CONFIG_GET_NEXT_STRUCT *pGetNext ;

    /*********************************************************************
     * If a "getfirst" has not been done, return to the caller without
     * doing anything.
     *********************************************************************
     */
    if(CONFIG_GET_NEXT == NULL) {
        rCsMsgPut(CS_CONFIG_NO_GETFIRST, NULL) ;
        return RETURN_CODE(CS_STATUS_ERROR, CS_CONFIG_NO_GETFIRST) ;
    }

    pGetNext = CONFIG_GET_NEXT ;

    while (CS_SUCCESS(rRetCode)) {

        rRetCode = rCsConfigRead(pGetNext->pParsedString);

        /*****************************************************************
         * If the read was unsuccessful, close the configuration file
         * and return to our caller.
         *****************************************************************
         */
        if ( !CS_SUCCESS(rRetCode) ) {

            if(iCsIoFEof(IO_ARCS_CONFIG)) {
                rRetCode = RETURN_CODE(STATUS(rRetCode),
                                            CS_IOERR_EOF) ;
            }
            else {
                rCsMsgPut(CS_IOERR_IOERR, "%d", IO_ARCS_CONFIG) ;
                rRetCode =  RETURN_CODE(STATUS(rRetCode),
                                            CS_IOERR_IOERR) ;
            }

            vCsConfigClose() ;
            return rRetCode ;
        }

        /*****************************************************************
         * If the keyword of the current record is the one the caller
         * wants, return
         *****************************************************************
         */
        if(bCsStrMatch(pGetNext->pParsedString->sToken[0],
                     pGetNext->sSearchKey)) {
            return CS_RETCODE_SUCCESS ;
        }
    }

    return rRetCode ;
}
