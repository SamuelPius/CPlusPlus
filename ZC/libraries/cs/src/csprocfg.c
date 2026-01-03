#ifdef FILE_PROLOG
**************************************************************************
*- File: csprocfg.c
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved
*
*-  Description:
*       This file contains the functions required by csinit configuration
*       processing.
*
*-  Contents:
*       INTFUNC rCsProcessConfig    - Process the configuration file.
*       PRIVATE rOpenConfigFile     - Open the configuration file.
*       PRIVATE rKeyWordIO          - Process IO keywords
*       PRIVATE rKeyWordDeBug       - Process DeBug keywords
*   
**************************************************************************
#endif

#include <string.h>

#include "cs.h"
#include "csintrnl.h"

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */

MODULE_ID;

RETCODE rKeyWordIO(PARSED_STRING *) ;
RETCODE rKeyWordDeBug(PARSED_STRING *) ;
RETCODE rKeyWordMhShMemName(PARSED_STRING *) ;
RETCODE rKeyWordLockPrefix(PARSED_STRING *) ;
RETCODE rKeyWordDebugMem(PARSED_STRING *) ;

RETCODE rOpenConfigFile( void ) ;


struct _keyword_table {
    CHAR sKeyWord[SIZE_KEYWORD + 1];
    RETCODE (*keywordfun) (PARSED_STRING *) ;
};

static struct _keyword_table keyword_table[] = {
    { "IO",             rKeyWordIO },
    { "DeBug",          rKeyWordDeBug },
    { "MhShMemName",    rKeyWordMhShMemName },
    { "debugmem",       rKeyWordDebugMem },
    { "LockPrefix",     rKeyWordLockPrefix }
};
#define MAX_KEYWORDS    ((sizeof keyword_table)/(sizeof keyword_table[0]))

extern CS_CVT *pCsCvt;
extern IO_FUNCTIONS IoFileFunctions ;

struct ConfigStr  {
    struct ConfigStr *pNext ;
    char    sStr[1] ;
} ;
typedef struct ConfigStr CONFIG_STR ;
CONFIG_STR *GpCsConfigStrHead = NULL ;  /* string listhead */


#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: sConfigCloneStr - Clone string during configuration.
**************************************************************************
*
*-  Description:
*       Clones a string into dynamic storage.  If an equivalent string
*       is already known, returns a pointer to that string.  Does NOT
*       use standard CS_xALLOC storage mechanism - too much memory overhead.
*
*-  Return Values:
*       NULL - no string found and can''t allocate one
*       pointer to allocated (or existing) string.
**************************************************************************
#endif

char *
sConfigCloneStr(
    char    *sStr                       /* I  -> string to clone */
){
    CONFIG_STR  *pConfigStr ;           /* -> string we're scanning */

    for (pConfigStr = GpCsConfigStrHead ; pConfigStr != NULL ;
        pConfigStr = pConfigStr->pNext)  {
        if (strcmp(pConfigStr->sStr,sStr) == 0)  {  /* if we have a match */
            return(pConfigStr->sStr) ;  /* yield pointer */
        }
    }
/*
 * if we got this far, then no matching string exists.  allocate storage,  copy
 * string, link into list, and return pointer.  note that we don't add an extra
 * byte in the malloc() call like a canonical cloning operation would do
 * because it's already "allocated" by the sStr member of the CONFIG_STR
 * structure.
 */
    pConfigStr = malloc(sizeof (CONFIG_STR)+strlen(sStr)) ;
    if (pConfigStr != NULL)  {          /* if we got one */
        strcpy(pConfigStr->sStr,sStr) ; /* copy in the string */
        pConfigStr->pNext = GpCsConfigStrHead ; /* insert entry into */
        GpCsConfigStrHead = pConfigStr ;    /*  config string list (LIFO) */
        return(pConfigStr->sStr) ;      /* return pointer to cloned string */
    }
    return(NULL) ;                      /* sorry - no room */
}

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsProcessConfig
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*
*       RETCODE rCsProcessConfig (
*           void
*       );
*
*-  Description:
*       This function creates the IO_CONTROL block for the configuration
*       file.  Once created, the configuration file will be opened and
*       read in its entirety processing those statement required for
*       ARCS initialization.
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
*+  Revision History:
*   
**************************************************************************
#endif

