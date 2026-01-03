/* CSLOPOPN.C - Low-level pipe open routine. */

#include "cs.h"
#include "csintrnl.h"
#include "csdib.h"
#include <string.h>

#if defined(WNT)
#include <windows.h>
#include "csntio.h"
#endif

#if defined(VMS)
#include <psldef.h>
#include <descrip.h>
#endif

#if defined(ARCS_POSIX_1)
#include <unistd.h>
#include <errno.h>
#endif

RETCODE
rCsLowPipeOpen(
    IO_CONTROL *pIoControl,             /* IO io control block          */
    OPEN_MODE OpenMode,                 /* I  open mode                 */
    UWORD uwFlags                       /* I  flags                     */
){
    DIB     *pDIB ;                             /* -> device information */

    uwFlags++ ;
    pIoControl->Flags.bIsPipe = TRUE ;  /* remember its a pipe */

    pDIB = pIoControl->pvSystemSpecificImpureData = /* allocate a DIB */
        CS_CALLOC(sizeof (DIB)) ;
    if (pDIB == 0)  {                           /* if allocation failed */
        OpenMode++ ;                            /* compiler quiet */
        uwFlags++ ;                             /* compiler quiet */
        return( RETURN_CODE( CS_STATUS_ERROR,   /* return error status */
                CS_REASON_INSUF_MEMORY ) ) ;
    }
    pIoControl->SystemSpecificImpureSize = sizeof (DIB) ;
    pDIB->IOPB.bBlocking = FALSE ;          /* default to non-blocking I/O */

#if defined(WNT)
    {
    SECURITY_ATTRIBUTES SecAttr ;
    char    sPipeName[256] ;

    pDIB->IOPB.ReadBuf.uwAllocated = CS_UIO_READ_SIZE ; /* set read buf size */

    memset(&SecAttr,0,sizeof SecAttr) ;
    SecAttr.nLength = sizeof SecAttr ;
    SecAttr.bInheritHandle = FALSE ;                    /* inheritable */

    if (pIoControl->pFileInfo->sFileName[0] == 0)  {    /* anonymous pipe */
        pIoControl->Flags.bNoOverlapped = TRUE ;        /* no overlapped I/O */
        if (!CreatePipe(&pIoControl->hRead,&pIoControl->hWrite,&SecAttr,0))  {
            return(SERVSTAT_TO_RETCODE(GetLastError())) ;
        }
    }
    else  {
        strcpy(sPipeName,"\\\\.\\pipe\\") ;
        strcat(sPipeName,pIoControl->pFileInfo->sFileName) ;
        pIoControl->hRead = CreateNamedPipe(
            sPipeName,PIPE_ACCESS_DUPLEX|FILE_FLAG_OVERLAPPED,
            PIPE_TYPE_MESSAGE|PIPE_READMODE_MESSAGE,1,0,0,INFINITE,NULL) ;
        if (pIoControl->hRead == INVALID_HANDLE_VALUE)  {
            return(SERVSTAT_TO_RETCODE(GetLastError())) ;
        }
        pIoControl->hWrite = pIoControl->hRead ;
    }
    return(rCsNtOpenHandle(pIoControl,(HANDLE)-1)) ;
    }
#define GENERATED

#endif

#if defined(VMS)
    {
        SERVSTAT    Status ;
        struct dsc$descriptor NameDesc ;
        struct dsc$descriptor *pNameDesc ;

        pDIB->uwFlags = IO_MBX_DEVICE ;
        if (pIoControl->pFileInfo->sFileName[0] != 0)  {
            NameDesc.dsc$a_pointer = pIoControl->pFileInfo->sFileName ;
            NameDesc.dsc$w_length = strlen(NameDesc.dsc$a_pointer) ;
            NameDesc.dsc$b_dtype = 0 ;
            NameDesc.dsc$b_class = 0 ;
            pNameDesc = &NameDesc ;
        }
        else  {
            pNameDesc = NULL ;
        }
        Status = sys$crembx(
            0,                  /* prmflg */
            &pDIB->uwChannel,   /* channel */
            256,2560,           /* maxmsg, bufquo */
            0xfc00,             /* S:RWED, O:RWED, G:RE, W */
            PSL$C_USER,         /* acmode */
            pNameDesc
            ) ;
        return(SERVSTAT_TO_RETCODE(Status)) ;
    }
#define GENERATED

#endif

#if !defined(GENERATED) && defined(CS_UNIX_IO)
    {
        int Fd[2] ;

        while (pipe(Fd) == -1)  {
            if (errno != EINTR)  {
                return(SERVSTAT_TO_RETCODE(errno)) ;
            }
        }
        pIoControl->ReadFd = Fd[0] ;
        pIoControl->WriteFd = Fd[1] ;
        return(rCsUnixOpenHandle(pIoControl,-1)) ;
    }
#endif

}
