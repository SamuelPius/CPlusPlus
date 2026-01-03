#ifdef FILE_PROLOG
**************************************************************************
*-  File: cslowdir.c - CS low level directory routines
**************************************************************************
*
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved
*
*-  Description:
*       This file contains all ARCS low level directory functions.
*       
*+  Contents:
*       INTERNAL rCsLowDirOpen - low level directory open.
*       INTERNAL rCsLowDirClose - low level directory close.
*       INTERNAL rCsLowDirRead - low level directory read.
*
***********************************************************************
#endif

#include "cs.h"
#include "csintrnl.h"                       /* CS internal definitions */
#include <string.h>
#if defined(ARCS_POSIX_1)
#include <dirent.h>
#include <errno.h>
#if !defined(EOK)
/* linux does not define EOK??? */
#define EOK 0
#endif
#endif

extern CS_CVT *pCsCvt ;

#if defined(WNT)

typedef struct  {
    BOOLEAN bNotFirst ;         /* FALSE on first read call */
    HANDLE  hFind ;
    WIN32_FIND_DATA FindData ;
    char    sWildName[1+2] ;    /* trailing NUL + "\*" */
} CS_WNT_DIR_INFO ;
typedef CS_WNT_DIR_INFO DIR ;

#endif

#if defined(VMS)

#include <rms.h>

typedef struct  {
    struct FAB fab ;
    struct NAM nam ;
    char sFileName[NAM$C_MAXRSS+1] ;
    char sResultName[NAM$C_MAXRSS+1] ;
    char sExpandedName[NAM$C_MAXRSS+1] ;
} CS_VMS_DIR_INFO ;
typedef CS_VMS_DIR_INFO DIR ;

#endif

#define CompId CS

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: CsLowDirOpen - ARCS file open
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "csintrnl.h"
*
*       RETCODE vCsLowDirOpen(
*           IO_CONTROL *pIoControl,     /* IO io control block           */
*           OPEN_MODE OpenMode,         /* I  open mode                  */
*           UWORD uwFlags               /* I  flags                      */
*       );           
*
*-  Description:
*       This function calls opendir to open a directory.  The DIR
*       address is stored in pIoControl for subsequent operations.
*
*-  Algorithm:
*       IF OpenMode invalid THEN
*           CALL CsMsgPut CS_IOERR_INVALID_OPENMODE
*           RETURN
*       ENDIF
*
*       CALL opendir to open the file
*       Store DIR address in pIoControl
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       The DIR address is place in pIoControl
*              
*-  Messages Generated:
*       CS_IOERR_INVALID_OPENMODE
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
*       This function is internal to common services and is called
*       only from CsIoOpen.
*              
*-  Notes:
*       None
*
*+  Revision History:
*   
**************************************************************************
#endif

RETCODE
rCsLowDirOpen(
    IO_CONTROL *pIoControl,             /* IO io control block          */
    OPEN_MODE OpenMode,                 /* I  open mode                 */
    UWORD uwFlags                       /* I  flags                     */
){
    DIR  *pDir ;                        /* -> directory information */
    CS_DEF_FUNCNAME("rCsLowDirOpen") ;
#if defined(VMS)
    SERVSTAT Status ;
#endif

    CSDEBUG_ENTER ;
    uwFlags++ ;                                 /* compiler quiet */
    /********************************************************************
     * validate open mode
     ********************************************************************
     */
    switch (OpenMode) {
        /****************************************************************
         * Opens for reading.  If the directory does not exist, the 
         * opendir will fail.
         ****************************************************************
         */
        case Read:
            break ;
    
        /****************************************************************
         * This should never occur.  If we should get to here, the caller
         * doesn't know he is using a directory open. Inform him.
         ****************************************************************
         */

        default:
            rCsMsgPut(CS_IOERR_INVALID_OPENMODE, "%s",
                    pIoControl->pFileInfo->sFileName) ;
            CSDEBUG_EXITR(RETURN_CODE(CS_STATUS_ERROR,
                                        CS_REASON_UNSPECIFIED)) ;
    }

#if defined(ARCS_POSIX_1)
    pDir = opendir(pIoControl->pFileInfo->sFileName ) ;
    if ( pDir == NULL ) {
        CSDEBUG_EXITR(RETURN_CODE(CS_STATUS_ERROR, CS_REASON_UNSPECIFIED)) ;
    }
#endif

#if defined(WNT)
    pDir = CS_CALLOC(sizeof *pDir+strlen(pIoControl->pFileInfo->sFileName)) ;
    if (pDir == NULL)  {
        return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_INSUF_MEMORY)) ;
    }
    strcpy(pDir->sWildName,pIoControl->pFileInfo->sFileName) ;
    strcat(pDir->sWildName,"\\*") ;  /* select all files in directory */
    pDir->hFind = FindFirstFile(pDir->sWildName,&pDir->FindData) ;
    if (pDir->hFind == INVALID_HANDLE_VALUE)  { /* sorry - no matches */
        CS_FREE(pDir) ;
        return(SERVSTAT_TO_RETCODE(GetLastError())) ;
    }
#endif

