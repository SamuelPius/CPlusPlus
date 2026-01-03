#ifdef FILE_PROLOG
**************************************************************************
*- File: csioerr.c
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved
*
*-      Description:
*       This file contains file information retrieval functions
*
*-      Contents:
*       EXTFUNC iCsIoFEof   -  returns indicator if file at eof
*       EXTFUNC iCsIoFerror -  returns error error on file.
*      
**************************************************************************
#endif

#include "cs.h"
#include "csintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;



#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: iCsIoFEof - Test for end of ARCS file.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*
*       int iCsIoFEof(
*           CS_FILE filenum             /* I ARCS file number           */
*       );
*
*-  Description:
*       This function tests for end of file on a ARCS file.
*
*-  Algorithm:
*       CALL CsIoGetIOC to retrieve IO_CONTROL
*
*       IF NULL returned THEN
*           RETURN TRUE
*       ELSE
*           Return eof value from IO_CONTROL
*       ENDIF.
*
*-  Implicit Inputs:
*       IO_CONTROL table
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       Zero if not end of file
*       Non-zero if end of file.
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

int
iCsIoFEof(
    CS_FILE filenum                     /* I ARCS file number           */
){

    IO_CONTROL *pIoControl ;

    if ( !(pIoControl = CsIoGetIOC(filenum)) ) {
        return TRUE ;
    }
    else {
        return pIoControl->iEof ;
    }

}


#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name: iCsIoFError - Retrieve ARCS file error
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*
*       int iCsIoFError(
*           CS_FILE filenum             /* I ARCS file number           */
*       );
*
*-  Description:
*       This function tests for an error on an ARCS file.
*
*-  Algorithm:
*       CALL CsIoGetIOC to retrieve IO_CONTROL block
*
*       IF NULL returned THEN
*           RETURN TRUE
*       ELSE
*           Return error value from IO_CONTROL
*       ENDIF.
*
*-  Implicit Inputs:
*       IO_CONTROL table.
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       Zero if error on ARCS file
*       Non-Zero if no error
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

int
iCsIoFError(
    CS_FILE filenum                     /* I ARCS file number           */
){

    IO_CONTROL *pIoControl ;

    if ( !(pIoControl = CsIoGetIOC(filenum)) ) {
        return TRUE ;
    }
    else {
        return pIoControl->iError ;
    }

}

