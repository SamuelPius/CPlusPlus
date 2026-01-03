#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: vCsConfigClose - Close the configuration file
**************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include "cs.h"
*    
*       void vCsConfigClose(
*           void
*       );
*
*-  Description:
*       This function is called to close the configuration file.  A
*       user of common service normally will not call this function
*       unless they made a call to sequentially process the configuration
*       file, or they wish to prematurely terminate find first/find next
*       processing.
*
*-  Algorithm:
*       IF the configuration file is open THEN
*           CALL vCsFileClose to close the configuration file
*           Free IO_CONTROL block for configuration file.
*       ENDIF.
*
*-  Implicit Inputs:
*       common services CVT
*       IO_CONTROL for configuration file.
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

void
vCsConfigClose(
    void
){
    if (pCsCvt->pArcsFiles[IO_ARCS_CONFIG].pIoControl != NULL)  {
        pCsCvt->pIoConfigFile->IoFunctions->rCsLowLevelClose(
                    pCsCvt->pIoConfigFile);

        if (pCsCvt->pIoConfigFile->pvProcessSpecificImpureData != NULL) {
            CS_FREE(pCsCvt->pIoConfigFile->pvProcessSpecificImpureData) ;
            pCsCvt->pIoConfigFile->pvProcessSpecificImpureData = NULL ;
        }
        if (pCsCvt->pIoConfigFile->pvSystemSpecificImpureData != NULL) {
            CS_FREE(pCsCvt->pIoConfigFile->pvSystemSpecificImpureData) ;
            pCsCvt->pIoConfigFile->pvSystemSpecificImpureData = NULL ;
        }

#if 0
        pCsCvt->pIoConfigFile->pFileInfo->uwReferenceCount-- ;
        if (pCsCvt->pIoConfigFile->pFileInfo->uwReferenceCount == 0) {
            CS_FREE(pCsCvt->pIoConfigFile->pFileInfo) ;
            pCsCvt->pIoConfigFile->pFileInfo = NULL ;
        }
#endif

        pCsCvt->pArcsFiles[IO_ARCS_CONFIG].pIoControl = NULL ;
    }
}