#if defined(VMS)
    pDir = CS_CALLOC(sizeof *pDir) ;
    if (pDir == NULL)  {
        return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_INSUF_MEMORY)) ;
    }
    pDir->fab.fab$b_bid = FAB$C_BID ;
    pDir->fab.fab$b_bln = FAB$C_BLN ;
    pDir->nam.nam$b_bid = NAM$C_BID ;
    pDir->nam.nam$b_bln = NAM$C_BLN ;
    pDir->fab.fab$l_nam = &pDir->nam ;  /* associate NAM with FAB */
    strcpy(pDir->sFileName,pIoControl->pFileInfo->sFileName) ;
    strcat(pDir->sFileName,"*.*;") ;    /* most recent version only */
    pDir->fab.fab$b_fns = strlen(pDir->sFileName) ;
    pDir->fab.fab$l_fna = pDir->sFileName ;
    pDir->nam.nam$b_rss = sizeof pDir->sResultName-1 ;
    pDir->nam.nam$l_rsa = pDir->sResultName ;
    pDir->nam.nam$b_ess = sizeof pDir->sExpandedName-1 ;
    pDir->nam.nam$l_esa = pDir->sExpandedName ;
    Status = sys$parse(&pDir->fab) ;    /* parse the file spec */
    if (!(Status&1))  {
        CS_FREE(pDir) ;
        return(SERVSTAT_TO_RETCODE(Status)) ;
    }
#endif

    else {
        pIoControl->pvSystemSpecificImpureData = ( void * ) pDir ;
        CSDEBUG_EXITR(CS_RETCODE_SUCCESS) ;
    }

}

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: CsLowDirClose - ARCS low level Directory close
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "csintrnl.h"
*
*       RETCODE CsLowDirClose(
*           IO_CONTROL *pIoControl
*       );
*
*-  Description:
*       This function closes an ARCS directory.
*
*-  Algorithm:
*       CALL closedir to close the ARCS directory
*
*       IF no error THEN
*           return CS_RC_SUCCESS, CS_RC_SUCCESS
*       ELSE
*           Call CsMsgPut to write message CS_IOERR_CLOSE
*           return CS_RC_ERROR, CS_IOERR_CLOSE;
*       ENDIF.
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       CS_IOERR_CLOSE
*       CS_REASON_UNSPECIFIED
*              
*-  Messages Generated:
*       CS_IOERR_CLOSE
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
*       This function is internal to common services and is called
*       only from CsIoClose.
*              
*-  Notes:
*       None
*
*+  Revision History:
*   
**************************************************************************
#endif