RETCODE
rCsProcessConfig(
    void
){
    RETCODE rRetCode ;
    PARSED_STRING pString;
    unsigned wIndex;

    if ( !CS_SUCCESS(rRetCode = rOpenConfigFile()) ) {
        return rRetCode ;
    }

    while (CS_SUCCESS(rRetCode)) {
        rRetCode = rCsConfigRead(&pString) ;
        if(CS_SUCCESS(rRetCode)) {
            for (wIndex = 0; wIndex < MAX_KEYWORDS; wIndex++) {
                if(bCsStrMatch(pString.sToken[CONFIG_REC_KEY],
                                    keyword_table[wIndex].sKeyWord)) {
                    rRetCode = (*(keyword_table[wIndex].keywordfun))(&pString) ;
                    break ;
                }
            }
        }
        else {
            if ( (REASON(rRetCode)) != CS_IOERR_EOF ) {
                rRetCode = RETURN_CODE(CS_STATUS_FATAL, REASON(rRetCode)) ;            
            }
            else {
                rRetCode = CS_RETCODE_SUCCESS ;
                break ;
            }
        }
    }

    vCsConfigClose() ;
    return rRetCode ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rOpenConfigFile
**************************************************************************
*
*-  Description:
*       This function extracts the name of the configuration file from
*       the environment.  If an environment variable does not exist,
*       the default name of "ARCS.CFG" will be used.
*
*-  Return Values:
*       CS_STATUS_SUCCESS   CS_REASON_UNSPECIFIED
*       CS_STATUS_FATAL     CS_IOERR_IOCONTROL_ALLOC
*       CS_STATUS_FATAL     CS_CFG_OPEN_ERR
*       Return status and reason from rCsConfigOpen
**************************************************************************
#endif

RETCODE
rOpenConfigFile(
    void
){
    
    CHAR *sEnv;
    CHAR sFileName[SIZE_FILENAME+1] ;   /* possible config file name */

    /*********************************************************************
     * Allocate the IO control block.  If there were any problems
     * note it in the log and return
     *********************************************************************
     */
    if ( (pCsCvt->pIoConfigFile = CS_CALLOC(sizeof(IO_CONTROL))) == NULL ) {
        rCsMsgPut(CS_IOERR_IOCONTROL_ALLOC, NULL);
        return RETURN_CODE(CS_STATUS_FATAL, CS_IOERR_IOCONTROL_ALLOC) ;
    }
    if ((pCsCvt->pIoConfigFile->pFileInfo = 
            CS_CALLOC(sizeof (FILE_INFO))) == NULL)  {
        rCsMsgPut(CS_IOERR_IOCONTROL_ALLOC, NULL) ;
        return (RETURN_CODE(CS_STATUS_ERROR, CS_IOERR_IOCONTROL_ALLOC)) ;
    }


    pCsCvt->pArcsFiles[IO_ARCS_CONFIG].pIoControl = NULL ;
    pCsCvt->pIoConfigFile->pFileInfo->uwReferenceCount++ ;
    pCsCvt->pIoConfigFile->eIoType = IO_FILE ;
    pCsCvt->pIoConfigFile->FileNo = IO_ARCS_CONFIG ;
    pCsCvt->pIoConfigFile->IoFunctions = &IoFileFunctions ;

    sEnv = getenv(ARCS_ENV) ;

    /*********************************************************************
     * Extract the configuration file name from the environment.  If
     * it is not defined in the environment, use the default name as
     * defined in "csintrnl.h"
     *********************************************************************
     */
    if (sEnv != NULL) {
        if (sEnv[0] == '*')  {              /* if should use task name */
            strcpy(sFileName,pCsCvt->sTaskId) ;
            strcat(sFileName,&sEnv[1]) ;
            sEnv = sFileName ;
        }
        sCsStrClone(&pCsCvt->pIoConfigFile->pFileInfo->sFileName, sEnv) ;
    }
    else {
        sCsStrClone(&pCsCvt->pIoConfigFile->pFileInfo->sFileName, ARCS_NAME) ;
    }

    /*********************************************************************
     * Perform the actual open
     *********************************************************************
     */

    if ( !CS_SUCCESS(rCsConfigOpen()) ) {
        rCsMsgPut(CS_CONFIG_OPEN_ERR, "%s",
            pCsCvt->pIoConfigFile->pFileInfo->sFileName) ;
        return RETURN_CODE( CS_STATUS_FATAL, CS_CONFIG_OPEN_ERR ) ;
    }

    return CS_RETCODE_SUCCESS ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rKeyWordDebugMemSize - Process the "debugmem" keyword.
**************************************************************************
*
*-  Description:
*       This function processes the "debugmem" configuration file keyword
*
*-  Return Values:
**************************************************************************
#endif

RETCODE
rKeyWordDebugMem(
    PARSED_STRING *pString
){
    ULONGWORD   ulSize ;
    RETCODE     rc ;

    if (pString->wNumTokens < 1)  {     /* size not specified */
        ulSize = CS_DEBUG_MEMSIZE_DEFAULT ;
    }
    else  {
        ulSize = strtoul(pString->sToken[1],NULL,10) ;
    }
    rc = rCsDebugAttachMem(pCsCvt->sTaskId,ulSize,
        &pCsCvt->DebugSharedMemoryLock,&pCsCvt->pvDebugMemory) ;
    if (!CS_SUCCESS(rc))  {
        CS_LPRINTF("Debug shared mem attach failed reason %u\n",REASON(rc)) ;
    }
    return(CS_RETCODE_SUCCESS) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rKeyWordIO - Process the "IO" configuration keyword.
**************************************************************************
*
*-  Description:
*       This function processes the "IO" configuration file keyword
*
*-  Return Values:
*       CS_STATUS_FATAL     CS_ALLOC_FILENAME
*                           CS_CONFIG_IO_PARM_MISSING
*       CS_STATUS_NORMAL    CS_REASON_UNSPECIFIED
*
**************************************************************************
#endif

RETCODE
rKeyWordIO(
    PARSED_STRING *pString
){
    struct _io_filename *pFileInfo ;
    INT16    wIoType ;                       /* I/O type value */

    if (pString->wNumTokens < 3) {
        rCsMsgPut(CS_CONFIG_IO_PARM_MISSING, NULL) ;
        return RETURN_CODE(CS_STATUS_FATAL, CS_CONFIG_IO_PARM_MISSING);
    }

    wIoType = wCsGetFileType(pString->sToken[CONFIG_IO_TYPE]) ;

    if (wIoType < 0)  {                     /* if invalid I/O type */
        rCsMsgPut(CS_IOERR_INVALID_FILETYPE, "%s", 
            pString->sToken[CONFIG_IO_TYPE]) ;
        return(RETURN_CODE(CS_STATUS_ERROR,CS_IOERR_INVALID_FILETYPE)) ;
    }

    if ((pFileInfo = calloc(1,sizeof(struct _io_filename))) == NULL) {
        rCsMsgPut(CS_IOERR_ALLOC_FILENAME, NULL);
        return RETURN_CODE(CS_STATUS_FATAL, CS_IOERR_ALLOC_FILENAME) ;
    }
/*
 * clone the file name and resulting name strings into dynamic storage and
 * store pointers to both in the file info.
 */
    if (((pFileInfo->sFileName=sConfigCloneStr(
            pString->sToken[CONFIG_IO_FILE])) != NULL) &&
        ((pFileInfo->sResultName=sConfigCloneStr(
            pString->sToken[CONFIG_IO_FILENAME])) != NULL))  {
        pFileInfo->next = pCsCvt->filenames ;   /* link into filename */
        pCsCvt->filenames = pFileInfo ;     /*  list (LIFO) */
        pFileInfo->wIoType = wIoType ;      /* set I/O type */
        return(CS_RETCODE_SUCCESS) ;        /* success */
    }
    else  {                                 /* couldn't clone the string */
        if (pFileInfo->sFileName != NULL)  {    /* if we had a file name */
            free(pFileInfo->sFileName) ;    /* drop it */
        }
        if (pFileInfo->sResultName != NULL)  {  /* if we had a result name */
            free(pFileInfo->sResultName) ;  /* drop it */
        }
        free(pFileInfo) ;                   /* drop file info */
        rCsMsgPut(CS_IOERR_ALLOC_FILENAME, NULL);
        return RETURN_CODE(CS_STATUS_FATAL, CS_IOERR_ALLOC_FILENAME) ;
    }
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rKeyWordDeBug
**************************************************************************
*
*-  Description:
*       This function processes the "DeBug" configuration file keyword.
*
*-  Return Values:
*      None.
**************************************************************************
#endif

RETCODE
rKeyWordDeBug(
    PARSED_STRING *pString
){

    INT16 wIdx;

    /*********************************************************************
     * Ensure the proper number of tokens are present.
     *********************************************************************
     */
    if (pString->wNumTokens < 3) {
        rCsMsgPut(CS_CONFIG_DEBUG_PARM_MISSING, NULL) ;
        return CS_RETCODE_SUCCESS ;
    }

    /*********************************************************************
     * Validate the component mnemonic
     *********************************************************************
     */
    for (wIdx = 0; wIdx < MAX_COMPONENTS; wIdx++) {
        if ( (bCsStrMatch(CompIdTable[wIdx].sMnemonic,
                             pString->sToken[CONFIG_DEBUG_COMP])) ) {
            break;
        }
    }

    if (wIdx == MAX_COMPONENTS) {
        rCsMsgPut(CS_CONFIG_DEBUG_COMPONENT, "%s",
            pString->sToken[CONFIG_DEBUG_COMP]) ;
        return CS_RETCODE_SUCCESS ;
    }

    /*********************************************************************
     * if function trace remember it
     *********************************************************************
     */
    if ( (bCsStrMatch("functiontrace",
                pString->sToken[CONFIG_DEBUG_TYPE])) ) {
        CompIdTable[wIdx].uDbugEntryExit = TRUE ;
        return CS_RETCODE_SUCCESS ;
    }
    
    /*********************************************************************
     * if data dump remember it
     *********************************************************************
     */
    if ( (bCsStrMatch("datadump",
                pString->sToken[CONFIG_DEBUG_TYPE])) ) {
        CompIdTable[wIdx].uDbugDump = TRUE ;
        return CS_RETCODE_SUCCESS ;
    }

    /*********************************************************************
     * if comment tracing remember it
     *********************************************************************
     */
    if ( (bCsStrMatch("comment",
                pString->sToken[CONFIG_DEBUG_TYPE])) ) {
        CompIdTable[wIdx].uDbugComment = TRUE ; 
        return CS_RETCODE_SUCCESS ;
    }

    /*********************************************************************
     * invalid debug type.  Note it in the log and keep on trucking
     *********************************************************************
     */
    rCsMsgPut(CS_CONFIG_DEBUG_TYPE, "%s",
            pString->sToken[CONFIG_DEBUG_TYPE]) ;
    return CS_RETCODE_SUCCESS ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rKeyWordMhShMemName - Alter MH shared memory name
**************************************************************************
*
*-  Description:
*       This function alters the MH shared memory name in the CVT.
*
*-  Return Values:
*       CS_STATUS_FATAL:
*           CS_FAILED_MEMORY_ALLOCATION - Could not clone MH shared memory
*                                         name string.
*           CS_CONFIG_IO_PARM_MISSING   - MH shared memory name missing
*
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED       - MH shared memory name altered
**************************************************************************
#endif

RETCODE
rKeyWordMhShMemName(
    PARSED_STRING   *pString
){
    if (pString->wNumTokens != 2) {
        rCsMsgPut(CS_CONFIG_IO_PARM_MISSING, NULL) ;
        return RETURN_CODE(CS_STATUS_FATAL, CS_CONFIG_IO_PARM_MISSING);
    }
    if (sCsStrClone(&pCsCvt->sMhSharedMemoryName,pString->sToken[1]) == NULL)  {
        return(RETURN_CODE(CS_STATUS_FATAL,CS_FAILED_MEMORY_ALLOCATION)) ;
    }
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rKeyWordLockPrefix - Alter lock prefix string.
**************************************************************************
*
*-  Description:
*       This function alters the lock prefix string in the CVT.
*
*-  Return Values:
*       CS_STATUS_FATAL:
*           CS_FAILED_MEMORY_ALLOCATION - Could not clone lock prefix string.
*           CS_CONFIG_IO_PARM_MISSING   - Lock prefix string missing.
*
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED       - Lock prefix string altered
**************************************************************************
#endif

RETCODE
rKeyWordLockPrefix(
    PARSED_STRING   *pString
){
    if (pString->wNumTokens != 2) {
        rCsMsgPut(CS_CONFIG_IO_PARM_MISSING, NULL) ;
        return RETURN_CODE(CS_STATUS_FATAL, CS_CONFIG_IO_PARM_MISSING);
    }
    if (sCsStrClone(&pCsCvt->sLockPrefix,pString->sToken[1]) == NULL)  {
        return(RETURN_CODE(CS_STATUS_FATAL,CS_FAILED_MEMORY_ALLOCATION)) ;
    }
    return(RETURN_CODE(CS_STATUS_SUCCESS,CS_REASON_UNSPECIFIED)) ;
}
