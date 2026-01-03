#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name: rCsSystemProcess
***************************************************************************
*   Copyright (c) 1991, 2000 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include "cs.h"
*
*       RETCODE
*       rCsSystemProcess (
*           const CHAR *sProcessName,    /* process name                 */
*           CHAR *sControl,              /* format control               */
*           ...                          /* vaarg list                   */
*       );
*
*-  Description:
*       This function submits a command to the operating system.  The
*       parameters are passed in a "printf" style and are formatted
*       into a command line with sProcessName.
*
*-  Algorithm:
*
*-  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*       None
*
*-  Return Values:
*       CS_SYSCALL_ENOENT
*       CS_SYSCALL_ENOMEM
*       CS_SYSCALL_E2BIG
*       CS_SYSCALL_ENOEXEC
*       CS_SYSCALL_UNKNOWN
*       CS_SYSCALL_CMDERR
*
*-  Messages Generated:
*       CS_STATUS_ERROR CS_SYSCALL_ENOENT
*       CS_STATUS_ERROR CS_SYSCALL_ENOMEM
*       CS_STATUS_ERROR CS_SYSCALL_E2BIG
*       CS_STATUS_ERROR CS_SYSCALL_ENOEXEC
*       CS_STATUS_ERROR CS_SYSCALL_UNKNOWN
*       CS_STATUS_ERROR CS_SYSCALL_CMDERR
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
*       For VAX VMS platforms, uses the run-time library function
*       LIB$SPAWN().
*
*-  Notes:
*       For VAX VMS platforms, the run-time library function LIB$SPAWN() is
*       used with the CLI$M_TRUSTED bit is set in order to allow CAPTIVE
*       users to spawn a subprocess.  This could not be accomplished with
*       the C run-time library function system().
*
*+  Revision History:
*       31-Jan-1995 - M.Ginsburg
*           Revised VMS section to use LIB$SPAWN system run-time library
*           function with the TRUSTED bit rather than the C Run-Time
*           Library system() function.  This was necessary for VMS V6.x+
*           where spawns by non-TRUSTED "captive" users are restricted
*           Using LIB$SPAWN was necessary because there is no way to
*           specify TRUSTED in the system() function call.
*
*       20-Sep-1996 - S. Freyder
*           Make return code be either a spawn error, or if no spawn error,
*           make it the completion status of the spawned command.
*
*       2000/06/13 - J.Boucher  CSMH PTR 21
*           The NT system() function can also return
*           the result from the executed command
*
**************************************************************************
#endif

#include <string.h>
#include <stdarg.h>
#include <errno.h>
#ifdef VMS
#  include <lib$routines.h>   /* LIB$ definitions */
#  include <clidef.h>         /* CLI$ definitions */
#  include <descrip.h>        /* descriptor definitions */
#endif

#include "cs.h"
#include "csintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID ;

extern CS_CVT *pCsCvt;

