#ifdef FILE_PROLOG
**************************************************************************
*- File: csdebug.c debugging and servicability
**************************************************************************
*   Copyright (c) 1991 Science Applications International Corporation
*   All rights reserved
*
*-  Description:
*       This file contains general debugging routines for ARCS
*
*+  Contents:
*       EXTFUNC vCsFunctionEnter  - trace entry to a function
*       EXTFUNC vCsFunctionExit   - trace exit to a function
*       EXTFUNC vCsDump           - dump a block of memory
*       EXTFUNC vCsDebugComment   - place debugging comment in log
*       INTFUNC vCsQuickSend      - For vCsDebugComment to send message  
*
**************************************************************************
#endif

#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#if defined(WNT) || defined(WIN32)
#include <io.h>
#else
#include <unistd.h>
#endif

#include "cs.h"                           /* common services header       */
#include "csintrnl.h"                     /* common services internal hdr */
#include <errno.h>

/* #include <mem.h>*/

#define BYTES_PER_LINE 16

static const CHAR sHexConv[17] = "0123456789ABCDEF";

ARCS_MSG ArcsMsg = { 0, CS_STATUS_SUCCESS, CS_MSG_DEST_LOG, "" } ;

CHAR sTempBuffer[MSG_MAX_LENGTH];

extern CS_CVT *pCsCvt;

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: vCsFunctionEnter
**************************************************************************
*   Copyright (c) 1991 Science Applications International Corporation
*   All rights reserved
*
*-  Calling Convention:
*
*       #include "cs.h"
*
*       Macro Interface:
*       CS_ENTER(BYTE *sFunctionName);
*
*       Direct Call:
*       void vCsFunctionEnter(
*           COMP_ID ciCompId,          /* I  callers component id          */
*           const CHAR *szFunctionName,      /* I  calling function name         */
*           const CHAR *szFileName,          /* I  module from which call was made*/
*           int  iLineNum              /* I  line number makeing call      */
*       );
*
*-  Description:
*       This function, when the debug level is greater than 1 for a
*       component, enters an entry in the hard copy log indicating
*       a function has been entered.
*
*-  Algorithm
*
*      If not tracing function entry and exit
*          return
*      format function entered message
*      call vCsLogPut to enter message into the log.
*
*+  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*       Debugging message in ARCS log
*
*-  Return Values:
*       None.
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
*-  Notes
*       None.
*
*+  Revision History:
**************************************************************************
#endif

void
vCsFunctionEnter(
    COMP_ID ciCompId,               /* I  callers component id          */
    const CHAR *sFunctionName,      /* I  calling function name         */
    const CHAR *sModuleName,        /* I  module from which call was made*/
    int  iLineNum                   /* I  line number makeing call      */
){

    CHAR sDate[SIZE_DATE] ;

    /*********************************************************************
     * check to see if debugging is turned on.  If not just return
     *********************************************************************
     */
    if (!CompIdTable[ciCompId].uDbugEntryExit) {
        return ;
    }

    sprintf(sTempBuffer,
            "%s Debug(%s): Function %s entered, File: %s, Line: %d",
            sCsGetFormattedHighresTime(sDate),
            CompIdTable[ciCompId].sMnemonic,
            sFunctionName,
            sModuleName,
            iLineNum) ;

    vCsMsgSend(&ArcsMsg, sTempBuffer) ;

}
 
#ifdef EXT_FUNC
**************************************************************************
*-  Name: vCsFunctionExit
**************************************************************************
*   Copyright (c) 1991 Science Applications International Corporation
*   All rights reserved
*
*+  Calling Convention:
*
*       #include "cs.h"
*
*       Macro Interface:
*       CS_EXIT(CHAR *szFunctionName, INT16 wRetCode);
*
*       Direct Call:
*       void vCsFunctionEnter(
*           COMP_ID CiCompId,       /* I  callers component id          */
*           const CHAR *szFunctionName,   /* I  function calling this routine */
*           RETCODE rRetCode,       /* I  functions return code         */
*           int  iLineNum           /* I  line number of caller         */
*       );   
*
*   Description:
*       This function, when the debug level is greater than 1 for a
*       component, enters an entry in the hard copy log indicating
*       exit from a function and also displays the return code.
*
*-  Algorithm
*       If not tracing function entry and exit
*           return.
*       format exit message
*       call vCsLogPut to enter message into the log
*       decrement exit level
*
*
*+  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*       Debugging message in log
*
*-  Return Values:
*       None.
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
*       None
*
*+  Revision History:
**************************************************************************
#endif

