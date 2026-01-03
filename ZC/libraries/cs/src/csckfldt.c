#ifdef EXTERNAL_PROLOG 
***************************************************************************
*-  Name:  rCsGetFileCreateTime - Get the time the file was created Time 
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*       #include    "csintrnl.h"
*+
*   RETCODE
*   rCsGetFileCreateTime(
*       CHAR    *sFileName, /* I  -> FileName */
*       time_t  *pTimeData2 /* I  -> TimeData */
*   )  ;
*
*-  Description:
*   This function is used to get the modified time of the file.
*       If the file is not found then a return value of CS_WARNING
*       with reason CS_SYSCALL_ENOENT. Any other errno produces 
*       CS_ERROR with reason CS_SYSCALL_UNKNOWN.
*
*-  Algorithm:
*
*-  Implicit Inputs:
*
*-  Implicit Outputs:
*
*-  Return Values:
*       NONE
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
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
*
***************************************************************************
#endif

#if defined(VMS)
#include <stat.h>
#else
#include <sys/stat.h>
#endif
#include "cs.h"
#include "csintrnl.h"
#include <errno.h>

RETCODE
rCsGetFileCreateTime(
    CHAR    *sFileName,                         /* I  -> FileName */
    time_t  *pTimeData                          /* I  -> TimeData */
){
    struct stat buf ;
    CHAR        *sTargetFileName ;
    UWORD       uwIoType ; 

    *pTimeData = 0 ;
    /*
     * if The translate fails then the targetfile name will
     * be the filename passed into the function. Therefore the
     * RC is not checked.
     */
    rCsTranslateFileName( sFileName,&sTargetFileName, &uwIoType ) ;
    if (stat( sTargetFileName, &buf) == 0 ) {   /* if stat worked */
        *pTimeData = buf.st_mtime ;             /* yield modification time */
        return(CS_RETCODE_SUCCESS) ;
    }
    else {                                      /* stat failed */
        return(SERVSTAT_TO_RETCODE(errno)) ;    /* say why */
    }
}
