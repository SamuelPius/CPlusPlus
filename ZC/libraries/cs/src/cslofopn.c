#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: CsLowFileOpen - ARCS file open
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*
*       RETCODE vCsLowFileOpen(
*           IO_CONTROL *pIoControl,     /* IO io control block           */
*           OPEN_MODE OpenMode,         /* I  open mode                  */
*           UWORD uwFlags               /* I  flags                      */
*       );           
*
*-  Description:
*       This function calls fopen to open a standard C stream.  The FILE
*       address is stored in pIoControl for subsequent operations.
*
*-  Algorithm:
*       IF OpenMode invalid THEN
*           CALL CsMsgPut CS_IOERR_INVALID_OPENMODE
*           RETURN
*       ENDIF
*
*       CALL fopen to open the file
*       Store FILE address in pIoControl
*
*-  Implicit Inputs:
*       None
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       The FILE address is place in pIoControl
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

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>

#if defined(ARCS_POSIX_1)
#include <fcntl.h>
#endif

#include "cs.h"                             /* CS definitions */
#include "csintrnl.h"                       /* CS internal definitions */
#include "csdib.h"                          /* Device Info Block definitions */

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

static const COMP_ID CompId = CS ;

extern CS_CVT *pCsCvt ;

#if defined(ARCS_POSIX_1)

void
vCsSetFileInheritance(
    int fd,
    BOOLEAN bInherit
){
    int iFlags = fcntl(fd,F_GETFD) ;

    if (iFlags >= 0)  {
        if (bInherit)  {
            iFlags &= ~FD_CLOEXEC ;     /* interitance enabled */
        }
        else  {
            iFlags |= FD_CLOEXEC ;      /* inheritance disabled */
        }
        while (fcntl(fd,F_SETFD,iFlags) < 0)  {
            if (errno == EINTR)  {
                continue ;
            }
            CS_LPRINTF("F_SETFD failed on fd %d errno %d\n",fd,errno) ;
            break ;
        }
    }
    else  {
        CS_LPRINTF("F_GETFD failed on fd %d errno %d\n",fd,errno) ;
    }
}

#endif


RETCODE
rCsLowFileOpen(
    IO_CONTROL *pIoControl,             /* IO io control block          */
    OPEN_MODE OpenMode,                 /* I  open mode                 */
    UWORD uwFlags                       /* I  flags                     */
){
    DIB     *pDIB ;                             /* -> device information */
    char *sOpenMode ;
    char pcOpenMode[8] ;
    RETCODE rc ;
    CS_DEF_FUNCNAME("rCsLowFileOpen") ;

    CSDEBUG_ENTER ;
    uwFlags++ ;                                 /* compiler quiet */
    /********************************************************************
     * validate open mode
     ********************************************************************
     */
    switch (___CSIO_OPEN_MODE(OpenMode)) {
        /****************************************************************
         * Opens for reading.  If the file does not exist, the fopen
         * will fail.
         ****************************************************************
         */
        case Read:
            sOpenMode = "r" ;
            break ;

        /****************************************************************
         * Opens a file for reading and writing.  If the file does not
         * exist, the open will fail
         ****************************************************************
         */
        case ReadWrite:
            sOpenMode = "r+" ;
            break ;

        /****************************************************************
         * Opens the file for append.  If the file does not exist it
         * will be created.
         ****************************************************************
         */
        case Append:
            sOpenMode = "a" ;
            break ;

        /****************************************************************
         * Opens the file for writing and reading.  If the file exist 
         * it's contents will be destroyed.
         ****************************************************************
         */
        case WriteRead:
            sOpenMode = "w+" ;
            break ;

        /****************************************************************
         * Opens the file for writing.  If the file exist, it's contents
         * will be destroyed.
         ****************************************************************
         */
        case Write:
        case WriteExclusive:
            sOpenMode = "w" ;
            break ;
    
        /****************************************************************
         * This should never occur.  If we should get to here, we have
         * a serious problem.
         ****************************************************************
         */

        default:
            rCsMsgPut(CS_IOERR_INVALID_OPENMODE, "%s",
                    pIoControl->pFileInfo->sFileName) ;
            CSDEBUG_EXITR(RETURN_CODE(CS_STATUS_ERROR,
                                        CS_REASON_UNSPECIFIED)) ;
    }

    if (pIoControl->FileNo == IO_ARCS_CONFIG) {
        sOpenMode = "r" ;
    }
    else if (pIoControl->FileNo == IO_ARCS_LOG) {
        sOpenMode = "w" ;
    }
    else  {
        strcpy(pcOpenMode,sOpenMode) ;      /* copy base mode */
        sOpenMode = pcOpenMode ;            /* point to temporary buffer */
        switch (___CSIO_OPEN_MODE_BINTEXT(OpenMode))  {
            default:                        /* the default */
            case Binary:  {                 /* is binary mode */
                strcat(sOpenMode,"b") ;     /* set binary flag for fopen */
                break ;
            }
            case Text:  {
                pIoControl->Flags.bText = 1 ;   /* remember text mode */
                break ;
            }
        }/*endswitch*/
#if 0
/*
 * this is supposed to cause a disk commit when a flush occurs.  for now
 * leave it disabled.
 */
#if defined(WNT)
        strcat(sOpenMode,"c") ;             /* enable commit processing */
#endif
#endif
    }

    pDIB = pIoControl->pvSystemSpecificImpureData = /* allocate a device */
        CS_CALLOC(sizeof (DIB)) ;               /* information block */
    if (pDIB == 0)  {                           /* if allocation failed */
        return(RETURN_CODE(CS_STATUS_ERROR,CS_IOERR_IOCONTROL_ALLOC)) ;
    }
    pIoControl->SystemSpecificImpureSize = sizeof (DIB) ;

    if((pIoControl->Fp = fopen(pIoControl->pFileInfo->sFileName,
        sOpenMode
#if defined(VMS)
        ,"shr=get","shr=del","shr=put","shr=upd"
#endif
        )) == NULL) {
#if !defined(VMS)
        rc = SERVSTAT_TO_RETCODE(errno) ;
#else
        rc = rCsErrnoToRetCode(errno) ;
#endif
    }
    else {
#if defined(ARCS_POSIX_1)
        pIoControl->Fd = fileno(pIoControl->Fp) ;
        vCsSetFileInheritance(pIoControl->Fd,pCsCvt->csflags1.bFileInherit) ;
#endif
        rc = CS_RETCODE_SUCCESS ;
    }

    return(rc) ;
}

void
vCsFileInheritance(
    BOOLEAN bInherit            /* T=handes inherited, F=not inherited */
){

    pCsCvt->csflags1.bFileInherit = bInherit ;
}
