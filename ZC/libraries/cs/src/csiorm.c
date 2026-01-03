#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:rCsIoRemove - Delete a File.
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All rights reserved.
*
*+  Calling Convention:
*       #include "cs.h"
*
*       RETCODE
*       rCsIoRemove(
*           CHAR *pcName
*       )
*
*-  Description: Deletes Filename.
***************************************************************************
#endif

#include "cs.h"
#include "csintrnl.h"
#include <errno.h>

RETCODE
rCsIoRemove(
    CHAR *sName
){
    while (remove(sName) != 0)  {
        if (errno == EINTR)  {
            continue ;
        }
#if !defined(VMS)
        return(SERVSTAT_TO_RETCODE(errno)) ;
#else
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_UNSPECIFIED)) ;
#endif
    }
    return(CS_RETCODE_SUCCESS) ;
}  /* end rCsIoRemove */