void
vCsFunctionExit(
    COMP_ID ciCompId,               /* I  callers component id          */
    const CHAR *sFunctionName,      /* I  function calling this routine */
    RETCODE rRetCode,               /* I  functions return code         */
    int  iLineNum                   /* I  line number of caller         */
){

    CHAR sDate[SIZE_DATE] ;

    /*********************************************************************
     * check to see if debugging is turned on.  If not just return
     *********************************************************************
     */
    if (!CompIdTable[ciCompId].uDbugEntryExit) {
        return ;
    }

    sprintf(sTempBuffer,
        "%s Debug(%s): Function %s exit, Status: %d, Reason: %d Line: %d",
            sCsGetFormattedHighresTime(sDate),
            CompIdTable[ciCompId].sMnemonic,
            sFunctionName,
            STATUS(rRetCode),
            REASON(rRetCode),
            iLineNum) ;

    vCsMsgSend(&ArcsMsg, sTempBuffer) ;

}
 
#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: CsDump - dump a block of memory
**************************************************************************
*   Copyright (c) 1991 Science Applications International Corporation
*   All rights reserved
*
*+  Calling Convention:
*
*       Macro Call:
*       CS_DUMP( 
*           CHAR *szComment,
*           void *pvMemory,
*           INT16 wLength);
*
*       Direct Call:
*       void vCsDump(
*           COMP_ID ciCompId,       /* I  callers component id           */
*           CHAR *szComment,        /* I  comment to print before dump   */
*           void *pvMemory,         /* I  pointer to memory to dump      */
*           INT16 wLength            /* I  length of memory to dump       */
*       );
*
*-  Description
*       This function will dump a block of memory if wDebugLvl is
*       equal to or greater than the component debug level.
*  
*-  Algorithm
*
*-  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*       Debugging message in log
*
*-  Return Values:
*       None.
*
*-  Messages Generated:
*       None.
*
*+  External Calls Referenced:
*       None.
*
*-  Screens Displayed:
*
*      None.
*
*-  Database Tables Accessed:
*
*      None.
*
*-  System Dependencies:
*
*      None.
*
*-  Notes:
*       None
*
*+  Revision History
**************************************************************************
#endif
void
vCsDump(
    COMP_ID ciCompId,              /* I  callers component id           */
    const CHAR *sComment,          /* I  comment to print before dump   */
    void *pvMemory,                /* I  pointer to memory to dump      */
    INT16 wLength                  /* I  length of memory to dump       */
){

    CHAR *sMemoryBegin, *sMemoryEnd;
    CHAR sHexBuffer[(BYTES_PER_LINE *2) + 1];
    CHAR sCharBuffer[BYTES_PER_LINE + 1];
    CHAR *psHexBuffer, *psCharBuffer;
    UCHAR ubByte;
    int i;
    CHAR sDate[SIZE_DATE] ;

    /*********************************************************************
     * check to see if debugging is turned on.  If not just return
     *********************************************************************
     */
    if (!CompIdTable[ciCompId].uDbugDump) {
        return ;
    }

    sMemoryBegin = pvMemory ;  
    sMemoryEnd = sMemoryBegin + wLength ;

    sHexBuffer[BYTES_PER_LINE *2] = NULL_CHAR ;
    sCharBuffer[BYTES_PER_LINE] = NULL_CHAR ;
    
    /*********************************************************************
     * if passed display the callers comment
     *********************************************************************
     */
    if (strlen(sComment)) {
        sprintf(sTempBuffer,"%s Debug(%s): %s\b",
            sCsGetFormattedHighresTime(sDate),
            CompIdTable[ciCompId].sMnemonic,
            sComment);

        vCsMsgSend(&ArcsMsg, sTempBuffer) ;
    }

    /*********************************************************************
     * dump the block of memory
     *********************************************************************
     */
     while (sMemoryBegin < sMemoryEnd) {
        memset(sHexBuffer, ' ', BYTES_PER_LINE * 2) ;
        memset(sCharBuffer, ' ', BYTES_PER_LINE) ;
        psHexBuffer = sHexBuffer ;
        psCharBuffer = sCharBuffer ;

        for (i = 0; i < BYTES_PER_LINE && sMemoryBegin < sMemoryEnd; i++) {
            ubByte = *sMemoryBegin++ ;
            *psCharBuffer++ = isprint(ubByte) ? ubByte : (CHAR) '.' ;
            *psHexBuffer++ = sHexConv[ubByte >> 4] ;
            *psHexBuffer++ = sHexConv[ubByte & 0xf] ;
        }

        if (psHexBuffer != sHexBuffer) {
            sprintf(sTempBuffer,"%s Debug(%s): %s * %s *",
                    sCsGetFormattedHighresTime(sDate),        
                    CompIdTable[ciCompId].sMnemonic,
                    sHexBuffer,
                    sCharBuffer) ;

            vCsMsgSend(&ArcsMsg, sTempBuffer) ;
        }
     }
}