RETCODE
rCsLowDirClose(
    IO_CONTROL *pIoControl
){
     DIR  *pDir ;                        /* -> directory information */
        
     pDir = ( DIR * ) pIoControl->pvSystemSpecificImpureData ;

#if defined(ARCS_POSIX_1)
    /*
     * we did not allocate this data, and closedir freed it, so make
     * sure to "detach" it from the I/O control block.
     */
    pIoControl->pvSystemSpecificImpureData = NULL ;
#endif
    /*******************************************************************
     * Call closedir to close the actual directory
     *******************************************************************
     */
#if defined(ARCS_POSIX_1)
    if ( !(closedir(pDir)) ) {
#endif
#if defined(WNT)
    if (FindClose(pDir->hFind))  {
#endif
#if defined(VMS)
    /*
     * there might be a latent channel in the FAB - to get rid of it, do
     * a $PARSE on an empty filespec.  this seems wierd, but somewhere
     * (I don't remember where) this is documented.
     */
    pDir->fab.fab$b_fns = 0 ;       /* zero length file name */
    sys$parse(&pDir->fab) ;         /* close latent channel if any */

    if (pDir != NULL)  {            /* dummy if */
#endif
        return CS_RETCODE_SUCCESS;
    }

    /*******************************************************************
     * An error occured during the close.  Make a note of it in the
     * log and notify the caller
     *******************************************************************
     */
    else {
        rCsMsgPut(CS_IOERR_CLOSE, "%d", pIoControl->FileNo);
        return RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_CLOSE);
    }
}

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsLowDirRead - ARCS low level directory read
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "csintrnl.h"
*
*       RETCODE rCsLowDirRead(
*           P_VOID pvBuffer,            /* O  buffer read data is stored   */
*           size_t size,                /* I  number of bytes in item      */
*           size_t icount,              /* I  number of items to read      */
*           size_t *ocount,             /* O  number of items read         */ 
*           IO_CONTROL *pIoControl      /* IO pointer to IO_CONTROL        */
*       );
*
*-  Description:
*       This function reads upto "count" items of "size" bytes from
*       the arcs directory. CsIoEof or CsIoError should be called to determine
*       if an end of file condition or an error occured if the read failed.
*
*-  Algorithm:
*       Set the event flag specified in the DIB.
*       Read "count" items of "size" from ARCS file
*       If "count" items not read THEN
*           CALL feof and store return in pIoControl
*           CALL ferror and store return in pIoControl
*           Return_code CS_STATUS_ERROR, count_of_items_read
*       ELSE
*           Return_code CS_STATUS_SUCCESS, count_of_items_read
*       ENDIF.
*
*       RETURN Return_code to caller
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       CS_STATUS_SUCCESS
*       CS_STATUS_ERROR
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
*       This function is internal to common services and is called
*       only from CsIoRead.
*              
*-  Notes:
*       None
*
*+  Revision History:
*   
**************************************************************************
#endif

RETCODE
rCsLowDirRead(
    P_VOID pvBuffer,                    /* O  buffer read data is stored   */
    size_t size,                        /* I  number of bytes in item      */
    size_t icount,                      /* I  number of items to read      */
    size_t *ocount,                     /* O  number of items read         */
    IO_CONTROL *pIoControl              /* IO pointer to IO_CONTROL        */
){
    DIR  *pDir ;                        /* -> directory information */
#if defined(ARCS_POSIX_1)
    struct dirent *pDirent ;            /* -> directory entry */
#endif
#if defined(VMS)
    SERVSTAT Status ;
    char    *sName ;
    char    *s ;
#endif
  
    pDir = ( DIR * ) pIoControl->pvSystemSpecificImpureData ;
  
#if defined(ARCS_POSIX_1)
    /*
     * we need to set errno to O.K, so on the subsequent read we
     * can determine if we had an error or eof. If readdir is at
     * end of the directory errno will be unchanged and pDirent 
     * will be NULL. ( Qnx Library reference ) 
     */
    errno = EOK ;

   
    /* 
     * issue the read to read the directory entry
     */
    pDirent = readdir ( pDir ) ;

    /*
     * if the readdir fails send back the errno
     */
    if ( pDirent  == NULL ) {
       if ( errno == EOK ) { 
           pIoControl->iEof = TRUE ;
           pIoControl->iError = 0 ;
           return RETURN_CODE(CS_STATUS_ERROR, CS_REASON_EOF);
       }
       else {
           return(SERVSTAT_TO_RETCODE(errno));     /* tell what happened */ 
       }
    }
    else {
        /*
         * readdir successful see if it will fit in the 
         * buffer 
         */
        *ocount = strlen ( pDirent->d_name ) ;
        if ( ( *ocount ) >= ( size * icount)) {
            return RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INVALID_BUFFER);
        }
        else {
            strcpy ( (char *) pvBuffer, pDirent->d_name ) ;
            return CS_RETCODE_SUCCESS;
        }
    }
#endif  /* ARCS_POSIX_1 */

#if defined(VMS)
    Status = sys$search(&pDir->fab) ;   /* do the next search */
    if (!(Status&1))  {                 /* something's wrong */
        if (Status == RMS$_NMF)  {      /* No More Files - good end */
           pIoControl->iEof = TRUE ;
           pIoControl->iError = 0 ;
           return RETURN_CODE(CS_STATUS_ERROR, CS_REASON_EOF);
        }
        return(SERVSTAT_TO_RETCODE(Status)) ;   /* map the error */
    }
    /*
     * at this point, we have another match in nam.nam$l_rsa for length
     * nam.nam$b_rsl.  what we want to deliver to our caller are the
     * characters between the last ']' and the ';'.
     */
    sName = pDir->nam.nam$l_rsa ;
    sName[pDir->nam.nam$b_rsl] = 0 ;    /* terminate string */
    s = strrchr(sName,']') ;            /* find trailing ']' */
    if (s != NULL)  {                   /* found it */
        sName = s+1 ;                   /* start of actual file name */
        s = strchr(sName,';') ;         /* look for ';' */
        if (s != NULL)  {
            /*
             * now find out if this is going to fit in the user-specified
             * read buffer.
             */
            *ocount = s-sName ;         /* set the length */
            if ( ( *ocount ) >= ( size * icount)) {
                return RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INVALID_BUFFER);
            }
            else {
                strncpy ( (char *) pvBuffer,sName,*ocount) ;
                ((char *)pvBuffer)[*ocount] = 0 ;   /* store terminator */
                return CS_RETCODE_SUCCESS;
            }
        }
    }
    return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_UNEXPECTED_IOERR)) ;

#endif  /* VMS */
        
#if defined(WNT)

    if (pDir->bNotFirst)  {             /* need to find the next file */
        if (!FindNextFile(pDir->hFind,&pDir->FindData))  {  /* none there */
           pIoControl->iEof = TRUE ;
           pIoControl->iError = 0 ;
           return RETURN_CODE(CS_STATUS_ERROR, CS_REASON_EOF);
        }
    }
    else  {                             /* first shot - already have name */
        pDir->bNotFirst = TRUE ;        /* do FindNextFile next time */
    }
    /*
     * if we got this far, then we have a file name to check against read
     * buffer size and return to caller.
     */
    *ocount = strlen ( pDir->FindData.cFileName ) ;
    if ( ( *ocount ) >= ( size * icount)) {
        return RETURN_CODE(CS_STATUS_ERROR, CS_REASON_INVALID_BUFFER);
    }
    else {
        strcpy ( (char *) pvBuffer, pDir->FindData.cFileName ) ;
        return CS_RETCODE_SUCCESS;
    }
#endif

}
