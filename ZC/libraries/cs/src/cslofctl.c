#ifdef PVCS_PROLOG
/******************************************************************************
*                           Copyright (C) TransCore 2004
*
*******************************************************************************
* MODULE SPECIFICATION
*   %PCMS_HEADER_SUBSTITUTION_START%
* Name:
*   %PID%
*   %PM%
* Revision:
*   %PR%
* Revision Date/Time:
*   %PRT%
* Status:
*   %PS%
* System:
*   %PP%
*
* Description:
*   %PD%
*
* Related Change Documents:
* %PIRC%
*
* MODIFICATIONS
* %PL%
* %PCMS_HEADER_SUBSTITUTION_END%
******************************************************************************/
#endif
#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: CsLowFileControl - ARCS file control
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*
*       RETCODE CsLowFileControl (
*           IO_CONTROL *pIoControl,     /* IO IO control block          */
*           UWORD      uwFunctionCode,  /* I  control operation         */
*           ULONGWORD  ulArg,           /* I  argument value */
*           void       *pvArg,          /* IO -> argument */
*       );
*
*-  Description:
*       This function performs function on ARCS files of type IO_FILE.
*
*-  Algorithm:
*       IF the I/O control function is in the file independant range THEN
*           CALL rCsFileIndependentControl WITH the function code and
*               parameters to handle the function.
*       ENDIF.
*       CASE pIoControl
*           Clearerr
*               CALL clearerr
*               Reset eof and error indicators in IO_CONTROL block
*               RETURN 
*
*           Rewind
*               CALL rewind
*               RETURN
*
*           Seek
*               CALL fseek
*               IF error THEN
*                   Write error message CS_IO_ERR_SEEK_FAILURE
*                   RETURN CS_STATUS_ERROR and CS_IO_ERR_SEEK_FAILURE
*               ELSE
*                   Reset eof indicator in IO_CONTROL block.
*               ENDIF.
*
*           Default:
*
*       ENDCASE.
*
*-  Implicit Inputs:
*       Common Services CVT
*              
*-  Implicit Outputs:
*       None
*              
*-  Return Values:
*       CS_IOERR_SEEK_FAILURE
*              
*-  Messages Generated:
*       CS_IOERR_SEEK_FAILURE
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
*       This function is internal to Common Services and is to
*       be called only from CsIoControl.
*              
*-  Notes:
*       None
*
*+  Revision History:
*   
**************************************************************************
#endif

#include "cs.h"
#include "csintrnl.h"
#if defined(NOS)
#include <dos.h>
#endif

#if defined(__linux__)
#include <stdint.h>
#include <unistd.h>
#endif

#include <errno.h>

#if defined(CS_N_ENOSYS_RETRIES)
#define ENOSYS_RESET n_enosys = CS_N_ENOSYS_RETRIES
#define ENOSYS_DECL int ENOSYS_RESET 
#define ENOSYS_CHECK if (errno == ENOSYS) { if (--n_enosys >= 0) continue ; }
#else
#define ENOSYS_RESET
#define ENOSYS_DECL
#define ENOSYS_CHECK
#endif

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