#ifdef EXT_FUNC
**************************************************************************
*-  Name:vCsDebugComment
**************************************************************************
*   Copyright (c) 1991 Science Applications International Corporation
*   All rights reserved
*
*-  Calling Convention:
*       #include "cs.h"
*
*       Macro Interface:
*       CS_COMMENT(CHAR *sComment);
*           or
*       CS_COMMENT_BEGIN
*           CHAR *sComment [, argument, ...]
*       CS_COMMENT_END
*           or
*   CS_MSG_BEGIN
*       INT16 wMessageId, NULL [, argument, ...]
*   CS_MSG_END
*
*       Direct Call:
*       void vCsDebugComment(
*           COMP_ID ciCompId,           /* IO callers component id      */
*           CHAR    *sFileName,         /* I  file name of caller       */
*           int     iLineNum,           /* I  line number of caller     */
*           INT16    wMessageID,        /* I  Index in string table     */
*           CHAR    *sComment,          /* IO debugging comment         */
*           ...                         /* I  variable length arguments */
*       );
*
*-  Description:
*       This function will put a debugging comment into the system hard

*       copy log if wDebugLvl is equal to or greater than the component
*       debug level.
*
*   If wMessageID is 0, sComment will be used for debugging comment
*   string.  Otherwise, the string indexed by wMessageID in the central
*   string table is used.  In either case, the string may have optional
*   parameters indicated by embedded format controls (%s, %d, etc. ).
*   The additional parameters are passed as a vaarg list after sComment.
*
*-  Algorithm:
*
*+  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*       Debugging message in log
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
*       None
*
*-  Notes:
*       None
*
*+  Revison History:
*   02-Dec-1994     HawkinsJ    Change CS_MSG_BEGIN...CS_MSG_END
*                   calls to show the message number and
*                   severity level as with rCsMsgPut.
**************************************************************************
#endif

