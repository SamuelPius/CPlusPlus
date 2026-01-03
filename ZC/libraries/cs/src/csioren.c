#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:rCsIoRename - Renames a File.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All rights reserved.
*
*+  Calling Convention:
*       #include "cs.h"
*
*       RETCODE
*       rCsIoRename(
*           CHAR *pcSrc ,
*           CHAR *pcTgt
*       )
*
*-  Description: Renames a Filename, from oldfilename to newfilename.
***************************************************************************
#endif

#include "cs.h"
#include "csintrnl.h"
#include <errno.h>

RETCODE
rCsIoRename(
    CHAR *sFrom,
    CHAR *sTo
){
    while (rename(sFrom,sTo) != 0)  {
        if (errno == EINTR)  {
            continue ;
        }
        return(SERVSTAT_TO_RETCODE(errno)) ;
    }
    return(CS_RETCODE_SUCCESS) ;
}  /* end rCsIoRename */
