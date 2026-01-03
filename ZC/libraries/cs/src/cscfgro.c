#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name: rCsConfigReadOffset - Read configuration file at an offset
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*
*       RETCODE CsConfigReadOffset(
*           PARSED_STRING *pParsedString, /* O Pointer to parsed string   */
*           ULONGWORD ulOffSet            /* I offset from start of file  */
*       );
*
*
*-  Description:
*       This function reads a configuration file record at an
*       offset from the beginning of the file.
*
*-  Algorithm:
*       CALL CsConfigOpen to open the configuration file.
*
*       IF error THEN
*           RETURN error from CsConfigOpen
*       ENDIF.
*       CALL CsIoControl to position configuration file
*
*       IF error THEN
*           CALL CsConfigClose to close the config file
*           RETURN status and reason from CsIoControl
*       ENDIF.
*
*       CALL CsConfigRead to read requested record
*
*       IF error THEN
*           RETURN status and reason from CsConfigRead
*       ELSE
*           RETURN successful status and reason
*       ENDIF.
*
*-  Implicit Inputs:
*       Common Services CVT
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       Return code from CsConfigOpen, CsConfigRead or CsIoControl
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

#include <stdio.h>

#include "cs.h"
#include "csintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

extern CS_CVT *pCsCvt ;

RETCODE
rCsConfigReadOffset(
    PARSED_STRING *pParsedString,       /* O Pointer to parsed string   */
    fpos_t ulOffSet                     /* I offset from start of file  */
){

    fpos_t position = ulOffSet ;
    RETCODE rRetCode ;

    /*********************************************************************
     * Open the configuration file
     *********************************************************************
     */
    if ( !CS_SUCCESS(rRetCode = rCsConfigOpen()) ) {
        return rRetCode;
    }
    /*********************************************************************
     * Position to the requestd record
     *********************************************************************
     */
    fsetpos(pCsCvt->pIoConfigFile->Fp, &position) ;

    /*********************************************************************
     * Read the configuration record
     *********************************************************************
     */
    rRetCode = rCsConfigRead(pParsedString) ;
             
    /*********************************************************************
     * Close the configuration file.
     *********************************************************************
     */
    vCsConfigClose();

    return CS_RETCODE_SUCCESS;
}
