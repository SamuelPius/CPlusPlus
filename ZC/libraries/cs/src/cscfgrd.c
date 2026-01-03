#ifdef FILE_PROLOG
**************************************************************************
*- File: cscfgrd.c
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved
*
*-  Description:
*       This file contains the functions required to read and
*       parse a configuration file record.
*
*-  Contents:
*       EXTFUNC rCsConfigRead      - read a configration file record
*       PRIVATE bParseConfigRecord - parse a configuration record
*   
**************************************************************************
#endif

#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: rCsConfigRead - read a record from the configuration file
**************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include "cs.h"
*
*       RETCODE rCsConfigRead(
*           PARSED_STRING *pString      /* IO pointer to parsed string
*                                          structure                    */ 
*       );
*
*-  Description:
*       This function reads a record from the configuration file
*       previously opened by wCsConfigOpen.  If an error is
*       is encountered, wNumTokens in the parsed string will be
*       set to zero.
*
*-  Algorithm:
*       WHILE SUCCESS LOOP
*           CALL CsIoFGets to read a configuration record
*           IF error THEN
*               IF eof RETURN CS_IOERR_EOF THEN
*               ELSE
*                   RETURN return code from CsIoFgets
*           ENDIF.
*
*           IF not a comment record THEN
*               IF taskid is "ARCSALL" or taskid is current task THEN
*                   CALL CsStringParse to tokenize string
*                   RETURN SUCCESS
*               ENDIF.
*           ENDIF.
*
*       END WHILE.
*
*+  Implicit Inputs:
*       Common Services CVT
*       IO control blocks
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       SUCCESS         - Successful read
*       CS_IOERR_EOF    - End of file
*       CS_IOERR_IOERR  - Error detected by CsIoFgets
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
*
*+ Revision History:
**************************************************************************
#endif

#include "cs.h"
#include "csintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

#define SEMI_COLON  ';'
#define POUND_SIGN  '#'

extern CS_CVT *pCsCvt;

static  char sWhiteSpace[] = " \t\r\n" ; 

RETCODE
rCsConfigRead(
    PARSED_STRING *pString              /* IO pointer to parsed string
                                           structure                    */ 
){
    return(rCsConfigReadParsed(pString,vCsStringParse)) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: bParseConfigRecord 
**************************************************************************
*
*-  Description:
*       Given a config record and a parsing function pointer, call the
*       specified parsing function and return a T/F indication of whether
*       the specified configuration record should be processed for
*       the current task.  Also, yield the parsed string.
*
*-  Return Values:
*       The parsed representation of the specified config record, and a
*       return value of:
*
*       TRUE    - the configuration record should be processed
*       FALSE   - the configuration record should not be processed because
*                 it does not pertain to the current task.
**************************************************************************
#endif

static BOOLEAN
bParseConfigRecord (
    CHAR *sBuffer,                      /* I input buffer               */
    PARSED_STRING *pString,             /* O parsed string              */
    void (*vParser)(
        PARSED_STRING *pParsedString ,
        const CHAR *cString , const CHAR *cWhiteChars )
){

    int i;
    char *s ;

    (*vParser)(pString, sBuffer, sWhiteSpace);

    /*********************************************************************
     * if no tokens or if the first token is not our task id or if
     * the taskid is the only token then return for the next
     * configuration record.
     *********************************************************************
     */
    if (pString->wNumTokens <= 1)  {
        return(FALSE) ;
    }
    s = strchr(pString->sToken[0],'*') ;
    if (s != NULL)  {
        if (!bCsStrNMatch(pString->sToken[0],pCsCvt->sTaskId,
            s-pString->sToken[0]))  {
            return(FALSE) ;
        }
    }
    else if ((!(bCsStrMatch(pString->sToken[0], pCsCvt->sTaskId))) &&
       (!(bCsStrMatch(pString->sToken[0], ARCS_ALL))) ) {
            return FALSE;
    }

    /*********************************************************************
     * remove the taskid token and shift the other tokens up.
     *********************************************************************
     */        
    for (i = 1; i < pString->wNumTokens; i++) {
        if (pString->sToken[i][0] == SEMI_COLON ||
            pString->sToken[i][0] == POUND_SIGN) {
            break ;         
        }
        pString->sToken[i-1] = pString->sToken[i];
    }

    pString->wNumTokens = i - 1;

    return TRUE;
}

RETCODE
rCsConfigReadParsed(
    PARSED_STRING *pString,             /* IO pointer to parsed string
                                           structure                    */ 
    void (*vParser)(
        PARSED_STRING *pParsedString ,
        const CHAR *cString , const CHAR *cWhiteChars )
){

    RETCODE rRetCode = CS_RETCODE_SUCCESS ;
    CHAR sBuffer[256] ;            

    /*********************************************************************
     * Loop reading the configuration file until we get an error, or
     * we find a record that is not a comment record.
     *********************************************************************
     */
    while (!rRetCode) {
        if ((sCsIoFGets(sBuffer, sizeof(sBuffer), IO_ARCS_CONFIG)) == NULL) {
            if(iCsIoFEof(IO_ARCS_CONFIG)) {
                return RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_EOF) ;
            }
            else {
                return RETURN_CODE(CS_STATUS_ERROR,
                        CS_IOERR_IOERR) ;
            }
        }


        if(sBuffer[0] != SEMI_COLON &&
           sBuffer[0] != POUND_SIGN) {

            /*************************************************************
             * parse the configuration record.  If the record contains
             * tokens, then return to our caller.
             *************************************************************
             */
            if (bParseConfigRecord(sBuffer, pString, vParser)) {
                return CS_RETCODE_SUCCESS ;
            }
        }
    }
    return CS_RETCODE_SUCCESS ;
}
