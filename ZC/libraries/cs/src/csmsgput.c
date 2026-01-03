#ifdef FILE_PROLOG
**************************************************************************
*-  File: csmsgput.c - Message formatting and writing routines.
**************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All rights reserved
*
*-  Description:
*       This file contains the required functions for formatting an
*       ARCS log message and writing the formatted message to the log
*       and/or the console.
*
*-  Contents:
*       EXTFUNC rCsMsgPut           - Format and put a message
*       PRIVATE vCsMsgRecOut        - Output the message
*       PRIVATE vCsMsgHeaderBuild   - Build message header
*       PRIVATE vCsMsgBuild         - Build message
*   INTERNAL sCsMsgIdBuild      - Build message ID
*       INTFUNC vCsMsgSend          - Send message
*       PRIVATE bCsRecursiveMessage - Check for recursive message call
*       PRIVATE vCsPopMessageId     - Pop message from msg stack
*       PRIVATE vCsPushMessageId    - Push message on message stack
*
*+  Revision History:
*   02-Dec-1994     HawkinsJ    Make sCsMsgIdBuild non-static so
*                   it may be called external to this file
**************************************************************************
#endif

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>

#include "cs.h"
#include "csintrnl.h"

/*----------------------------------------------------------------------
**  SOURCE FILE NAME, COMPILE DATE AND TIME STAMP
**----------------------------------------------------------------------
*/
MODULE_ID  ;

#define LIST_SEARCH_FORWARD(pHeadNode, pSearchNode, bExpr) \
{                                                          \
    for (pSearchNode = pSearchNode->pNext;                 \
        (pSearchNode != pHeadNode) && !(bExpr);            \
        pSearchNode = pSearchNode->pNext);                 \
}

#define NEW(type) (type *)CS_CALLOC(sizeof(type))

#define SLIST_INSERT(pInsNode, pPrevNode)   \
{                                           \
    (pInsNode)->pNext = (pPrevNode)->pNext; \
    (pPrevNode)->pNext = pInsNode;          \
}

#define SLIST_REMOVE(pRemNode, pPrevNode)   \
{                                           \
    (pPrevNode)->pNext = (pRemNode)->pNext; \
}

#define SLIST_DELETE(pDelNode, pPrevNode) \
{                                         \
    void *SD_Temp = pDelNode;             \
    SLIST_REMOVE(pDelNode, pPrevNode);    \
    CS_FREE(SD_Temp);                     \
}

#define MAX_MSG_REC_LEN 80  /* message is broken into 80 byte records   */
#define MSG_INDENT       5  /* how far to indent msg after first line   */
#define MAX_INSERTS 99      /* supports inserts from $1 to $99          */
#define INSERT_CHAR '$'     /* insert indicator character               */

extern CS_CVT *pCsCvt  ;

typedef struct
{
    char *sInsert ;
    BOOLEAN  bInsertUsed ;
} INSERT_LIST_ENTRY ;

typedef struct
{
    int iNumInserts ;
    INSERT_LIST_ENTRY insertList[MAX_INSERTS] ;
} INSERT_INFO ;

static void vCsMsgHeaderBuild(CHAR *, ARCS_MSG *) ;
static void vCsMsgBuild(CHAR *, INSERT_INFO *, ARCS_MSG *) ;
static BOOLEAN bCsRecursiveMessage(INT16, MSG_STACK_ITEM *) ;
static void vCsPopMessageId( MSG_STACK_ITEM * ) ;
static void vCsPushMessageId(INT16, MSG_STACK_ITEM *) ;
static void vCsMsgRecOut(BOOLEAN, BOOLEAN, CHAR *, int, int) ;
void vCsMsgSend(ARCS_MSG *, CHAR *) ;

