#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: rCsConfigOpen - Open the configuration file
**************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*           #include "cs.h"
*
*           RETCODE rCsConfigOpen(
*               void
*           );
*
*-  Description:
*       This function is called to open the configuration file for
*       processing.  A user of common services is not required to
*       open the configuration file unless, the user is reading the
*       entire configuration file sequentially.
*
*-  Algorithm:
*       IF configuration file open THEN
*           RETURN CS_IOERR_FILE_OPENED
*       ENDIF.
*
*       CALL CsLowFileOpen to open the configuration file
*
*       IF error in open THEN
*           RETURN returncode from CsLowFileOpen
*       ENDIF.
*
*       RETURN SUCCESS
*
*-  Implicit Inputs:
*       Common Services CVT
*       Configuration file name.
*
*-  Implicit Outputs:
*       IO_CONTROL blocks
*
*-  Return Values:
*       SUCCESS               - Configuration file open successful
*       CS_IOERR_FILE_OPENED  - Configuration file already opened
*
*-  Messages Generated:
*       CS_IOERR_FILE_OPENED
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

extern CS_CVT *pCsCvt ;

RETCODE
rCsConfigOpen(
    void
){

    RETCODE rRetCode ;

    /*********************************************************************
     * If the configuration file is already opened return an error
     * to the caller after logging the error
     *********************************************************************
     */
    if (pCsCvt->pArcsFiles[IO_ARCS_CONFIG].pIoControl != NULL) {
        rCsMsgPut(CS_IOERR_FILE_OPENED, "%d", IO_ARCS_CONFIG) ;
    return CS_RETCODE_ERROR(CS_IOERR_FILE_OPENED) ;
    }

    /*********************************************************************
     * Perform the actual open.  
     *********************************************************************
     */
    rRetCode = pCsCvt->pIoConfigFile->IoFunctions->rCsLowLevelOpen(
                    pCsCvt->pIoConfigFile, Read, (UWORD) 0) ;

    if ( !CS_SUCCESS(rRetCode) ) {
        return rRetCode ;
    }

    pCsCvt->pArcsFiles[IO_ARCS_CONFIG].pIoControl = pCsCvt->pIoConfigFile;
    return rRetCode ;
}