void
vCsDebugComment(
    COMP_ID ciCompId,                   /* IO callers component id      */
    const CHAR    *sFileName,           /* I  file name of caller       */
    int     iLineNum,                   /* I  line number of caller     */
    INT16    wMessageID,                /* I  Index in string table     */
    CHAR    *sComment,                  /* IO debugging comment         */
    ...                                 /* I  variable length arguments */
){
    CHAR    sDate[SIZE_DATE] ;
    va_list argptr ;
    ARCS_MSG *pArcsMsg;
    CHAR    sMsgId[12] ;

    sCsGetFormattedHighresTime(sDate) ;
    va_start( argptr , sComment ) ;
    if ( wMessageID != 0 ) {                /* use message text as format */
        pArcsMsg = pCsMsgFindMsg( wMessageID );
        if (pArcsMsg == NULL)  {            /* uh-oh - no such message */
            CS_LPRINTF("!!! Invalid CS message ID %d - file %s line %d",
                wMessageID,
                sFileName,
                iLineNum
            ) ;
            va_end(argptr) ;
            return ;                        /* bail out */
        }
        sprintf( sTempBuffer ,              /* timestamp, taskid, msgid */
             "%s <%s> %s ",
             sDate,
             sCsGetTaskId(),
             sCsMsgIdBuild(pArcsMsg,sMsgId)
        ) ;
        sComment = pArcsMsg->sMsgText ;     /* use message text */
    }
    else  {
        pArcsMsg = &ArcsMsg ;               /* dummy up a message pointer */
        sprintf(sTempBuffer,                /* only timestamp and taskid */
             "%s <%s> ",
             sDate,
             sCsGetTaskId()
        ) ;
    }
    vsprintf(&sTempBuffer[strlen(sTempBuffer)],sComment,argptr) ;
    va_end(argptr) ;
    /*
     * if functiontrace is enabled, add file name and line number on the
     * next line in the log file.
     */
    if ( CompIdTable[ciCompId].uDbugEntryExit )  {
        /* format the file and line info */
        memset( sDate , ' ' , strlen( sDate ) ) ;
        sprintf( &sTempBuffer[ strlen( sTempBuffer ) ] ,
                 "\n%s File: %s, Line: %d" ,
                 sDate ,
                 sFileName ,
                 iLineNum ) ;
    }

    strcat( sTempBuffer, "\n" );
    vCsQuickSend( pArcsMsg, sTempBuffer) ;

    return ;
}  /* end vCsDebugComment */

#ifdef INTERNAL_PROLOG
******************************************************************************
*-  Name: vCsQuickSend
******************************************************************************
*
*-  Description:
*       Use in place of vCsMsgSend to send the expanded message in one line,
*       with less overhead
*
*-  Return Values:
*       None.
*****************************************************************************
#endif

void
vCsQuickSend(
    ARCS_MSG *pArcsMsg,                        /* I ARCS msg Table Entry */
    CHAR *sMessage                             /* I formatted message    */
){
    size_t ocount;

    if ( ( pArcsMsg->wMsgDest & CS_MSG_DEST_LOG ) &&
           pCsCvt->pIoLogFile != NULL ) {
        pCsCvt->pIoLogFile->IoFunctions->rCsLowLevelWrite( sMessage,
                                                strlen( sMessage ),
                                                1,
                                                &ocount,
                                                pCsCvt->pIoLogFile );
        rCsIoControl( pCsCvt->pIoLogFile->FileNo, CSIOCTL_FLUSH, 0, NULL );
    }

    if ( ( pArcsMsg->wMsgDest & CS_MSG_DEST_DISPLAY ) ||
        ( pCsCvt->pIoLogFile == NULL ) ) {
        pCsCvt->pIoConsole->IoFunctions->rCsLowLevelWrite( sMessage,
                                                strlen( sMessage ),
                                                1,
                                                &ocount,
                                                pCsCvt->pIoConsole );
        rCsIoControl( pCsCvt->pIoConsole->FileNo, CSIOCTL_FLUSH, 0, NULL );
    }
    return;
}

#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name:vCsLogPrintF
**************************************************************************
*   Copyright (c) 1991 Science Applications International Corporation
*   All rights reserved
*
*-  Calling Convention:
*       #include "cs.h"
*
*       Macro Interface:
*       CS_LPRINTF(
*               char *sFmt,
*               ...
*       ) ;
*
*-  Description:
*       Performs the equivalent of a CRTL printf() into the ARCS log with the
*       standard timestamp header, and the taskname.
*
*-  Algorithm:
*
*+  Implicit Inputs:
*       None
*
*-  Implicit Outputs:
*       Debugging message in log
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
*       None
*
*-  Notes:
*       None
*
*+  Revison History:
**************************************************************************
#endif