#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  NAME: wCsMsgPut - build and send a message
**************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include "cs.h"
*
*       RETCODE rsMsgPut(
*           wMessageId,                 /* I Message is                 */
*           sControl,                   /* I Format control             */
*           ...                         /* I vaarg list                 */
*           ) ;
*
*
*-  Description:
*       The message text for message wMessageId is retrieved from
*       a message text table. This text may contain insert indicators.
*       An insert indicator is a $ followed by a decimal number of
*       one or two digits (for example, $1, $5, $07, $99). Each insert
*       indicator is replaced with an argument of the vCsMsgPut call.
*       The insert indicator $1 is replaced with the first argument
*       (after the sControl control string),
*       the insert indicator $2 is replaced with the second argument,
*       and so on.
*
*       This function interprets the sControl string and following
*       arguments in the manner of the printf C library function.
*       These arguments are converted to characters and applied as
*       inserts to the retrieved message text. The completed message
*       is written to the destination indicated in the message table.
*
*       As an example, suppose that message 101 has the text
*
*               "Function $1 received an invalid destination code of $2"
*
*       rRc = rCsMsgPut(101, "%s%d", "CsSendMsg", destCode) ;
*
*       generates the message "Function CsSendMsg received an invalid\
*                               destination code of 63".
*
*       The inserts may be repeated, reversed, or omitted in the
*       message. Message 101 could be rewritten as:
*
*               "An invalid destination code of $2 was passed to\
*               function $1"
*
*       or
*
*               "An invalid destination code of $2 was passed to\
*               function $1. Fix the caller of $1."
*
*       or
*
*               "An invalid destination code was passed to function $1."
*
*-  Algorithm:
*       Look up message in message table.
*
*       FOR each argument implied by the control string
*           convert the argument to characters.
*           substitute the insert for its corresponding insert
*               indicator(s) in the message.
*       END.
*
*       Build a message prefix (product name, message number) and
*           attach it to the front of the message.
*
*       Insert end-of-line indicators between words of the expanded
*           message to break the message into 80 character records.
*
*       CALL vCsMsgSend to send the expanded message according to
*               the message destination value.
*
*
*-  Implicit Inputs:
*       Common services CVT
*
*-  Implicit Outputs:
*       If requested, the message text is written to a user buffer
*       passed as a %b argument.
*
*-  Return values:
*       CS_STATUS_SUCCESS CS_REASON_UNSPECIFIED
*       CS_STATUS_SEVERE  CS_MSGERR_RECURSIVE
*       CS_STATUS_SEVERE  CS_ARCS_MSG_NOT_FOUND
*       CS_STATUS_ERROR   CS_FAILED_MEMORY_ALLOCATION
*
*-  Messages Generated:
*       CS_MSGERR_RECURSIVE
*       CS_ARCS_MSG_NOT_FOUND
*
*-  External Calls Referenced:
*       None.
*
*-  Screens Displayed:
*       None
*
*-  Database Tables Accessed:
*       None.
*
*-  System Dependencies:
*       None.
*
*-  Notes:
*       The control string may contain a special insert indicator
*       that is not a printf standard. %t means that the argument
*       list has a text indicator that should be replaced with
*       corresponding text in the current language. For example,
*       if MSG_INVALID stands for the message "$1 $2 invalid" and
*       TEXT_IS is "is", and TEXT_ARE is "are", then the message
*       may be issued as:
*
*       rCsMsgPut(MSG_INVALID, NULL, "%s%t", "File", TEXT_IS)
*       generates "File is invalid"
*
*       rCsMsgPut(MSG_INVALID, NULL, "%s%t", "Files", TEXT_ARE)
*       generates "Files are invalid"
*
*       Use %b to build the message into a buffer. Note
*       That the %b must correspond to a pointer to a
*       buffer that is big enough to hold the expanded
*       message (MSG_MAX_LENGTH is guaranteed to work).
*       The %b does not count as an insert. Here is an example:
*
*       char sMsgBuf[MSG_MAX_LENGTH] ;    // receives expanded msg
*       RC = wCsMsgPut(MSG_SVC_TEST,NULL,"%b %s %s %s",
*                       sMsgBuf,
*                       "Message",
*                       "to",
*                       "buffer") ;
*
*       sMsgBuf now contains "Message to buffer".
**************************************************************************
#endif