RETCODE
rCsLowFileControl (
    IO_CONTROL *pIoControl,             /* IO IO control block          */
    UWORD      uwFunctionCode,          /* I  control operation         */
    ULONGWORD  ulArg,                   /* I  argument value */
    void       *pvArg                   /* IO -> argument */
){
    LONGWORD lSavedPosition;

    if (uwFunctionCode > CSIOCTL_DEPENDENT_FUNCTIONS)  {
        return(rCsFileIndependentControl(
            pIoControl,                     /* IO control block */
            uwFunctionCode,                 /* control operation */
            ulArg,                          /* Argument value */
            pvArg                           /* Argument pointer */
            )) ;
    }
    switch (CSIOCTL_CVT_FUNC(CSIOCTL_DEC_FUNC(uwFunctionCode))) {

        case CSIOCTL_REWIND:  {
            rewind(pIoControl->Fp) ;
            pIoControl->iError = 0 ;
            pvArg = (void *)SEEK_SET ;
            ulArg = 0 ;
            /* fall through. */
#if defined __has_attribute
#  if __has_attribute(fallthrough)
            __attribute__ ((fallthrough));
#  endif
#endif
        }
        case CSIOCTL_SEEK:  {
            ENOSYS_DECL ;
            while (fseek(pIoControl->Fp, ulArg, (intptr_t)pvArg) != 0) {
                if (errno == EINTR)  {
                    continue ;
                }
                ENOSYS_CHECK ;
                return(SERVSTAT_TO_RETCODE(errno)) ;
            }

            pIoControl->iEof = FALSE ;
            break ;
        }

        case CSIOCTL_CLEARERR:  {
            clearerr(pIoControl->Fp) ;
            pIoControl->iEof = FALSE ;
            pIoControl->iError = 0 ;
            break ;
        }

        case CSIOCTL_SIZE:  {
            ENOSYS_DECL ;
            while ((lSavedPosition=ftell(pIoControl->Fp)) == -1)  {
                if (errno == EINTR)  {
                    continue ;
                }
                ENOSYS_CHECK ;
                return(SERVSTAT_TO_RETCODE(errno)) ;
            }

            ENOSYS_RESET ;
            while (fseek(pIoControl->Fp, 0, SEEK_END) != 0)  {
                if (errno == EINTR)  {
                    continue ;
                }
                ENOSYS_CHECK ;
                return(SERVSTAT_TO_RETCODE(errno)) ;
            }

            ENOSYS_RESET ;
            while ((*(LONGWORD *)pvArg = ftell(pIoControl->Fp)) == -1)  {
                if (errno == EINTR)  {
                    continue ;
                }
                ENOSYS_CHECK ;
                return(SERVSTAT_TO_RETCODE(errno)) ;
            }
            
            ENOSYS_RESET ;
            while (fseek(pIoControl->Fp, lSavedPosition, SEEK_SET) != 0) {
                if (errno == EINTR)  {
                    continue ;
                }
                ENOSYS_CHECK ;
                return(SERVSTAT_TO_RETCODE(errno)) ;
            }
            
            break ;
        }

        case CSIOCTL_FLUSH:  {
            ENOSYS_DECL ;
            while (fflush(pIoControl->Fp) != 0)  {
                if (errno == EINTR)  {
                    continue ;
                }
                ENOSYS_CHECK ;
                return(SERVSTAT_TO_RETCODE(errno)) ;
            }


#if defined(NOS)
            /*
             *  Flush DOS buffers.
             */
            _BX = fileno(pIoControl->Fp) ;
            _AH = 0x68 ;
            geninterrupt(0x21);
#endif
            break ;
        }

        case CSIOCTL_COMMIT_FILE:  {
            ENOSYS_DECL ;
#if defined(__QNX4__) || defined(__linux__)
#if defined(DEBUG)
            CS_LPRINTF("Syncing %s fd %d\n",
                pIoControl->pFileInfo->sFileName,fileno(pIoControl->Fp)) ;
#endif
            while (fdatasync(fileno(pIoControl->Fp)) != 0)  {
                if (errno == EINTR)  {
                    continue ;
                }
                ENOSYS_CHECK ;
                return(SERVSTAT_TO_RETCODE(errno)) ;
            }
#endif            
            break ;
        }

        case CSIOCTL_POSITION:  {
            ENOSYS_DECL ;
            /* 
             * if this is a set then
             */
            if ( uwFunctionCode&1 ) { 
                while (fseek(pIoControl->Fp, *( LONGWORD *)pvArg,
                    (int)ulArg) != 0) {
                    if (errno == EINTR)  {
                        continue ;
                    }
                    ENOSYS_CHECK ;
                    return(SERVSTAT_TO_RETCODE(errno)) ;
                }
                pIoControl->iEof = FALSE ;
            }
            else {
                /* 
                 * this is a get function
                 */
                while (( *(LONGWORD *)pvArg = ftell(pIoControl->Fp)) == -1)  {
                    if (errno == EINTR)  {
                        continue ;
                    }
                    ENOSYS_CHECK ;
                    return(SERVSTAT_TO_RETCODE(errno)) ;
                }

            }

            break ;
        }

        default:  {
            break ;
        }
    }

    return(CS_RETCODE_SUCCESS) ;

}
