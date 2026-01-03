#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: sCsIoFGets - Reads a string from the ARCS file number
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*
*       CHAR *sCsIoFGets (
*           CHAR *sBuffer,              /* O buffer to store read data  */
*           INT16 wMaxLength,            /* I max chars to read          */
*           CS_FILE filenum             /* I ARCS file number           */
*       );
*    
*
*-  Description:
*       This function reads a string from CS_FILE and stores the data
*       in sBuffer.  Characters are read from CS_FILE until the first
*       newline character, the end of CS_FILE, or unil wMaxLength
*       characters - 1, are read.  A null character ("\0") is appended.
*
*-  Algorithm:
*       CALL CsIoRead to read from CS_FILE
*
*       IF error  THEN
*           RETURN NULL to caller
*       ENDIF.
*
*       IF newline in sBuffer THEN
*           add null (''\0'') after newline character
*       ELSE
*           replace sBuffer + wMaxLength - 1 with null "\0"
*       ENDIF.
*
*-  Implicit Inputs:
*       Common Services CVT
*       Tabled list of files names in the configuration file.
*       IO_CONTROL table linked list
*       CS_FILE open file table
*              
*-  Implicit Outputs:
*       None.
*              
*-  Return Values:
*       Returns pointer to sBuffer.  Returns null if error or EOF.
*              
*-  Messages Generated:
*       CS_IOERR_IOERR
*       CS_IOERR_GETS
*       CS_IOERR_GETPOS
*              
*+  External Calls Referenced:
*       None.
*              
*-  Screens Displayed:
*       None.
*              
*-  Database Tables Accessed:
*       None.
*              
*-  System Dependencies:
*       None.
*              
*-  Notes:
*       None.
*
*+  Revision History:
*   
**************************************************************************
#endif

#include <stdlib.h>

#include "cs.h"
#include "csintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

CHAR
*sCsIoFGets (
    CHAR *sBuffer,                      /* O buffer to store read data  */
    INT16 wMaxLength,                    /* I max chars to read          */
    CS_FILE filenum                     /* I ARCS file number           */
){
    CHAR *sTempBuffer ;
    IO_CONTROL *pIoControl;
    fpos_t position ;

    if (wMaxLength == 0) {
        return NULL ;
    }

    if ( (pIoControl = CsIoGetIOC(filenum)) == NULL ) {
        return NULL ;
    }
                     
    if (pIoControl->eIoType != IO_FILE) {
        rCsMsgPut(CS_IOERR_GETS, "%s", pIoControl->pFileInfo->sFileName) ;
        return NULL ;
    }

    /*********************************************************************
     * If the file type is IO_FILE, the save the current file position
     *********************************************************************
     */
    if (pIoControl->eIoType == IO_FILE &&
        pIoControl->FileNo == IO_ARCS_CONFIG) {
        if( (fgetpos(pIoControl->Fp, &position)) ) {
            pIoControl->iError = ferror(pIoControl->Fp) ;
            rCsMsgPut(CS_IOERR_GETPOS, "%s %04X",
                pIoControl->pFileInfo->sFileName, pIoControl->iError) ;
            return NULL ;
        }

        pIoControl->position = position ;        
    }

    /*********************************************************************
     * Read max length from the requested file.  If an error occurs,
     * return NULL to our caller
     *********************************************************************
     */

    sBuffer[0] = NULL_CHAR ;
    sTempBuffer = fgets(sBuffer, wMaxLength,  pIoControl->Fp) ;

    if (sTempBuffer == NULL) {
        pIoControl->iEof = feof(pIoControl->Fp) ;
        pIoControl->iError = ferror(pIoControl->Fp);

        if(pIoControl->iError) {
            rCsMsgPut(CS_IOERR_IOERR, "%s", pIoControl->pFileInfo->sFileName) ;
        }

        return NULL ;
    }


    return sBuffer;
}