void
vCsLogPrintF(
    char *sFormat,
    ...
){
    va_list argptr ;
    CHAR    sDate[SIZE_DATE] ;
    int     iLen ;
    extern FILE *GpfArcsLog ;
#if defined(WNT)
    static CRITICAL_SECTION LogSection ;
    static BOOLEAN bSectionOK = FALSE ;

    if (!bSectionOK)  {
        InitializeCriticalSection(&LogSection) ;
        bSectionOK = TRUE ;
    }

    EnterCriticalSection(&LogSection) ;
#endif

    va_start(argptr,sFormat) ;
    sprintf(
        sTempBuffer,
        "%s <%s> ",
        sCsGetFormattedHighresTime(sDate),
        sCsGetTaskId()
    ) ;
    strcat(sTempBuffer,sFormat) ;
    iLen = strlen(sTempBuffer) ;
    if (sTempBuffer[iLen-1] != '\n')  { /* if no trailing newline */
        sTempBuffer[iLen++] = '\n' ;    /* then add one */
        sTempBuffer[iLen++] = 0 ;       /*  and terminate */
    }
#if 1
    {
    char sTempOutput[1024] ;
    int nFormatted ;
    int nWritten ;
    nFormatted = vsprintf(sTempOutput,sTempBuffer,argptr) ;
    while ((nWritten=write(fileno(GpfArcsLog),sTempOutput,nFormatted)) != nFormatted)  {
        if (errno == EINTR)  {
            continue ;
        }
{ char sLogName[128] ;
  FILE *fp ;
  char *sError = strerror(errno) ;
  sprintf(sLogName,"/arcs/log/%s.log",sCsGetTaskId()) ;
   if ((fp=fopen(sLogName,"a")) != NULL)  {
     fprintf(fp,"log write of %d returned %d error: %s\n",nFormatted,nWritten,sError) ;
     fclose(fp) ;
   }
}
        exit(nWritten) ;
    }
    }

#else
    while (vfprintf(GpfArcsLog,sTempBuffer,argptr) <= 0)  {
        if (errno == EINTR)  {
            continue ;
        }
        exit(errno) ;
    }
#endif

    while (fflush(GpfArcsLog) == EOF)  {
        if (errno == EINTR)  {
            continue ;
        }
        exit(errno) ;
    }
    va_end(argptr) ;

#if defined(WNT)
    LeaveCriticalSection(&LogSection) ;
#endif

}

#ifdef INTERNAL_PROLOG
******************************************************************************
*-  Name: vCsAlterDebugStates
******************************************************************************
*
*-  Description:
*       Parses a message in the form XXYn - where:
*           XX = a component mnemonic
*           Y  = type of debugging C-Comment, D-Datadump, F-Functiontrace
*                   T-Trace
*           n  = enable/disable flag - 0-disable, 1-enable
*
*       Updates the appropriate debug state in the component table entry for
*       the specified component.
*
*-  Return Values:
*       None.
*****************************************************************************
#endif

void
vCsAlterDebugStates(
    char    *pcDebugBuffer
){
    extern struct comp_table CompIdTable[] ;        /* component table */
    struct comp_table *pComp ;
    int i ;

    pComp = CompIdTable ;                   /* -> first component entry */
    for (i=0 ; i<MAX_COMPONENTS ; i++)  {   /* for each component */
        if (toupper(pComp->sMnemonic[0]) == toupper(pcDebugBuffer[0]) &&
            toupper(pComp->sMnemonic[1]) == toupper(pcDebugBuffer[1]))  {
            switch (pcDebugBuffer[2])  {
                case 'F':
                case 'f':  {
                    pComp->uDbugEntryExit = pcDebugBuffer[3]-'0' ;
                    break ;
                }
                case 'C':
                case 'c':  {
                    pComp->uDbugComment = pcDebugBuffer[3]-'0' ;
                    break ;
                }
                case 'D':
                case 'd':  {
                    pComp->uDbugDump = pcDebugBuffer[3]-'0' ;
                    break ;
                }
                case 'T':
                case 't':  {
                    pCsCvt->csflags1.bTraceEnabled = pcDebugBuffer[3]-'0' ;
                    break ;
                }
            }
            break ;
        }
        pComp++ ;                   /* advance to next component */
    }
}