RETCODE
rCsMsgPut(
    INT16 wMessageId,                    /* I Message ID                 */
    const CHAR *sControl,               /* I Format control             */
    ...                                 /* I vaarg list                 */
){
    MSG_STACK_ITEM *pmsHead ;

    INSERT_INFO insertInfo ;

    CHAR *sMessageBuffer = NULL ;
    CHAR *sWork = NULL ;
    CHAR *sExpandedMsg = NULL ;
    CHAR *sExpandedMsgWithHeader = NULL ;

    const CHAR *pcControl ;
    CHAR *sControlJr = NULL , *pcControlJr ;
    CHAR sMsgTaskId[sizeof(pCsCvt->sTaskId) + 3] ;

    va_list vaList ;
    va_list *pvaList = &vaList ;
    int i ;
    int iNumInserts ;
    int  tParam ;
    INSERT_LIST_ENTRY *pInsertEntry ;
    BOOLEAN bInsertBuilt ;
    BOOLEAN bLong = FALSE ;
    BOOLEAN bBufferLong = FALSE ;
    int   iParam ;
    long  lParam ;
    char *sParam ;
#ifndef NOS
    double dParam ;
#endif
    void  *pvParam ;
    ARCS_MSG *pArcsMsg ;
    BOOLEAN bMessagePushed = FALSE ;
    RETCODE rCode = CS_RETCODE_SUCCESS ;

    insertInfo.iNumInserts = 0 ;
    pmsHead = &pCsCvt->MsgStackHead ;

    if (pCsCvt->MsgStackHead.pNext == NULL) {
        pCsCvt->MsgStackHead.pNext = &pCsCvt->MsgStackHead ;
    }

    if (bCsRecursiveMessage(wMessageId, pmsHead)) {
        rCode = RETURN_CODE(CS_STATUS_SEVERE, CS_MSGERR_RECURSIVE) ;
    }

    if (CS_SUCCESS(rCode) && (pArcsMsg = pCsMsgFindMsg(wMessageId)) == NULL) {
        rCode = RETURN_CODE(CS_STATUS_SEVERE, CS_ARCS_MSG_NOT_FOUND) ;
    }

    if (CS_SUCCESS(rCode)) {
        vCsPushMessageId(wMessageId, pmsHead) ;
        bMessagePushed = TRUE ;
        if ( NULL == ( sWork = (CHAR *) CS_MALLOC(MSG_MAX_LENGTH + 2) ) ||
             NULL == ( sControlJr = (CHAR *) CS_MALLOC(500) )
           )  {
            rCode = RETURN_CODE(CS_STATUS_ERROR,CS_FAILED_MEMORY_ALLOCATION) ;
        }
    }

    /*********************************************************************
    * Get insert parameters from the stack,
    * converting each to character format.
    **********************************************************************
    */
    if (CS_SUCCESS(rCode) && sControl != NULL) {
        va_start(*pvaList, sControl) ;
        for ( pcControl = sControl, pcControlJr = sControlJr ;
              CS_SUCCESS(rCode) && *pcControl != NULL_CHAR ;
              pcControl++ ) {
            if (*pcControl == '%') {
                pcControlJr = sControlJr ;
                bLong = FALSE ;
            }

            *pcControlJr++ = *pcControl ;
            *pcControlJr = NULL_CHAR ;

            bInsertBuilt = TRUE ;

            switch (toupper(*pcControl)) {
                case 'A':
                    pvaList = (va_list *) va_arg(*pvaList, void *) ;
                    bInsertBuilt = FALSE ;
                    break ;

                case 'B':
                    sMessageBuffer = va_arg(*pvaList, CHAR *) ;

                    bBufferLong = bLong ;
                    bInsertBuilt = FALSE ;
                    break ;

                case 'D':
                case 'X':
                case 'C':
                case 'I':
                case 'O':
                case 'U':
                    if (bLong) {
                        lParam = va_arg(*pvaList, long) ;
                        sprintf(sWork, sControlJr, lParam) ;
                    }
                    else {
                        iParam = va_arg(*pvaList, int) ;
                        sprintf(sWork, sControlJr, iParam) ;
                    }

                    break ;

                case 'L':
                    bLong = TRUE ;
                    bInsertBuilt = FALSE ;
                    break ;

/*              case 'N':
                    sNameList = va_arg(*pvaList, CHAR *) ;
                    bInsertBuilt = FALSE ;
                    break ; */

                case 'S':
                    sParam = va_arg(*pvaList, CHAR *) ;
                    sprintf(sWork, sControlJr, sParam) ;
                    sCsBlankStrip(sWork, STRIP_LEFT + STRIP_RIGHT) ;
                    break ;

#ifndef NOS
                case 'F':
                case 'E':
                case 'G':
                    dParam = va_arg(*pvaList, double) ;
                    sprintf(sWork, sControlJr, dParam) ;
                    break ;
#endif

                case 'P':
                    pvParam = va_arg(*pvaList, void *) ;
                    sprintf(sWork, sControlJr, pvParam) ;
                    break ;

                case 'T':
                    tParam = va_arg(*pvaList, int) ;
                    sprintf(sWork, "%s", sCsTextGet((TEXT_ID)tParam)) ;
                    break ;

                default:
                    bInsertBuilt = FALSE ;
            }

            if (bInsertBuilt) {
                iNumInserts = insertInfo.iNumInserts ;
                if (iNumInserts < MAX_INSERTS) {
                    pInsertEntry = &insertInfo.insertList[iNumInserts] ;
                    pInsertEntry->bInsertUsed = FALSE ;
                    if ( NULL == ( pInsertEntry->sInsert =
                                   (CHAR *) CS_MALLOC(1 + strlen(sWork)) )
                       )  {
                        rCode = RETURN_CODE(CS_STATUS_ERROR,
                                            CS_FAILED_MEMORY_ALLOCATION) ;
                        break ;
                    }
                    else {
                        sCsStrnCpy(pInsertEntry->sInsert, sWork,
                                                (INT16)(1 + strlen(sWork))) ;
                        insertInfo.iNumInserts++ ;
                    }
                }
                else {
                    break ;
                }
            }
        }  /* end for */
        va_end(*pvaList) ;
    }  /* end if */

    /*********************************************************************
    * Get message text and do insert substitution
    **********************************************************************
    */
    if ( CS_SUCCESS(rCode) &&
         ( NULL == ( sExpandedMsg = CS_MALLOC(MSG_MAX_LENGTH) ) ||
           NULL == ( sExpandedMsgWithHeader = CS_MALLOC(2 * MSG_MAX_LENGTH) )
         ) ) {
        rCode = RETURN_CODE(CS_STATUS_ERROR,CS_FAILED_MEMORY_ALLOCATION) ;
    }

    if ( CS_SUCCESS(rCode) ) {
        vCsMsgBuild(sExpandedMsg,
                    &insertInfo,
                    pArcsMsg) ;

        vCsMsgHeaderBuild(sExpandedMsgWithHeader,
                          pArcsMsg) ;

        sprintf(sMsgTaskId, "(%s) ", pCsCvt->sTaskId) ;
        strcat(sExpandedMsgWithHeader, sMsgTaskId) ;
        strcat(sExpandedMsgWithHeader, sExpandedMsg) ;
    }

    /*********************************************************************
    * Send message with header to indicated destination(s)
    **********************************************************************
    */
    if (CS_SUCCESS(rCode) && (pArcsMsg->wMsgDest & CS_MSG_DEST_NULLDEV) == 0) {
        vCsMsgSend(pArcsMsg, sExpandedMsgWithHeader) ;
    }

    if (CS_SUCCESS(rCode) && sMessageBuffer != NULL) {
        /*****************************************************************
        * No LOG header if writing to buffer
        * without long buffer option.
        ******************************************************************
        */
        if (bBufferLong) {
            strcpy(sMessageBuffer, sExpandedMsgWithHeader) ;
        }
        else {
/*            strcpy(sMessageBuffer, sExpandedMsg) ;*/
            sprintf(sMessageBuffer, "%s %s",
                sCsMsgIdBuild(pArcsMsg, sExpandedMsgWithHeader),
                sExpandedMsg) ;
        }
    }

    if (sExpandedMsg != NULL)  {
        CS_FREE(sExpandedMsg) ;
    }
    if (sExpandedMsgWithHeader != NULL)  {
        CS_FREE(sExpandedMsgWithHeader) ;
    }

    /*********************************************************************
    * Free the memory acquired to build the insert info structure
    **********************************************************************
    */
    for (i = 0 ; i < insertInfo.iNumInserts ; i++) {
        CS_FREE(insertInfo.insertList[i].sInsert) ;
    }

    if (sWork != NULL)  {
        CS_FREE(sWork) ;
    }
    if (sControlJr != NULL)  {
        CS_FREE(sControlJr) ;
    }
    if (bMessagePushed)  {
        vCsPopMessageId(pmsHead) ;
    }

    return( rCode ) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vCsMsgHeaderBuild
**************************************************************************
*
*-  Description:
*       This function builds the message header.
*
*-  Return Values:
*       None.
**************************************************************************
#endif

static void
vCsMsgHeaderBuild(
    CHAR *sBuff,                        /* O Message header             */
    ARCS_MSG *pArcsMsg                  /* I ARCS msg. Table entry      */
){
    CHAR sDate[SIZE_DATE] ;
    CHAR sMsgId[12] ;
    sprintf(sBuff, "%s %s ",
                    sCsDateGet(sDate),
                    sCsMsgIdBuild(pArcsMsg, sMsgId)) ;
 
    return ;
}

#ifdef INTERNAL_PROLOG
**************************************************************************
*-  Name: sCsMsgIdBuild
**************************************************************************
*
*-  Description:
*       Expand message by applying inserts
*
*-  Return Values:
*       Message ID string
**************************************************************************
#endif

CHAR *
sCsMsgIdBuild (
    ARCS_MSG *pArcsMsg,
    CHAR *sBuff
){
    char cSeverity ;
 
    switch ( pArcsMsg->uwMsgStatus) {
        case CS_STATUS_SUCCESS:
            cSeverity = 'I' ;
            break ;

        case CS_STATUS_ERROR:
            cSeverity = 'E' ;
            break ;

        case CS_STATUS_SEVERE:
            cSeverity = 'S' ;
            break ;

        case CS_STATUS_FATAL:
            cSeverity = 'F' ;
            break ;

        case CS_STATUS_WARNING:
            cSeverity = 'W' ;
            break ;

        default:
            cSeverity = '?' ;
            break ;
    }
 
    sprintf(sBuff, "ARCS%d%c",
                    pArcsMsg->wMsgId,
                    cSeverity) ;

    return sBuff ;
}
 
#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vCsMsgBuild
**************************************************************************
*
*-  Description:
*       Expand message by applying inserts
*
*-  Return Values:
*       None.
**************************************************************************
#endif

static void
vCsMsgBuild(
    CHAR *pcXMessage,                   /* O Formatted msg with inserts */
    INSERT_INFO *insertInfo,            /* I Formatted inserts          */
    ARCS_MSG *pArcsMsg                  /* I ARCS msg. Table entry      */
){

    char sBadInsertInd[10] ;
    int i ;
    int iMaxMsgLength = MSG_MAX_LENGTH - 5 ;
    int iNumInserts ;
    INSERT_LIST_ENTRY *pInsertEntry ;
    CHAR *pcMsg ;        /* --> char in the fetched message text  */
    CHAR *pcXMsg ;       /* --> char in the expanded message text */
    CHAR *pcInsert ;     /* --> char in insert text               */
    char sNumBuf[3] ;
    int iInsert ;
 
    iNumInserts = insertInfo->iNumInserts ;
    pInsertEntry = insertInfo->insertList ;
 
    /*********************************************************************
    * Get message text in current language 
    **********************************************************************
    */
    pcMsg = pArcsMsg->sMsgText ;
 
    pcXMsg = pcXMessage ;
 
    /*********************************************************************
    * For each character in the message text 
    **********************************************************************
    */
    while ((*pcMsg != NULL_CHAR) &&
           (pcXMsg < pcXMessage + iMaxMsgLength)) {
        if (*pcMsg == INSERT_CHAR) {
            /*************************************************************
            * Insert character ($) found. Get insert number,   
            * and substitute the insert text from insert info. 
            **************************************************************
            */
            pcMsg++ ;

            if (*pcMsg == INSERT_CHAR) {
                *pcXMsg++ = *pcMsg++ ;
            }
            else if (isdigit(*pcMsg)) {
                memset(sNumBuf, NULL_CHAR, sizeof(sNumBuf)) ;
                sNumBuf[0] = *pcMsg++ ;

                if (isdigit(*pcMsg)) {
                    sNumBuf[1] = *pcMsg++ ;
                 }

                iInsert = atoi(sNumBuf) ;
 
                if ((iInsert < 1) || (iInsert > iNumInserts)) {

                    /*****************************************************
                    * write warning message to the log 
                    * - "Bad insert"                   
                    ******************************************************
                    */
                    if (iInsert > iNumInserts) {
                        rCsMsgPut(CS_MSGERR_INSERT_OMITTED,
                                   "%s %d %d",
                                   "vCsMsgBuild",
                                   pArcsMsg->wMsgId,
                                   iInsert) ;
                    }
                    else {
                        sprintf(sBadInsertInd, "%c%s",
                                INSERT_CHAR, sNumBuf) ;
 
                        rCsMsgPut(CS_MSGERR_INSERT_SYNTAX_ERROR,
                                   "%s %d %s",
                                   "vCsMsgBuild",
                                   pArcsMsg->wMsgId,
                                   sBadInsertInd) ;
                    }
                }
                else {
                    /* Move insert text into expanded message buffer */
                    pcInsert = pInsertEntry[iInsert - 1].sInsert ;
                    while ((*pcInsert != NULL_CHAR) &&
                         (pcXMsg < pcXMessage + iMaxMsgLength))
                        *pcXMsg++ = *pcInsert++ ;
                    pInsertEntry[iInsert - 1].bInsertUsed = TRUE ;

                    if (*pcInsert != NULL_CHAR) {
                        /* write warning message to the log */
                        rCsMsgPut(CS_MSGERR_MESSAGE_TOO_LONG,
                                   "%s %d %d",
                                   "vCsMsgBuild",
                                   pArcsMsg->wMsgId,
                                   MSG_MAX_LENGTH) ;
                    }
                }
            }
            else {
                /* write warning message to the log - "Bad insert" */
                sprintf(sBadInsertInd, "%c%c",
                              INSERT_CHAR, *pcMsg) ;
 
                rCsMsgPut(CS_MSGERR_INSERT_SYNTAX_ERROR, NULL,
                           "%s %d %s",
                           "vCsMsgBuild",
                           pArcsMsg->wMsgId,
                           sBadInsertInd) ;
 
                *pcXMsg++ = INSERT_CHAR ;
                *pcXMsg++ = *pcMsg++ ;
            }
        }
        else
            *pcXMsg++ = *pcMsg++ ; /* ordinary character, just move it */
    }

    *pcXMsg = NULL_CHAR ;
 
    /*********************************************************************
    * Determine which inserts were not used 
    **********************************************************************
    */
    for (i = 0 ; i < insertInfo->iNumInserts ; i++) {
        if (!(insertInfo->insertList[i].bInsertUsed)) {
            rCsMsgPut(CS_MSGERR_INSERT_NOT_USED, 
                       "%s %d %d %s",
                       "vCsMsgBuild",
                       pArcsMsg->wMsgId,
                       i + 1,
                       insertInfo->insertList[i].sInsert) ;
        }
    }
}
 
#ifdef INTERNAL_PROLOG
**************************************************************************
*-  Name: vCsMsgSend 
**************************************************************************
*
*-  Description:
*       Send the expanded message in seperate records
*
*-  Return Values:
*       None.
**************************************************************************
#endif

void
vCsMsgSend(
    ARCS_MSG *pArcsMsg,                 /* I ARCS msg Table Entry       */
    CHAR *sMessage                      /* I formatted message          */    
){

    BOOLEAN bToLog ;            /* send message to LOG?     */
    BOOLEAN bToConsole ;        /* send message to CONSOLE? */
    int  iIndent = 0 ;
    int  iRecLen ;
 
    bToLog = (pArcsMsg->wMsgDest & CS_MSG_DEST_LOG) ;
    bToConsole = (pArcsMsg->wMsgDest & CS_MSG_DEST_DISPLAY) ;
 
    /*********************************************************************
    * Divide the message into records and send 
    * each to the LOG, CONSOLE, or both.       
    **********************************************************************
    */

    if ( pArcsMsg->wMsgId == 0 ) {  /* msg 0 is insert text as is */
        vCsMsgRecOut(bToLog,
                      bToConsole,
                      sMessage,
                      iIndent,
                      strlen(sMessage)) ;
        return ;
    }

    while (*sMessage != NULL_CHAR) {
        iRecLen = strlen(sMessage) ;
 
        if (iRecLen > MAX_MSG_REC_LEN - iIndent) {
            for (iRecLen = MAX_MSG_REC_LEN - iIndent ;
                 (iRecLen > 0) && (sMessage[iRecLen - 1] != ' ') ;
                 iRecLen--) ;

            if (iRecLen < 1) {
                iRecLen = MAX_MSG_REC_LEN - iIndent ;
            }
        }
 
        vCsMsgRecOut(bToLog,
                      bToConsole,
                      sMessage,
                      iIndent,
                      iRecLen) ;
 
        sMessage += iRecLen ;
        iIndent = MSG_INDENT ;
    }
 
 
    return ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vCsMsgRecOut 
**************************************************************************
*
*-  Description:
*       Send a record of the expanded message
*
*-  Return Values:
*      None.
**************************************************************************
#endif

static void
vCsMsgRecOut(
    BOOLEAN bToLog,                     /* I To ARCS log flag           */
    BOOLEAN bToConsole,                 /* I To console flag            */
    CHAR *sMessage,                     /* I formatted message          */
    int  iIndent,                       /* I indentation count          */
    int  iRecLen                        /* I output record size         */
){

    size_t ocount ;
    int iNewRecLen ;
    char sWorkBuffer[MSG_MAX_LENGTH + MSG_INDENT + 3] ;
 
    memset(sWorkBuffer, ' ', iIndent) ;
    memcpy(sWorkBuffer + iIndent, sMessage, iRecLen) ;

#ifndef __MSDOS__
    sWorkBuffer[iIndent + iRecLen] = NEW_LINE ;
    iNewRecLen = iIndent + iRecLen + 1 ;
#else
    sWorkBuffer[iIndent + iRecLen] = CARRIAGE_RETURN ;
    sWorkBuffer[iIndent + iRecLen + 1] = NEW_LINE ;
    iNewRecLen = iIndent + iRecLen + 2 ;
#endif

    sWorkBuffer[iIndent + iNewRecLen] = NULL_CHAR ;
 
    if (bToLog && pCsCvt->pIoLogFile != NULL) {
        pCsCvt->pIoLogFile->IoFunctions->rCsLowLevelWrite(sWorkBuffer,
                                                        iNewRecLen,
                                                        1,
                                                        &ocount,
                                                        pCsCvt->pIoLogFile);
        rCsIoControl(pCsCvt->pIoLogFile->FileNo,CSIOCTL_FLUSH,0,NULL);
    }

    if (bToConsole ||
       (bToLog && pCsCvt->pIoLogFile == NULL)) {
        pCsCvt->pIoConsole->IoFunctions->rCsLowLevelWrite(sWorkBuffer,
                                                         iNewRecLen,
                                                         1,
                                                         &ocount,
                                                         pCsCvt->pIoConsole);
        rCsIoControl(pCsCvt->pIoConsole->FileNo,CSIOCTL_FLUSH,0,NULL);
    }
 
    return ;
}
 
 
#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: bRecursiveMessage
**************************************************************************
*
*-  Description:
*       Determine if a message is being recursively issued
*
*-  Return Values:
*       TRUE is message is recursive
*       FALSE if message is not recursive
**************************************************************************
#endif

static BOOLEAN
bCsRecursiveMessage(
    INT16 wMessageId,                    /* I Requested message ID       */
    MSG_STACK_ITEM *pmsHead
){

    MSG_STACK_ITEM *pmsSearch = pmsHead ;
    BOOLEAN bRecursive ;
    int iNameCount ;
 
    LIST_SEARCH_FORWARD(pmsHead,
                        pmsSearch,
                        pmsSearch->wMessageId == wMessageId) ;
 
    if (pmsSearch != pmsHead)
    {
        bRecursive = TRUE ;
        printf("wCsMsgPut: \
Message number %d was issued recursively. Stacked messages are: ",
               wMessageId) ;
 
        /***************************/
        /* Print the message stack */
        /***************************/
        for (pmsSearch = pmsHead->pNext, iNameCount = 0 ;
             pmsSearch != pmsHead ;
             pmsSearch = pmsSearch->pNext, iNameCount++)
        {
            if (iNameCount % 12 == 0)
                printf("\n    ") ;
            printf("%hu ", pmsSearch->wMessageId) ;
        }
        printf("\n") ;
    }
    else
        bRecursive = FALSE ;
 
    return bRecursive ;
}
 
#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vCsMsgPush 
**************************************************************************
*
*-  Description:
*       Push a message number on the message stack
*
*-  Return Values:
*       None.
**************************************************************************
#endif

static void
vCsPushMessageId(
    INT16 wMessageId,                    /* I message id                 */
    MSG_STACK_ITEM *pmsHead
){

    MSG_STACK_ITEM *pmsNewItem = NEW(MSG_STACK_ITEM) ;
 
    SLIST_INSERT(pmsNewItem, pmsHead) ;
    pmsNewItem->wMessageId = wMessageId ;
 
    return ;
}
 
#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vCsMsgPop 
**************************************************************************
*
*-  Description:
*       Pop a message number from the stack
*
*-  Return Values:
*      None.
**************************************************************************
#endif

static void
vCsPopMessageId(
    MSG_STACK_ITEM *pmsHead
){

    MSG_STACK_ITEM *pmsTopItem = pmsHead->pNext ;
 
    SLIST_DELETE(pmsTopItem, pmsHead) ;
 
    return ;
}

#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: rCsLogRetcodeMsg - Log retcode and error message.
**************************************************************************
*
*-  Description:
*       Places status and reason information from the specified return
*       code along with the specified label into the ARCS log.
*
*-  Return Values:
*       The supplied return code.
*
**************************************************************************
#endif

RETCODE
rCsLogRetcodeMsg(
    int     iCompId,
    RETCODE rc,
    char    *sMsg
){
#undef CompId
#define CompId (UWORD)iCompId

    CS_MSG_BEGIN
        0,
        "%s: Status %d, Reason %d",
        sMsg,STATUS(rc),REASON(rc)
    CS_MSG_END
    return(rc) ;
}
