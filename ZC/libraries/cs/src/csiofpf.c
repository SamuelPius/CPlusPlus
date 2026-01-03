#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsIoFPrintf - ARCS formatted write
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*
*       RETCODE rCsIoFPrintf(           /* I ARCS file number           */
*           CS_FILE filenum,            /* I formatting  string         */
*           const CHAR *sFormat,        /* I variable argument list     */
*           ...
*       );
*
*-  Description:
*       This function formats and writes a series of characters and
*       values to CS_FILE
*
*-  Algorithm:
*       CALL vsprintf to format buffer
*       CALL csIoWrite to write buffer
*       RETURN number of bytes written to caller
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
*       Number of characters written.
*              
*-  Messages Generated:
*       None.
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

#include <stdarg.h>
#include <string.h>

#include "cs.h"
#include "csintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

RETCODE
rCsIoFPrintf(
    CS_FILE filenum,                    /* I ARCS file number           */
    const CHAR *sFormat,                /* I formatting  string         */
    ...                                 /* I variable argument list     */
){

    CHAR sBuffer[CS_SIZE_TEMPBUFF];
    va_list marker;
    int numchars;
    size_t ocount;

    va_start(marker, sFormat);
    numchars = vsprintf(sBuffer, sFormat, marker);
    va_end(marker);
                                                     
    return (rCsIoWrite(sBuffer, numchars, 1, &ocount, filenum));

}