RETCODE
rCsSystemProcess (
    const CHAR *sProcessName,           /* process name                 */
    CHAR *sControl,                     /* format control               */
    ...                                 /* vaarg list                   */
){

    RETCODE     rRetCode ;
    CHAR        sTempBuffer[CS_SIZE_TEMPBUFF] ;
    CHAR        sSystemCommand[CS_SIZE_TEMPBUFF + 1] ;
    int         iRc ;
    va_list     marker;
    COMP_ID     CompId = CS ;
    CS_DEF_FUNCNAME("rCsSystemProcess") ;
#ifdef VMS
    ULONGWORD   ulCliFlags ;        /* flags to lib$spawn */
    SERVSTAT    Status ;            /* general status */
    struct dsc$descriptor InitCmd ; /* initial command descriptor */
#endif

    rRetCode = CS_RETCODE_SUCCESS ;

    CSDEBUG_ENTER ;

    /*********************************************************************
     * Format the command line parameters
     *********************************************************************
     */
    va_start(marker, sControl);
    vsprintf(sTempBuffer, sControl, marker);
    va_end(marker);

    /*********************************************************************
     * Create the entire command line
     *********************************************************************
     */
    sprintf(sSystemCommand, "%s %s",
        sProcessName, sTempBuffer) ;

#ifdef VMS

    /*
     * Build descriptor for initial command to subprocess.
     */
    InitCmd.dsc$w_length = strlen(sSystemCommand) ; /* length */
    InitCmd.dsc$b_class = DSC$K_CLASS_S ;   /* static */
    InitCmd.dsc$b_dtype = DSC$K_DTYPE_T ;   /* text */
    InitCmd.dsc$a_pointer = sSystemCommand ;    /* address */

/*
 * For VMS, the CLI$M_TRUSTED bit is set in order to allow CAPTIVE users
 * to spawn a subprocess.
 */

/*
 * The following definition of CLI$M_TRUSTED is required for backward
 * compatibility with the VaxC library header files running on systems
 * with VMS 6.0 or later.  DecC provides the definition for CLI$M_TRUSTED.
*/
#if !defined(CLI$M_TRUSTED)
#define  CLI$M_TRUSTED (1 << 6)
#endif

    ulCliFlags = CLI$M_TRUSTED ;

    /*********************************************************************
     * Send the command to the system. If error invoking the command
     * then write an appropiate message.
     *********************************************************************
     */

    Status = lib$spawn(     /* create the subprocess */
        &InitCmd,           /* command */
        0,                  /* SYS$INPUT */
        0,                  /* SYS$OUTPUT */
        &ulCliFlags,        /* flags */
        0,                  /* process name */
        0,                  /* pid */
        &iRc,               /* completion status */
        0,                  /* event flag */
        0,                  /* AST handler */
        0,                  /* AST argument */
        0,                  /* prompt string */
        0                   /* CLI */
    ) ;

    if (Status&1)  {        /* if the spawn flew */
        Status = iRc ;      /* use completion status */
    }
    rRetCode = SERVSTAT_TO_RETCODE(Status) ;

#elif defined(WNT)
    /* WNT system */
    iRc = system(sSystemCommand) ;

    if (-1 == iRc) {
        switch (errno) {
            case ENOENT:
                rCsMsgPut(CS_SYSCALL_ENOENT, "%s", sProcessName) ;
                rRetCode = RETURN_CODE(CS_STATUS_ERROR, CS_SYSCALL_ENOENT) ;
                break ;

            case ENOMEM:
                rCsMsgPut(CS_SYSCALL_ENOMEM, "%s", sProcessName) ;
                rRetCode = RETURN_CODE(CS_STATUS_ERROR, CS_SYSCALL_ENOMEM) ;
                break ;

            case E2BIG:
                rCsMsgPut(CS_SYSCALL_E2BIG, "%s", sProcessName) ;
                rRetCode = RETURN_CODE(CS_STATUS_ERROR, CS_SYSCALL_E2BIG) ;
                break ;

            case ENOEXEC:
                rCsMsgPut(CS_SYSCALL_ENOEXEC, "%s", sProcessName) ;
                rRetCode = RETURN_CODE(CS_STATUS_ERROR, CS_SYSCALL_ENOEXEC) ;
                break ;

            default:
                rCsMsgPut(CS_SYSCALL_UNKNOWN, "%s %d",
                                sProcessName, errno) ;
                rRetCode = RETURN_CODE(CS_STATUS_ERROR, CS_SYSCALL_UNKNOWN) ;
                break ;
        }
    }
    else {
        if (SUCCESS == iRc) {
            rRetCode = CS_RETCODE_SUCCESS ;
        }
        else {
            rCsMsgPut(CS_SYSCALL_CMDERR, "%s %d",
                            sProcessName, iRc) ;
            rRetCode = RETURN_CODE(CS_STATUS_ERROR, CS_SYSCALL_CMDERR) ;
        }
    }

#else
    /* Non-VMS and non-WNT system */
    iRc = system(sSystemCommand) ;

    if (SUCCESS != iRc) {
        switch (errno) {
            case ENOENT:
                rCsMsgPut(CS_SYSCALL_ENOENT, "%s", sProcessName) ;
                rRetCode = RETURN_CODE(CS_STATUS_ERROR, CS_SYSCALL_ENOENT) ;
                break ;

            case ENOMEM:
                rCsMsgPut(CS_SYSCALL_ENOMEM, "%s", sProcessName) ;
                rRetCode = RETURN_CODE(CS_STATUS_ERROR, CS_SYSCALL_ENOMEM) ;
                break ;

            case E2BIG:
                rCsMsgPut(CS_SYSCALL_E2BIG, "%s", sProcessName) ;
                rRetCode = RETURN_CODE(CS_STATUS_ERROR, CS_SYSCALL_E2BIG) ;
                break ;

            case ENOEXEC:
                rCsMsgPut(CS_SYSCALL_ENOEXEC, "%s", sProcessName) ;
                rRetCode = RETURN_CODE(CS_STATUS_ERROR, CS_SYSCALL_ENOEXEC) ;
                break ;

            default:
                rCsMsgPut(CS_SYSCALL_UNKNOWN, "%s %d",
                                sProcessName, errno) ;
                rRetCode = RETURN_CODE(CS_STATUS_ERROR, CS_SYSCALL_UNKNOWN) ;
                break ;
        }
    }
    else {
        rRetCode = CS_RETCODE_SUCCESS ;
    }

#endif

    CSDEBUG_EXITR(rRetCode) ;
}
