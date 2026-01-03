#ifdef FILE_PROLOG
**************************************************************************
*- File: mhinit.c - Message Handler initialization
**************************************************************************
*  Copyright (c) 1991, 1992 Science Applications International Corporation
*  All rights reserved
*
*-  Description:
*       This file contains the function for the message handler
*       initialization, and it''s supporting functions.
*
*-  Contents:
*       INTERNAL rMhInit          - MH initialization
*       PRIVATE  rKeyWordTask     - "task" keyword processor
*       PRIVATE  rKeyWordMsgSize  - "msgsize" keyword processor
*       PRIVATE  rKeyWordDist     - "dist" keyword processor
*       PRIVATE  rKeyWordRecip    - "recip" keyword processor
*       PRIVATE  rKeyWordRoute    - "route" keyword processor
*       PRIVATE  rKeyWordDefRoute - "defaultroute" keyword processor
*       PRIVATE  pFindDistList    - find a dist list
*       PRIVATE  pFindDistDestId  - find a destid in a dist list
*       PRIVATE  pFindNotifyQ     - find an interim notify queue
*       PRIVATE  pAllocDistList   - allocate dist list
*       PRIVATE  AsciiToNumeric   - convert ascii string to numeric
*       PRIVATE  rAddDistList     - add dist list to interim Queue
*       PRIVATE  rAddNotifyQ      - add notify q to interim Queue
*       PRIVATE  vCopyDistLists   - copy dist lists to shared mem.
*       PRIVATE  vCopyNotifyQueue - copy notify queues
*       PRIVATE  vFormatMsgBufs   - format message buffers
*   
**************************************************************************
#endif

#include <stdlib.h>
#include <string.h> 
#ifdef NOS
#include <mem.h>
#endif

#include "cs.h"
#include "mhintrnl.h"
#include    "csintrnl.h"                    /* CS internal definitions */

#define CFG_DIST_NAME               1
#define CFG_DEST_ID                 2
#define CFG_PRIORITIES              3
#define CFG_MAX_MSGS                4
#define CFG_TASK_STATUS             5

#define CFG_RECIP_DIST_NAME         1
#define CFG_RECIP_DEST_NAME         2

#define CFG_ROUTE_LOW_DEST          1
#define CFG_ROUTE_HIGH_DEST         2
#define CFG_ROUTE_DIST_NAME         3

#define CFG_TFM_DEST_ID             1

#define CFG_MIN_TOKENS_TFM          2
#define CFG_MIN_TOKENS_TASK         3
#define CFG_MIN_TOKENS_DIST         3
#define CFG_MIN_TOKENS_MSGSIZE      2
#define CFG_MIN_TOKENS_RECIP        3
#define CFG_MIN_TOKENS_ROUTE        4
#define CFG_MIN_TOKENS_DEFROUTE     2

#define DEFAULT_MESSAGE_SIZE            MH_MAX_MSG_SIZE

#ifdef QUEUE_ADDRESS_MODULUS
#define QUAD_WORD_LEN(_n) (_n % QUEUE_ADDRESS_MODULUS)
#else
#define QUAD_WORD_LEN(_n) (0)
#endif

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;

typedef struct _interim_dist {
    struct _interim_dist *pNext PACKED ;        /* next link */
    DIST_LIST            *pDistList  PACKED ;   /* dist list */
} INTERIM_DIST ;

typedef struct _interim_notify {
    struct _interim_notify *pNext  PACKED ;     /* next interim notify */
    TASK_NTFCN_BLOCK       *pNotifyQ  PACKED ;  /* notify queue header     */
} INTERIM_NOTIFYQ ;

typedef struct {
    INTERIM_DIST    *pInterimDist  PACKED ;     /* interim dist list anchor */
    INTERIM_NOTIFYQ *pInterimNotifyQ  PACKED ;  /* interim notify q hdr anchor */
    INTERIM_NOTIFYQ *pInterimNotifyLast  PACKED ; /* last notify q hdr */
    P_SHMEM         pShMemWrk  PACKED ;         /* shared memory work pointer */
    OFFSET          oNotifyQueue  PACKED ;      /* offset to last notify q hdr */
    ULONGWORD       ulMsgBlockCount  PACKED ;   /* accumulated msg buffer count */
    CHAR            *pFirstMessage  PACKED ;    /* pointer to first msg buffer */
    ULONGWORD       ulwSizeSharedMem  PACKED ;  /* accumulated shared mem size */
    UWORD           uwNumDistLists PACKED ;     /* # of dist lists */
} INTERIM_BASE ;

struct _keyword_tab {
    char    *sKeyWord  PACKED ;
    RETCODE (*pKeyWordFunc) (PARSED_STRING *, INTERIM_BASE *)  PACKED ;
} ;

static RETCODE rKeyWordTFM(PARSED_STRING *, INTERIM_BASE *) ;
static RETCODE rKeyWordTask(PARSED_STRING *, INTERIM_BASE *) ;
static RETCODE rKeyWordDist(PARSED_STRING *, INTERIM_BASE *) ;
static RETCODE rKeyWordMsgSize(PARSED_STRING *, INTERIM_BASE *) ;
static RETCODE rKeyWordRecip(PARSED_STRING *, INTERIM_BASE *) ;
static RETCODE rKeyWordRoute(PARSED_STRING *, INTERIM_BASE *) ;
#if 0
static RETCODE rKeyWordDefRoute(PARSED_STRING *, INTERIM_BASE *) ;
#endif

static struct _keyword_tab KeyWordTable[] = {
    {"task",            rKeyWordTask},
    {"tfm",             rKeyWordTFM },
    {"dist",            rKeyWordDist},
    {"msgsize",         rKeyWordMsgSize},
    {"recip",           rKeyWordRecip},
    {"route",           rKeyWordRoute}
#if 0
    {"defaultroute",    rKeyWordDefRoute}
#endif
}  ;
#define KEYWORD_COUNT   sizeof(KeyWordTable) / sizeof(KeyWordTable[0])  
/*
 * when a new distribution list is created (task, route, dist keywords) the
 * value of GMhTfmDestId is stored in the distlist.  GAllTfmDestId is set
 * whenver an MH TASK TFM or MH DIST TFM is encountered - and there should
 * be only one of these per configuration.
 */
static  DESTID  GMhTfmDestId = 0 ;  /* TFM destination id for distlists */
static  DESTID  GAllTfmDestId = 0 ; /* routes to all TFM''s */
static  UWORD   uwMessageSize = DEFAULT_MESSAGE_SIZE ;
static  MH_SM_MAP *GpMhSharedMemory ;   /* for use with qsort() */

static INTERIM_DIST *pFindDistList(INTERIM_BASE *, CHAR *) ;
static INTERIM_DIST *pFindDistDestId(INTERIM_BASE *, DESTID) ;
static INTERIM_NOTIFYQ *pFindNotifyQ(INTERIM_BASE *, DESTID) ;
static DIST_LIST *pAllocDistList(COUNT) ;
static RETCODE rAddDistList(INTERIM_BASE *, DIST_LIST *) ;
static RETCODE rAddNotifyQ(INTERIM_BASE *, TASK_NTFCN_BLOCK *) ;
UWORD AsciiToNumeric(CHAR *) ;
static void vCopyDistLists(INTERIM_BASE *, MH_SM_MAP *) ;
static void vCopyNotifyQueue(INTERIM_BASE *, MH_SM_MAP *) ;
static void vFormatMsgBufs(INTERIM_BASE *, MH_SM_MAP *) ;
static void vPopulateDistIndex(MH_SM_MAP *) ;
/*
 * external data.
 */
extern CS_CVT *pCsCvt ;                 /* -> CS CVT */

#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rMhInit
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*
*       RETCODE rMhInit( 
*           void
*       ) ;
*
*-  Description:
*       This function creates the Message Handlers shared memory area.
*       Because this area will be mapped into different virtual addresses
*       for each user of Message Handler, offsets into the shared memory
*       are used as opposed to actual pointers.  
*
*       The shared memory is formatted as follows:
*           Prefix: The prefix contains the offsets to the list of
*               dist structures, notify queues, the list head for
*               the free message buffer queue, and the destination id
*               for the transaction file manager.
*
*           Dist Entries: There is a Dist structure for each destination
*               defined in the configuration file. At the end of each 
*               entry are the offsets to the notify queues that are
*               associated with the dist list.
*
*           Notify Queues: The messages queues for each unique destination.
*               Each queue is divided into sub queues, one for each 
*               priority.  Each sub queue has offsets to the actual
*               message for that destination.  The max messages for each
*               destination is dependent upon individual configuration
*               file entries.
*
*           Message Buffers: The number of message buffers is determined
*               by the max_messages parameters on the individual 
*               configuration record.  Upon exit, these buffers are linked
*               together and form the free buffer queue.
*
*-  Algorithm:
*       CALL rCsInit for Common Services Initialization.
*
*       IF not Success status THEN
*           RETURN with Status and Reason Code from rCsInit.
*       ENDIF.
*
*       CALL rCsConfigOpen to open the configuration file.
*
*       IF not Success status THEN
*           RETURN with Status and Reason Code from rCsConfigOpen.
*       ENDIF.
*
*       WHILE not end of configuration file LOOP
*           CALL rCsConfigRead to read a configuration record.
*
*           IF not Success status THEN
*               CALL vCsConfigClose to close configuration file.
*               RETURN Status and Reason Code from rCsConfigRead.
*           ENDIF.
*
*           IF "task" configuration record THEN
*               IF taskid in configuration record is duplicate dest_id THEN
*                   CALL rCsMsgPut for message MH_INIT_DUPLICATE_DEST.
*                   RETURN with CS_STATUS_ERROR MH_INIT_DUPLICATE_DEST.
*               ENDIF.
*
*               Create interim dist_list structure.
*               Create interim notify_queue structure.
*           ENDIF.
*
*           IF "dist" configuration record THEN
*               IF dist_id in configuration record is duplicate dist_id THEN
*                   CALL rCsMsgPut for message MH_INIT_DUPLICATE_DIST.
*                   RETURN with CS_STATUS_ERROR MH_INIT_DUPLICATE_DIST.
*               ENDIF.
*
*               IF dest_id in configuration record is duplicate dest_id THEN
*                   CALL rCsMsgPut for message MH_INIT_DUPLICATE_DEST.
*                   RETURN with CS_STATUS_ERROR MH_INIT_DUPLICATE_DEST.
*               ENDIF.
*
*               Create interim dist_list structure.
*           ENDIF.
*
*           IF "recip" configuration record THEN
*               IF dist_id not previously specified THEN
*                   CALL rCsMsgPut for message MH_INIT_UNKNOWN_DIST.
*                   RETURN CS_STATUS_ERROR MH_INIT_UNKNOWN_DIST.
*               ENDIF.
*
*               Create reallocate DIST to accomodate additional 
*                   notification queue offset.
*           ENDIF.
*
*           IF "route" configuration record THEN
*               IF dest_id not previously specified THEN
*                   CALL rCsMsgPut with MH_INIT_UNKNOWN_DEST.
*                   RETURN CS_STATUS_ERROR MH_INIT_UNKNOWN_DIST.
*               ENDIF.
*
*               Create interim dist_list structure.
*           ENDIF.
*
*           IF "defaultroute" configuration record THEN
*               IF dest_id not previously specified THEN
*                   CALL rCsMsgPut with MH_INIT_UNKNOWN_DEST.
*                   RETURN CS_STATUS_ERROR MH_INIT_UNKNOWN_DIST.
*               ENDIF.
*               
*               Create interim dist_list structure.
*           ENDIF.
*
*       ENDLOOP.
*
*       CALL vCsConfigClose to close the congfiguration file.
*
*       Calculate size of shared memory based on the number of dest_id
*           interim structures, number of interim notify_queue structures,
*           and number of messages buffer and message buffer size.
*
*       CALL rCsCreateMapMem to create shared Message Handler shared memory.
*
*       IF not CS_STATUS_SUCCESS THEN
*           CALL rCsMsgPut for MH_INIT_SHARED_MEM_FAILED.
*           RETURN with CS_STATUS_ERROR MH_INIT_SHARED_MEM_FAILED.
*       ENDIF.
*
*       Format shared memory from interim structures.
*       Format remained of shared memory as messages buffers.
*       Free memory used by interim structures.
*
*       RETURN with CS_STATUS_SUCCESS CS_REASON_UNSPECIFIED
*
*-  Implicit Inputs:
*       ARCS Configuration file.
*              
*-  Implicit Outputs:
*       Message Handler shared memory area.
*              
*-  Return Values:
*       Status and Reason Code from rCsInit
*       Status and Reason Code from rCsConfigOpen
*       Status and Reason Code from rCsConfigRead
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR:
*           MH_INIT_DUPLICATE_DEST
*           MH_INIT_DUPLICATE_DIST
*           MH_INIT_UNKNOWN_DIST
*           MH_INIT_UNKNOWN_DEST
*           MH_INIT_SHARED_MEM_FAILED
*           MH_INIT_MISSING_TOKENS
*           MH_INIT_ALLOC_ERROR
*           MH_INIT_CREATE_DIST_FAILED
*           MH_INIT_CREATE_NOTQUEUE_FAILED
*           MH_INIT_INVALID_TOKEN
*           MH_INIT_NO_CONFIG_INFO
*              
*-  Messages Generated:
*       MH_INIT_DUPLICATE_DEST
*       MH_INIT_DUPLICATE_DIST
*       MH_INIT_UNKNOWN_DIST
*       MH_INIT_UNKNOWN_DEST
*       MH_INIT_SHARED_MEM_FAILED
*       MH_INIT_MISSING_TOKENS
*       MH_INIT_ALLOC_ERROR
*       MH_INIT_INVALID_TOKEN
*       MH_INIT_NAME_NOT_FOUND
*       MH_INIT_NAME_ERROR
*       MH_INIT_NO_CONFIG_INFO
*              
*+  External Calls Referenced:
*       vCsConfigClose
*       rCsConfigOpen
*       rCsConfigRead
*       rCsCreateMapMem
*       rCsInit
*       rCsMsgPut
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
*       None.
*
*+  Revision History:
*   
**************************************************************************
#endif


RETCODE rMhInit1(void) ;

RETCODE
rMhInit(
    void
){
    RETCODE rc ;

    if (!(CS_SUCCESS(rc=rCsInit())))  {
        return(rc) ;
    }

#if defined(MH_SM_LOCK)
    if (!CS_SUCCESS(rc=rMhSharedMemoryLockOpen()))  {
        CS_LPRINTF("Shared memory lock open failed reason %u\n",REASON(rc)) ;
        return(rc) ;
    }
    if (!CS_SUCCESS(rc=rMhLockMhSharedMemory()))  {
        CS_LPRINTF("Shared memory lock failed reason %u\n",REASON(rc)) ;
        return(rc) ;
    }
#endif

    rc = rMhInit1() ;

#if defined(MH_SM_LOCK)
    rMhUnlockMhSharedMemory() ;
#endif

    return(rc) ;
}

RETCODE
rMhInit1( 
    void
){
    RETCODE         rRetCode ;
    PARSED_STRING   ParsedString ;
    INTERIM_BASE    *pInterimBase ;
    unsigned        i ;
    MH_SM_MAP       *pMhShrMem ;

#ifndef NOS
    INTERIM_DIST    *pInterimDist ;
#endif

    pInterimBase = (INTERIM_BASE *)CS_CALLOC(sizeof(INTERIM_BASE)) ;
    pInterimBase->ulwSizeSharedMem = sizeof(MH_SM_MAP) ;
    pInterimBase->oNotifyQueue = sizeof(MH_SM_MAP) ;

    /*********************************************************************
     * open the configuration file
     *********************************************************************
     */
    if ( !(CS_SUCCESS(rRetCode = rCsConfigOpen() ) ) ) {
        return rRetCode ;
    }    

    /*********************************************************************
     * process the configuration file. if the configuration keyword is
     * in the keyword table, call the appropriate processor function.
     * if the keyword processor function encounters an error, the
     * configuration file is close, and the status and reason codes
     * returned to our caller. 
     *********************************************************************
     */

    while ( CS_SUCCESS(rRetCode) ) {
        if ( (CS_SUCCESS(rRetCode = rCsConfigRead(&ParsedString) ) ) ) {
            for (i = 0; i < KEYWORD_COUNT; i++) {
                if( (bCsStrMatch(KeyWordTable[i].sKeyWord,
                        ParsedString.sToken[0])) ) {
                    rRetCode = KeyWordTable[i].pKeyWordFunc(&ParsedString,
                                                    pInterimBase) ;
                    if( !CS_SUCCESS(rRetCode)){
                        vCsConfigClose() ;
                        return rRetCode ;                       
                    }
            
                    break ;
                }
            }
        }   
    }

    /*********************************************************************
     * close the configuration file
     *********************************************************************
     */
    vCsConfigClose() ;


    /*********************************************************************
     * if there was error processing configuration file, return
     *********************************************************************
     */
    if ( !CS_SUCCESS(rRetCode) && 
         REASON(rRetCode) != CS_IOERR_EOF) {

        return rRetCode ;       
    }


    /*********************************************************************
     * ensure that at least one distribution list and notification queue
     * were created 
     *********************************************************************
     */
    if (pInterimBase->pInterimDist == NULL) {
        rCsMsgPut(MH_INIT_NO_CONFIG_INFO, "%s", "DIST List") ;
        return RETURN_CODE(CS_STATUS_FATAL, MH_INIT_NO_CONFIG_INFO) ;
    }
    else {
        if (pInterimBase->pInterimNotifyQ == NULL) {
            rCsMsgPut(MH_INIT_NO_CONFIG_INFO, "%s", "Notification Queues") ;
            return RETURN_CODE(CS_STATUS_FATAL, MH_INIT_NO_CONFIG_INFO) ;
        }
    }

    /*********************************************************************
     * calculate the shared memory size
     *********************************************************************
     */
    pInterimBase->ulwSizeSharedMem += 
            (ULONGWORD)pInterimBase->ulMsgBlockCount *
            (ULONGWORD)MH_MAX_MSG_BLOCK_SIZE+
            ((ULONGWORD)pInterimBase->uwNumDistLists*sizeof (OFFSET)) ;


#ifndef NOS
    pInterimDist = pInterimBase->pInterimDist ;

    while (pInterimDist != NULL) {
        pInterimBase->ulwSizeSharedMem += 
            QUAD_WORD_LEN(pInterimDist->pDistList->NtfcnQIndexes) ;
        pInterimDist = pInterimDist->pNext ;
    }
#endif

    /*********************************************************************
     * allocate the shared memory.  if we didn''t create it, then fail.
     *********************************************************************
     */
    if (!(CS_SUCCESS(rRetCode = rCsCreateMapMem(
                                        pCsCvt->sMhSharedMemoryName,
                                        pInterimBase->ulwSizeSharedMem,
                                        (void**)&pMhShrMem,
                                        0,
                                        0)))) {

        rCsMsgPut(MH_INIT_SHR_MEM_ALLOC_FAIL, "%d", REASON(rRetCode)) ;
        return RETURN_CODE(CS_STATUS_FATAL, REASON(rRetCode)) ;
    }
    else if (REASON(rRetCode) != CS_REASON_CREATED)  {  /* if didn't create */
        rCsMsgPut(MH_INIT_DUPLICATE_SHMEM,NULL) ;
        return RETURN_CODE(CS_STATUS_FATAL,MH_INIT_DUPLICATE_SHMEM) ;
    }

    /*********************************************************************
     * copy the task notification queue headers to shared memory
     *********************************************************************
     */
    vCopyNotifyQueue(pInterimBase, pMhShrMem) ;

    /*********************************************************************
     * format the free message buffer pool
     *********************************************************************
     */
    vFormatMsgBufs(pInterimBase, pMhShrMem) ;
    
    /*********************************************************************
     * copy dist lists to shared memory
     *********************************************************************
     */
    vCopyDistLists(pInterimBase, pMhShrMem) ;
    /*
     * stash the dist list index offset in the map, and populate it.
     */
    pMhShrMem->oDistIndex = MH_SM_OFFSET(pInterimBase->pShMemWrk,pMhShrMem) ;
    vPopulateDistIndex(pMhShrMem) ;    
    CS_LPRINTF("MH memory size is %lu\n",pInterimBase->ulwSizeSharedMem) ;
    CS_FREE(pInterimBase) ;

    /*********************************************************************
     * copy transaction file manager''s destination id to shared memory
     *********************************************************************
     */
    pMhShrMem->MhTfmDestId = GAllTfmDestId;

    return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;
} 

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: iDistCompare - Compare two distribution list low DestIds.
**************************************************************************
*
*-  Description:
*       Given two pointers to distribution list OFFSETS, compare the low
*       DestId values and return their relationship.
*
**************************************************************************
#endif

static int
iDistCompare(
    const void *p1,
    const void *p2
){
    OFFSET  oDist1 = *((OFFSET *)p1) ;
    OFFSET  oDist2 = *((OFFSET *)p2) ;
    DIST_LIST *pDist1 = MH_SM_ADDRESS(oDist1,GpMhSharedMemory) ;
    DIST_LIST *pDist2 = MH_SM_ADDRESS(oDist2,GpMhSharedMemory) ;

    return(pDist1->DestIdLow-pDist2->DestIdLow) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vPopulateDistIndex - Populate distribution list index.
**************************************************************************
*
*-  Description:
*       Given a pointer to the MH shared memory, populate the associated
*       distribution list index.
*
**************************************************************************
#endif

static void
vPopulateDistIndex(
    MH_SM_MAP   *pMhShMem
){
    DIST_LIST   *pDist ;                    /* -> distribution list */
    OFFSET      *pDistIndex ;
    int         iNumDistLists ;

    pDistIndex = MH_SM_ADDRESS(pMhShMem->oDistIndex,pMhShMem) ;
    /*
     * loop through the dist lists and populate the index with the offset
     * of each.
     */
    iNumDistLists = 0 ;
    pDist = MH_SM_ADDRESS(pMhShMem->oFirstDist,pMhShMem) ;
    for (;;)  {
        pDistIndex[iNumDistLists++] = MH_SM_OFFSET(pDist,pMhShMem) ;
        if (pDist->LenNext == 0)  {         /* if last list */
            break ;                         /* we're done */
        }
        pDist = MH_SM_ADDRESS(pDist->LenNext,pDist) ;
    }
    /*
     * now sort the array into ascending order based on the low end of the
     * DestId range in each distribution list.
     */
    GpMhSharedMemory = pMhShMem ;           /* sorry - qsort is impoverished */
    qsort(pDistIndex,iNumDistLists,sizeof (OFFSET),iDistCompare) ;
    pMhShMem->uwNumDistLists = iNumDistLists ;
#if defined(DISPLAY_DIST_INDEX)
/* display the DestId values through the newly sorted index. */
    { int i ;
    for (i=0 ; i<iNumDistLists ; i++)  {
        pDist = MH_SM_ADDRESS(pDistIndex[i],pMhShMem) ;
        printf("%d: %u-%u\n",i,pDist->DestIdLow,pDist->DestIdHigh) ;
    }
    }
#endif
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rKeyWordTFM - "tfm" keyword processor
**************************************************************************
*
*-  Description:
*       This function is the "tfm" keyword processor.  When a "tfm"
*       keyword is encountered, the specified destination ID is stored as
*       the current TFM DestID.  This is used by "TASK" keywords to bind
*       the task to its TFM.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR:
*           MH_INIT_MISSING_TOKENS
*
**************************************************************************
#endif

static RETCODE
rKeyWordTFM(
    PARSED_STRING *pParsedString,       /* I -> parsed config rec */
    INTERIM_BASE  *pInterimBase         /* I base interim struct */
){
    // unused parameter
    (void)pInterimBase;
    
    /*********************************************************************
     * if we don't have the minimum amount of tokens, return
     *********************************************************************
     */ 
    
    if (pParsedString->wNumTokens < CFG_MIN_TOKENS_TFM){
        rCsMsgPut(MH_INIT_MISSING_TOKENS, "%s %d",
                  pParsedString->sToken[0],
                  CFG_MIN_TOKENS_TFM) ;
        pInterimBase = 0 ;              /* quiet compiler */        
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_MISSING_TOKENS) ;
    }  
    GMhTfmDestId = AsciiToNumeric(pParsedString->sToken[CFG_TFM_DEST_ID]) ;

    return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rKeyWordTask - "task" keyword processor
**************************************************************************
*
*-  Description:
*       This function is the "task" keyword processor.  When a "task"
*       keyword is encountered, a dist list entry is created with
*       a single notification offset.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR:
*           MH_INIT_MISSING_TOKENS
*           MH_INIT_DUPLICATE_DIST
*           MH_INIT_CREATE_DIST_FAILED
*
**************************************************************************
#endif

static RETCODE
rKeyWordTask(
    PARSED_STRING *pParsedString,       /* I -> parsed config rec */
    INTERIM_BASE  *pInterimBase         /* I base interim struct */
){

    DIST_LIST        *pDistList ;
    TASK_NTFCN_BLOCK *pNotifyQueueHdr ;
    DESTID           DestId ;
    RETCODE          rRetCode ;
    COUNT            MaxMsgs, NumPrty ;
    UWORD            uwStatus ;         /* task status */
    ULONGWORD        ulTemp ;           /* a temp */

    /*********************************************************************
     * if we don''t have the minimum amount of tokens, return
     *********************************************************************
     */ 
    if (pParsedString->wNumTokens < CFG_MIN_TOKENS_TASK){
        rCsMsgPut(MH_INIT_MISSING_TOKENS, "%s %d",
                  pParsedString->sToken[0],
                  CFG_MIN_TOKENS_TASK) ;
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_MISSING_TOKENS) ;
    }  
     
    /*********************************************************************
     * if there is a dist list with the same task name then write a 
     * message to the arcs log and return
     *********************************************************************
     */
    if ((pFindDistList(pInterimBase, 
                pParsedString->sToken[CFG_DIST_NAME])) ) {
        rCsMsgPut(MH_INIT_DUPLICATE_DIST, "%s %s",  
                  pParsedString->sToken[CFG_DIST_NAME],
                  pParsedString->sToken[CFG_DEST_ID]) ;
        
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_DUPLICATE_DIST) ;                                           
    }

    /*********************************************************************
     * ensure we have a valid dest id
     *********************************************************************
     */
    DestId = AsciiToNumeric(pParsedString->sToken[CFG_DEST_ID]) ;

    if (DestId == 0) {
        rCsMsgPut(MH_INIT_INVALID_TOKEN, "%s %s",
                        pParsedString->sToken[CFG_DEST_ID],
                        pParsedString->sToken[0]) ;
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_INVALID_TOKEN) ;                                        
    }

    /*********************************************************************
     * ensure we don''t have a duplicate dest id
     *********************************************************************
     */

    if ((pFindNotifyQ(pInterimBase, DestId)) ){
       rCsMsgPut(MH_INIT_DUPLICATE_DEST, "%d %s %s",
                       DestId,
                       pParsedString->sToken[0],
                       pParsedString->sToken[CFG_DIST_NAME]) ;

       return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_DUPLICATE_DEST) ;
    }
    /*********************************************************************
     * if TFM task THEN set TFM destination ID 
     *********************************************************************
     */
    if(
        bCsStrMatch(
            pParsedString->sToken[CFG_DIST_NAME],
            MH_TFM_TASK_NAME
        )){
        GAllTfmDestId = DestId;  /* hold until MH_SM_MAP allocated */
    }
    /*********************************************************************
     * set max messages, number of priorities, and initial task status.
     *********************************************************************
     */
    MaxMsgs = MH_MAX_MSGS ;
    NumPrty = MH_DEFAULT_PRIORITIES ;
    uwStatus = 0 ;

    if (pParsedString->wNumTokens > CFG_PRIORITIES) {
        if (pParsedString->sToken[CFG_PRIORITIES][0] != '*') {
            NumPrty = 
                AsciiToNumeric(pParsedString->sToken[CFG_PRIORITIES]) ;
            if (NumPrty == 0) {
                rCsMsgPut(MH_INIT_INVALID_TOKEN, "%s %s",
                    pParsedString->sToken[CFG_PRIORITIES],
                    pParsedString->sToken[0]) ;
                return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_INVALID_TOKEN) ;                                        
            }
        }
    }
       
    if (pParsedString->wNumTokens > CFG_MAX_MSGS &&
        pParsedString->sToken[CFG_MAX_MSGS][0] != '*') {

        MaxMsgs = 
            AsciiToNumeric(pParsedString->sToken[CFG_MAX_MSGS]) ;
        if (MaxMsgs == 0) {
            rCsMsgPut(MH_INIT_INVALID_TOKEN, "%s %s",
                pParsedString->sToken[CFG_MAX_MSGS],
                pParsedString->sToken[0]) ;
            return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_INVALID_TOKEN) ;                                        
        }
    }

    if (pParsedString->wNumTokens > CFG_TASK_STATUS)  {
        uwStatus = (UWORD)strtol(pParsedString->sToken[CFG_TASK_STATUS],
            NULL,0) ;
    }
    /*********************************************************************
     * create the dist list
     *********************************************************************
     */
    if((pDistList = pAllocDistList(1)) == NULL) {
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_CREATE_DIST_FAILED) ;       
    }

    /*********************************************************************
     * create the interim Task Notification Block
     *********************************************************************
     */
    if ((pNotifyQueueHdr = CS_CALLOC(sizeof(TASK_NTFCN_BLOCK))) == NULL) {
        rCsMsgPut(MH_INIT_ALLOC_ERROR, "%s", "Notification Queue") ;        
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_ALLOC_ERROR) ;
    }

    pInterimBase->ulMsgBlockCount += (((ULONGWORD)NumPrty*(ULONGWORD)MaxMsgs*
        ((ULONGWORD)uwMessageSize+(ULONGWORD)sizeof (MH_STATUS)))/
        (ULONGWORD)MH_MAX_MSG_BLOCK_SIZE)+1 ;

    /*********************************************************************
     * initialize the dist list
     *********************************************************************
     */
    sCsStrnCpy(pDistList->sDestName, pParsedString->sToken[CFG_DIST_NAME],
                                    MH_SIZE_DEST_NAME) ;
    pDistList->DestIdLow = pDistList->DestIdHigh = DestId ;
    pDistList->etType = DIST_TASK ;
    pDistList->NtfcnQIndexes = 1 ;
    *((OFFSET *)((CHAR *)pDistList + sizeof(DIST_LIST))) = 
            pInterimBase->oNotifyQueue ;
    
    pInterimBase->ulwSizeSharedMem += sizeof(DIST_LIST) + sizeof(OFFSET) ;

    /*********************************************************************
     * add this dist list to the interim queue
     *********************************************************************
     */

    if (!CS_SUCCESS(rRetCode = rAddDistList(pInterimBase, pDistList))) {
        return rRetCode ;       
    }

    /*********************************************************************
     * initialize the notification queue header
     *********************************************************************
     */

    pNotifyQueueHdr->DestId = DestId ;
    pNotifyQueueHdr->PriorityCount = NumPrty ;
    pNotifyQueueHdr->MsgsPending = MaxMsgs ;
    pNotifyQueueHdr->uwStatus = uwStatus ;
    sCsStrnCpy(pNotifyQueueHdr->sDestName, 
               pParsedString->sToken[CFG_DIST_NAME],
               MH_SIZE_DEST_NAME) ;

    /*********************************************************************
     * add this notify queue to the interim queue
     *********************************************************************
     */

    if (!CS_SUCCESS(rRetCode = rAddNotifyQ(pInterimBase, 
                                                pNotifyQueueHdr))) {
        return rRetCode ;       
    }

    ulTemp = (long)sizeof(TASK_NTFCN_BLOCK) +
             ((long)sizeof(TASK_PRIORITY_Q) * (long)NumPrty) +
             (((long)sizeof(TASK_NTFCN_Q) * (long)MaxMsgs) * (long)NumPrty) ;

    pInterimBase->ulwSizeSharedMem += ulTemp ;
    pInterimBase->oNotifyQueue     += ulTemp ;

    /*********************************************************************
     * we're done
     *********************************************************************
     */
    return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;

}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rKeyWordDist - "dist" keyword processor
**************************************************************************
*
*-  Description:
*       This function is the "dist" keyword processor.  When a "dist"
*       keyword is encountered in the configuration file, a dist
*       list entry is created.  Notification queue''s are for the "dist"
*       are created from "recip" configuration keywords.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR:
*           MH_INIT_MISSING_TOKENS
*           MH_INIT_DUPLICATE_DIST
*           MH_INIT_INVALID_TOKEN
*           MH_INIT_DUPLICATE_DEST
*           MH_INIT_CREATE_DIST_FAILED
**************************************************************************
#endif

static RETCODE
rKeyWordDist(
    PARSED_STRING *pParsedString,       /* I -> parsed config rec */
    INTERIM_BASE  *pInterimBase         /* I base interim struct */
){

    DESTID          DestId ;
    DIST_LIST       *pDistList ;
    RETCODE         rRetCode ;

    /*********************************************************************
     * if we don''t have the minimum amount of tokens, return
     *********************************************************************
     */ 
    if (pParsedString->wNumTokens < CFG_MIN_TOKENS_DIST){
        rCsMsgPut(MH_INIT_MISSING_TOKENS, "%s %d",
                  pParsedString->sToken[0],
                  CFG_MIN_TOKENS_TASK) ;
        
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_MISSING_TOKENS) ;
    }  
     

    /*********************************************************************
     * if there is a dist list with the same task name then write a 
     * message to the arcs log and return
     *********************************************************************
     */
    if ((pFindDistList(pInterimBase, 
                pParsedString->sToken[CFG_DIST_NAME])) ) {
        rCsMsgPut(MH_INIT_DUPLICATE_DIST, "%s %s",  
                  pParsedString->sToken[CFG_DIST_NAME],
                  pParsedString->sToken[CFG_DEST_ID]) ;
        
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_DUPLICATE_DIST) ;
    }

    /*********************************************************************
     * ensure we have a valid dest id
     *********************************************************************
     */
    DestId = AsciiToNumeric(pParsedString->sToken[CFG_DEST_ID]) ;

    if (DestId == 0) {
        rCsMsgPut(MH_INIT_INVALID_TOKEN, "%s %s",
                  pParsedString->sToken[CFG_DEST_ID],
                  pParsedString->sToken[0]) ;
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_INVALID_TOKEN) ;
    }
        
    /*********************************************************************
     * ensure we don''t have a duplicate dest id
     *********************************************************************
     */
    if ((pFindDistDestId(pInterimBase, DestId)) || 
         (pFindNotifyQ(pInterimBase, DestId)) ){
       rCsMsgPut(MH_INIT_DUPLICATE_DEST, "%d %s %s",
                       DestId,
                       pParsedString->sToken[0],
                       pParsedString->sToken[CFG_DIST_NAME]) ;
    
       return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_DUPLICATE_DEST) ;
    }

    if(
        bCsStrMatch(
            pParsedString->sToken[CFG_DIST_NAME],
            MH_TFM_TASK_NAME
        )){
        GAllTfmDestId = DestId;  /* hold until MH_SM_MAP allocated */
    }

    /*********************************************************************
     * create the dist list
     *********************************************************************
     */
    if((pDistList = pAllocDistList(0)) == NULL) {
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_CREATE_DIST_FAILED) ;
    }

    /*********************************************************************
     * initialize the dist list
     *********************************************************************
     */
    sCsStrnCpy(pDistList->sDestName, pParsedString->sToken[CFG_DIST_NAME],
                                    MH_SIZE_DEST_NAME) ;
    pDistList->DestIdLow = pDistList->DestIdHigh = DestId ;
    pDistList->etType = DIST_LIST_FIRST ;
    pInterimBase->ulwSizeSharedMem += sizeof(DIST_LIST) ;

    /*********************************************************************
     * add this dist list to the interim queue
     *********************************************************************
     */

    if (!CS_SUCCESS(rRetCode = rAddDistList(pInterimBase, pDistList))) {
        return rRetCode ;       
    }

    /*********************************************************************
     * we''re done
     *********************************************************************
     */
    return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rKeyWordMsgSize - "msgsize" keyword processor
**************************************************************************
*
*-  Description:
*       Processes the "msgsize" keyword.  Allows alteration of assumed
*       message size parameter which controls buffer allocation in the
*       message data buffer area.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR:
*           MH_INIT_MISSING_TOKENS
*
**************************************************************************
#endif

static RETCODE
rKeyWordMsgSize(
    PARSED_STRING *pParsedString,       /* I -> parsed config rec */
    INTERIM_BASE  *pInterimBase         /* I base interim struct */
){

    /*********************************************************************
     * if we don't have the minimum amount of tokens, return
     *********************************************************************
     */ 
    if (pParsedString->wNumTokens < CFG_MIN_TOKENS_MSGSIZE){
        rCsMsgPut(MH_INIT_MISSING_TOKENS, "%s %d",
                  pParsedString->sToken[0],
                  CFG_MIN_TOKENS_TASK) ;
        pInterimBase++ ;                /* compiler quietude */        
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_MISSING_TOKENS) ;
    }  
    if (pParsedString->sToken[1][0] == '*')  {    /* if setting default */
        uwMessageSize = DEFAULT_MESSAGE_SIZE ;  /* set it */
    }
    else {
        uwMessageSize = AsciiToNumeric(pParsedString->sToken[1]) ;
        if ((uwMessageSize == 0) || (uwMessageSize > MH_MAX_MSG_SIZE))  {
            uwMessageSize = DEFAULT_MESSAGE_SIZE ;  /* use default */
        }
    }
    return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rKeyWordRecip - "recip" keyword processor
**************************************************************************
*
*-  Description:
*       This function processing the "recip" configuration keyword.  When
*       encountered, a notification queue is created for the associated
*       distribution list.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR:
*           MH_INIT_MISSING_TOKENS
*           MH_INIT_NAME_NOT_FOUND
*           MH_INIT_NAME_ERROR
*           MH_INIT_ALLOC_ERROR
**************************************************************************
#endif

static RETCODE
rKeyWordRecip(
    PARSED_STRING *pParsedString,       /* I -> parsed config rec */
    INTERIM_BASE  *pInterimBase         /* I base interim struct */
){
    INTERIM_DIST    *pInterimDist, *pInterimTask ;

    /*********************************************************************
     * if we don't have the minimum amount of tokens, return
     *********************************************************************
     */ 
    if (pParsedString->wNumTokens != CFG_MIN_TOKENS_RECIP){
        rCsMsgPut(MH_INIT_MISSING_TOKENS, "%s %d",
                  pParsedString->sToken[0],
                  CFG_MIN_TOKENS_TASK) ;
        
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_MISSING_TOKENS) ;
    }  
     
    /*********************************************************************
     * ensure there is a dist list defined
     *********************************************************************
     */ 
    if ((pInterimDist = pFindDistList(pInterimBase,
                    pParsedString->sToken[CFG_RECIP_DIST_NAME])) == NULL) {
        rCsMsgPut(MH_INIT_NAME_NOT_FOUND, "%s %s %s %s",
                "Dest List",
                pParsedString->sToken[CFG_RECIP_DEST_NAME],
                pParsedString->sToken[0],
                pParsedString->sToken[CFG_RECIP_DIST_NAME]) ;

        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_NAME_NOT_FOUND) ;
    }

    /*********************************************************************
     * ensure the dist list is for a dist
     *********************************************************************
     */ 

    if (pInterimDist->pDistList->etType != DIST_LIST_FIRST) {
        rCsMsgPut(MH_INIT_NAME_ERROR, "%s %s %s %s",
                pParsedString->sToken[CFG_RECIP_DIST_NAME],
                "Dist List",
                pParsedString->sToken[0],
                pParsedString->sToken[CFG_RECIP_DIST_NAME]) ;

        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_NAME_ERROR) ;
    }
    /*********************************************************************
     * ensure there is a dist list for the dest name
     *********************************************************************
     */ 
    if ((pInterimTask = pFindDistList(pInterimBase,
                    pParsedString->sToken[CFG_RECIP_DEST_NAME])) == NULL) {
        rCsMsgPut(MH_INIT_NAME_NOT_FOUND, "%s %s %s %s",
                "Task",
                pParsedString->sToken[CFG_RECIP_DEST_NAME],
                pParsedString->sToken[0],
                pParsedString->sToken[CFG_RECIP_DIST_NAME]) ;

        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_NAME_NOT_FOUND) ;
    }

    /*********************************************************************
     * ensure the dist list is for a task
     *********************************************************************
     */ 

    if (pInterimTask->pDistList->etType != DIST_TASK) {
        rCsMsgPut(MH_INIT_NAME_ERROR, "%s %s %s %s",
                pParsedString->sToken[CFG_RECIP_DEST_NAME],
                "task name",
                pParsedString->sToken[0],
                pParsedString->sToken[CFG_RECIP_DIST_NAME]) ;

        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_NAME_ERROR) ;
    }

    /*********************************************************************
     * reallocate the dest list to add the new notification queue offset
     *********************************************************************
     */ 

    pInterimDist->pDistList = 
                CS_REALLOC(pInterimDist->pDistList, sizeof(DIST_LIST) + 
                ((pInterimDist->pDistList->NtfcnQIndexes + 1) * 
                  sizeof(OFFSET))) ;
    
    if (pInterimDist->pDistList == NULL ) {
        rCsMsgPut(MH_INIT_ALLOC_ERROR, "%s", "DIST list") ;
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_ALLOC_ERROR) ;
    }

    /*********************************************************************
     * update the re-allocated dist list
     *********************************************************************
     */
    *((OFFSET *)((CHAR *)pInterimDist->pDistList + sizeof(DIST_LIST) +
            (pInterimDist->pDistList->NtfcnQIndexes * sizeof(OFFSET)))) = 
                      *((OFFSET *)((CHAR *)pInterimTask->pDistList + 
                      sizeof(DIST_LIST))) ;

    pInterimDist->pDistList->NtfcnQIndexes++ ;
    pInterimBase->ulwSizeSharedMem += sizeof(OFFSET) ;

    /*********************************************************************
     * we're done
     *********************************************************************
     */
    return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rKeyWordRoute - "route" keyword processor
**************************************************************************
*
*-  Description:
*       This function proccesses the "route" configuration keyword. A dist
*       list and single notification queue entry is is created.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR:
*           MH_INIT_MISSING_TOKENS
*           MH_INIT_INVALID_TOKEN
*           MH_INIT_NAME_NOT_FOUND
*           MH_INIT_NAME_ERROR
*           MH_INIT_CREATE_DIST_FAILED
*      None.
**************************************************************************
#endif

static RETCODE
rKeyWordRoute(
    PARSED_STRING *pParsedString,       /* I -> parsed config rec */
    INTERIM_BASE  *pInterimBase         /* I base interim struct */
){

    DESTID          LowDestId, HighDestId ;
    DIST_LIST       *pDistList ;
    INTERIM_DIST    *pInterimTask ;
    RETCODE         rRetCode ;

    /*********************************************************************
     * if we don't have the minimum amount of tokens, return
     *********************************************************************
     */ 
    if (pParsedString->wNumTokens != CFG_MIN_TOKENS_ROUTE){
        rCsMsgPut(MH_INIT_MISSING_TOKENS, "%s %d",
                  pParsedString->sToken[0],
                  CFG_MIN_TOKENS_TASK) ;
        
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_MISSING_TOKENS) ;
    }  

    /*********************************************************************
     * ensure we have a valid low dest id
     *********************************************************************
     */
    LowDestId = AsciiToNumeric(pParsedString->sToken[CFG_ROUTE_LOW_DEST]) ;

    if (LowDestId == 0) {
        rCsMsgPut(MH_INIT_INVALID_TOKEN, "%s %s",
                  pParsedString->sToken[CFG_ROUTE_LOW_DEST],
                  pParsedString->sToken[0]) ;
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_INVALID_TOKEN) ;
    }
        
    /*********************************************************************
     * ensure we have a valid high dest id
     *********************************************************************
     */
    HighDestId = AsciiToNumeric(pParsedString->sToken[CFG_ROUTE_HIGH_DEST]) ;

    if (HighDestId == 0) {
        rCsMsgPut(MH_INIT_INVALID_TOKEN, "%s %s",
                  pParsedString->sToken[CFG_ROUTE_HIGH_DEST],
                  pParsedString->sToken[0]) ;
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_INVALID_TOKEN) ;
    }
        
    /*********************************************************************
     * ensure there is a dist list for the dest name
     *********************************************************************
     */ 
    if ((pInterimTask = pFindDistList(pInterimBase,
                    pParsedString->sToken[CFG_ROUTE_DIST_NAME])) == NULL) {
        rCsMsgPut(MH_INIT_NAME_NOT_FOUND, "%s %s %s %s",
                "Task",
                pParsedString->sToken[CFG_ROUTE_DIST_NAME],
                pParsedString->sToken[0],
                pParsedString->sToken[CFG_ROUTE_LOW_DEST]) ;

        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_NAME_NOT_FOUND) ;
    }

    /*********************************************************************
     * ensure the dist list is for a task
     *********************************************************************
     */ 

    if (pInterimTask->pDistList->etType != DIST_TASK) {
        rCsMsgPut(MH_INIT_NAME_ERROR, "%s %s %s %s",
                pParsedString->sToken[CFG_ROUTE_DIST_NAME],
                "task name",
                pParsedString->sToken[0],
                pParsedString->sToken[CFG_ROUTE_LOW_DEST]) ;

        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_NAME_ERROR) ;
    }

    /*********************************************************************
     * create the dist list
     *********************************************************************
     */
    if((pDistList = pAllocDistList(1)) == NULL) {
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_CREATE_DIST_FAILED) ;       
    }

    /*********************************************************************
     * add this dist list to the interim queue
     *********************************************************************
     */
    if (!CS_SUCCESS(rRetCode = rAddDistList(pInterimBase, pDistList))) {
        return rRetCode ;       
    }

    /*********************************************************************
     * initialize the dist list
     *********************************************************************
     */
    pDistList->DestIdLow  = LowDestId ;
    pDistList->DestIdHigh = HighDestId ;
    pDistList->etType = DIST_ROUTE ;
    pDistList->NtfcnQIndexes = 1 ;
    *((OFFSET *)((CHAR *)pDistList + sizeof(DIST_LIST))) = 
                      *((OFFSET *)((CHAR *)pInterimTask->pDistList + 
                      sizeof(DIST_LIST))) ;
    
    pInterimBase->ulwSizeSharedMem += sizeof(DIST_LIST) + sizeof(OFFSET) ;

    return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;
}

#if 0

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rKeyWordDefRoute - "defaultroute" keyword processor
**************************************************************************
*
*-  Description:
*
*
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR:
*           MH_INIT_MISSING_TOKENS
*           MH_INIT_NAME_NOT_FOUND
*           MH_INIT_NAME_ERROR
*           MH_INIT_CREATE_DIST_FAILED
**************************************************************************
#endif

static RETCODE
rKeyWordDefRoute(
    PARSED_STRING *pParsedString,       /* I -> parsed config rec */
    INTERIM_BASE  *pInterimBase         /* I base interim struct */
){
    DIST_LIST       *pDistList ;
    INTERIM_DIST    *pInterimTask ;
    RETCODE         rRetCode ;

    /*********************************************************************
     * if we don't have the minimum amount of tokens, return
     *********************************************************************
     */ 
    if (pParsedString->wNumTokens != CFG_MIN_TOKENS_DEFROUTE){
        rCsMsgPut(MH_INIT_MISSING_TOKENS, "%s %d",
                  pParsedString->sToken[0],
                  CFG_MIN_TOKENS_TASK) ;
        
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_MISSING_TOKENS) ;
    }

    /*********************************************************************
     * ensure there is a dist list for the dest name
     *********************************************************************
     */ 
    if ((pInterimTask = pFindDistList(pInterimBase,
                    pParsedString->sToken[CFG_DIST_NAME])) == NULL) {
        rCsMsgPut(MH_INIT_NAME_NOT_FOUND, "%s %s %s %s",
                "Task",
                pParsedString->sToken[CFG_DIST_NAME],
                pParsedString->sToken[0],
                pParsedString->sToken[CFG_DIST_NAME]) ;

        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_NAME_NOT_FOUND) ;
    }

    /*********************************************************************
     * ensure the dist list is for a task
     *********************************************************************
     */ 
    if (pInterimTask->pDistList->etType != DIST_TASK) {
        rCsMsgPut(MH_INIT_NAME_ERROR, "%s %s %s %s",
                pParsedString->sToken[CFG_ROUTE_DIST_NAME],
                "task name",
                pParsedString->sToken[0],
                pParsedString->sToken[CFG_ROUTE_LOW_DEST]) ;

        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_NAME_ERROR) ;
    }

    /*********************************************************************
     * create the dist list
     *********************************************************************
     */
    if((pDistList = pAllocDistList(1)) == NULL) {
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_CREATE_DIST_FAILED) ;       
    }

    /*********************************************************************
     * add this dist list to the interim queue
     *********************************************************************
     */
    if (!CS_SUCCESS(rRetCode = rAddDistList(pInterimBase, pDistList))) {
        return rRetCode ;       
    }

    /*********************************************************************
     * initialize the dist list
     *********************************************************************
     */
    pDistList->etType = DIST_DEF_ROUTE ;
    pDistList->NtfcnQIndexes = 1 ;
    *((OFFSET *)((CHAR *)pDistList + sizeof(DIST_LIST))) = 
                      *((OFFSET *)((CHAR *)pInterimTask->pDistList + 
                      sizeof(DIST_LIST))) ;
    
    pInterimBase->ulwSizeSharedMem += sizeof(DIST_LIST) + sizeof(OFFSET) ;

    return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;
}
#endif

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: pFindDistList - find an interim dist list
**************************************************************************
*
*-  Description:
*       This function searches the interim dist linked list looking
*       for a previously defined dist list.
*
*-  Return Values:
*       Pointer to interim dist list if created,
*       NULL if dist list not found
**************************************************************************
#endif

static INTERIM_DIST *
pFindDistList(
    INTERIM_BASE *pInterimBase,         /* I pointer to interim base */
    CHAR         *sDistName             /* I name of dist list to find */
){

    INTERIM_DIST *pInterimDist = pInterimBase->pInterimDist ;

    while(pInterimDist){
        if(bCsStrMatch(pInterimDist->pDistList->sDestName, sDistName)) {
            return pInterimDist ;           
        }       
        pInterimDist = pInterimDist->pNext ;
    }

    return pInterimDist ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: pFindNotifyQ - allocate notification queue
**************************************************************************
*
*-  Description:
*
*-  Return Values:
*       Pointer to interim notify queue if found
*       NULL if not found
**************************************************************************
#endif

static INTERIM_NOTIFYQ *
pFindNotifyQ(
    INTERIM_BASE *pInterimBase,         /* I pointer to interim base */
    DESTID DestId                       /* I dest id to find */
){

    INTERIM_NOTIFYQ *pInterimNotify = pInterimBase->pInterimNotifyQ ;

    while (pInterimNotify) {
        if (pInterimNotify->pNotifyQ->DestId == DestId) {
            return pInterimNotify ;
        }

        pInterimNotify = pInterimNotify->pNext ;
    }

    return pInterimNotify ;
}


#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: pAllocDistList - allocate a dist list
**************************************************************************
*
*-  Description:
*       This function allocates a dist list entry, and it''s notification
*       queue offsets.
*
*-  Return Values:
*       Pointer to dist list if successfully allocated
*       NULL if unable to allocate dist list.
**************************************************************************
#endif

static DIST_LIST *
pAllocDistList(
    COUNT        QueCount               /* I number of Not Queue offsets */
) {
    
    DIST_LIST *pDistList ;

    pDistList = CS_CALLOC(sizeof(DIST_LIST) + 
                                (QueCount * sizeof(OFFSET))) ;

    if(pDistList == NULL ) {
        rCsMsgPut(MH_INIT_ALLOC_ERROR, "%s", "DIST list") ;
    }
    else {
        pDistList->NtfcnQIndexes = QueCount ;
        pDistList->TFMDestId = GMhTfmDestId ;
    }

    return pDistList ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: AsciiToNumeric - validate and convert ascii string to numeric
**************************************************************************
*
*-  Description:
*
*-  Return Values:
*      Ascii string converted to UWORD
*      -1 if error
**************************************************************************
#endif

UWORD
AsciiToNumeric(
    CHAR *sString                       /* I string to be converted */
){
    CHAR *sTemp ;
    
    sTemp = sString ;

    while(*sTemp){
        if( *sTemp < '0' || *sTemp > '9'){
            return 0 ;          
        }
        sTemp++ ;       
    }

    return atoi(sString) ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rAddDistList - add an interim distribution list
**************************************************************************
*
*-  Description:
*       This function adds an interim dist list to a linked list, which
*       is later used to create the dist lists in shared memory.  For  
*       simplicity and since there is no requirement for the order of the 
*       the dist lists, the linked list is LIFO.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR:
*           MH_INIT_ALLOC_ERROR
*      None.
**************************************************************************
#endif
static RETCODE 
rAddDistList(
    INTERIM_BASE *pInterimBase,         /* I Interim base */
    DIST_LIST    *pDistList             /* I dist list to add */
){
  
    INTERIM_DIST *pInterimDist ;
    
    /*********************************************************************
     * allocate new INTERIM_DIST structure
     *********************************************************************
     */

    pInterimDist = CS_CALLOC(sizeof(INTERIM_DIST)) ;

    if (pInterimDist == NULL) {
        rCsMsgPut(MH_INIT_ALLOC_ERROR, "%s", "Interim DIST") ;
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_ALLOC_ERROR) ;
    }

    /*********************************************************************
     * add the new structure to the list
     *********************************************************************
     */
    pInterimDist->pNext = pInterimBase->pInterimDist ;
    pInterimBase->pInterimDist = pInterimDist ;
    pInterimDist->pDistList = pDistList ;

    pInterimBase->uwNumDistLists++ ;    /* count another dist list */

    return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;
}


#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rAddNotifyQ - add an interim notification queue
**************************************************************************
*
*-  Description:
*       This function adds an interim notification queue to a linked
*       list which is later used to create the notification queues in
*       shared memory.  Because the offset from the start of all
*       notification queues is maintained, the list is a FIFO list.
*
*-  Return Values:
*       CS_STATUS_SUCCESS:
*           CS_REASON_UNSPECIFIED
*       CS_STATUS_ERROR:
*           MH_INIT_ALLOC_ERROR
**************************************************************************
#endif
static RETCODE
rAddNotifyQ (
    INTERIM_BASE     *pInterimBase,     /* interim base structure */
    TASK_NTFCN_BLOCK *pNotifyQHdr       /* notify q header to add */
){
    
    INTERIM_NOTIFYQ *pInterimNotify ;

    /*********************************************************************
     * allocate new INTERIM_NOTIFYQ structure
     *********************************************************************
     */

     pInterimNotify = CS_CALLOC(sizeof(INTERIM_NOTIFYQ)) ;

     if (pInterimNotify == NULL) {
        rCsMsgPut(MH_INIT_ALLOC_ERROR, "%s", "Interim NOTIFY") ;
        return RETURN_CODE(CS_STATUS_ERROR, MH_INIT_ALLOC_ERROR) ;
     }

    /*********************************************************************
     * add the new structure to the list
     *********************************************************************
     */

    if (pInterimBase->pInterimNotifyQ == NULL) {
        pInterimBase->pInterimNotifyQ = pInterimNotify ;        
    }
    else {
        pInterimBase->pInterimNotifyLast->pNext = pInterimNotify ;
    }

    pInterimNotify->pNotifyQ = pNotifyQHdr ;
    pInterimBase->pInterimNotifyLast = pInterimNotify ;

     return RETURN_CODE(CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED) ;

}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: pFindDistDestId - find an interim dist list
**************************************************************************
*
*-  Description:
*
*-  Return Values:
*       Pointer to interim dist if dest id match
*       NULL if no match
**************************************************************************
#endif
static INTERIM_DIST *
pFindDistDestId(
    INTERIM_BASE *pInterimBase,         /* interim base structure */
    DESTID       DestId                 /* dest id to search for */
){
    
    INTERIM_DIST *pInterimDist = pInterimBase->pInterimDist ;

    while(pInterimDist){
        if (DestId >= pInterimDist->pDistList->DestIdLow &&
            DestId <= pInterimDist->pDistList->DestIdHigh) {
            return pInterimDist ;           
        }       
        pInterimDist = pInterimDist->pNext ;
    }

    return pInterimDist ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vCopyDistLists - create distribution lists in shared memory
**************************************************************************
*
*-  Description:
*       This function copies the interim dist lists to shared memory.
*       After each interim dist list is copied to shared memory, the storage
*       allocated to the interim dist list is freed
*
*-  Return Values:
*      None.
**************************************************************************
#endif


static void
vCopyDistLists(
    INTERIM_BASE    *pInterimBase,      /* I  interim base */
    MH_SM_MAP       *pSharedMem         /* IO shared memory */
){

    INTERIM_DIST    *pInterimCurr, *pInterimNext ;
    DIST_LIST       *pDistPrev,*pDistCurr ;
    size_t          OldLen, MoveLen ;

    pDistPrev = NULL ;
    OldLen = 0 ;

    SHMEM_PTR(pDistCurr) = (void *)pInterimBase->pShMemWrk ;

    pSharedMem->oFirstDist =
        (OFFSET)((P_SHMEM)pDistCurr - (P_SHMEM)pSharedMem) ;

 
    /*********************************************************************
     * loop through the interim dist list chain
     *********************************************************************
     */
    pInterimNext = pInterimBase->pInterimDist ;

    while (pInterimNext != NULL) {
        pInterimCurr = pInterimNext ;

        /*****************************************************************
         * if this dist list is a real distribution list and there are
         * no notification queues, make a note of it in the ARCS.LOG
         *****************************************************************
         */
        if (pInterimCurr->pDistList->etType == DIST_LIST_FIRST &&
            pInterimCurr->pDistList->NtfcnQIndexes == 0) {
            rCsMsgPut(MH_INIT_EMPTY_DIST, "%s",         
                        pInterimCurr->pDistList->sDestName) ;
        }

        /*****************************************************************
         * get length of copy and copy the dist list
         *****************************************************************
         */
        MoveLen = sizeof(DIST_LIST) + ((sizeof(OFFSET) *
                    pInterimCurr->pDistList->NtfcnQIndexes) +
                    QUAD_WORD_LEN(pInterimCurr->pDistList->NtfcnQIndexes)) ;

        memcpy((CHAR *)pDistCurr, (CHAR *)pInterimCurr->pDistList, MoveLen) ;


        /*****************************************************************
         * if not the first dist list, link the current and previous
         * lists
         *****************************************************************
         */
        if (pDistPrev != NULL) {
            pDistPrev->LenNext =  OldLen ;
            pDistCurr->LenPrev = OldLen ;
        }

        /*****************************************************************
         * update our work pointers
         *****************************************************************
         */
        OldLen = MoveLen ;
        pDistPrev = pDistCurr ;
        SHMEM_PTR(pDistCurr) = (void *)((P_SHMEM)pDistCurr + MoveLen) ;
                
        pInterimNext = pInterimCurr->pNext ;

        /*****************************************************************
         * free the memory used by the list
         *****************************************************************
         */
        CS_FREE(pInterimCurr->pDistList) ;
        CS_FREE(pInterimCurr) ;     
    }
    /*
     * update the work pointer to point just past the end of the
     * distribution lists.
     */
    pInterimBase->pShMemWrk = (P_SHMEM)pDistCurr ;
}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vCopyNotifyQueue - create the notification queues
**************************************************************************
*
*-  Description:
*       This function copies the task notification blocks to share
*       memory.  Following the TNB, the priority queues are initialized
*       and their notifiy queues formatted and added to the free queue
*       list. As the TND''s are copied, the memory for the interim
*       structures is freed.
*
*-  Return Values:
*      None.
**************************************************************************
#endif

static void 
vCopyNotifyQueue(
    INTERIM_BASE *pInterimBase,         /* I  interim base */ 
    MH_SM_MAP    *pSharedMem            /* IO shared memory */
){

    INTERIM_NOTIFYQ  *pPrevNotify, *pCurrNotify ;
    int              Idx1, Idx2 ;
    TASK_PRIORITY_Q  MH_HUGE *pTaskPrty ;

    pSharedMem->oFirstTNB = sizeof(MH_SM_MAP) ;


    pInterimBase->pShMemWrk = (P_SHMEM)pSharedMem + sizeof(MH_SM_MAP) ;
    pPrevNotify = pInterimBase->pInterimNotifyQ ;

    /*********************************************************************
     * loop through the interim notification queues
     *********************************************************************
     */

    while (pPrevNotify != NULL) {
        pCurrNotify = pPrevNotify ;
        
        pPrevNotify = pCurrNotify->pNext ;

        /*****************************************************************
         * copy the notification queue to shared memory
         *****************************************************************
         */
        memcpy((CHAR *)pInterimBase->pShMemWrk, (CHAR *)pCurrNotify->pNotifyQ, 
                                        sizeof(TASK_NTFCN_BLOCK)) ;
        /*
         * make sure pending message count is zeroed out in shared memory
         * copy of the TNB.  in the interim copy it is the MaxMsgs value
         * for this task.
         */
        ((TASK_NTFCN_BLOCK *)pInterimBase->pShMemWrk)->MsgsPending = 0 ;
        pInterimBase->pShMemWrk += sizeof(TASK_NTFCN_BLOCK) ;
        /*
         * Allocate space for all of the per-priority free and pending queues.
         * Preserve a pointer to the start of the array of structures which
         * represent these queues.
         */
        pTaskPrty = (TASK_PRIORITY_Q *)pInterimBase->pShMemWrk ;
        pInterimBase->pShMemWrk += (sizeof(TASK_PRIORITY_Q) *
            pCurrNotify->pNotifyQ->PriorityCount) ;

        /*****************************************************************
         * Initialize queues and fill with free notification queue elements.
         *****************************************************************
         */

        for (Idx1 = 0 ; Idx1 < pCurrNotify->pNotifyQ->PriorityCount; Idx1++) {
            QUEUE_INIT(&pTaskPrty[Idx1].qPendingQueue) ;
            QUEUE_INIT(&pTaskPrty[Idx1].qFreeQueue) ;

            /*************************************************************
             * add each of the message notification elements to the 
             * priority notification queue
             *************************************************************
             */
            for (Idx2 = 0; Idx2 < pCurrNotify->pNotifyQ->MsgsPending ;
                Idx2++) {
                Q_INSERT_FIFO_TAIL(&pTaskPrty[Idx1].qFreeQueue,
                                pInterimBase->pShMemWrk) ;
                pInterimBase->pShMemWrk += sizeof(TASK_NTFCN_Q) ;
            }                       
        }
        /*****************************************************************
         * free the interim notifyq and it's link structure
         *****************************************************************
         */
        CS_FREE(pCurrNotify->pNotifyQ) ;
        CS_FREE(pCurrNotify);

    }

}

#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: vFormatMsgBufs - format buffer free pool
**************************************************************************
*
*-  Description:
*       This functions format the message buffer free pool 
*
*-  Return Values:
*      None.
**************************************************************************
#endif

static void 
vFormatMsgBufs(
    INTERIM_BASE *pInterimBase,         /* I  interim base */
    MH_SM_MAP    *pSharedMem            /* IO shared memory prefix */
){

    ULONGWORD ulIdx ;

    QUEUE_INIT(&pSharedMem->qFreeBufPool) ;

    for (ulIdx = 0; ulIdx < pInterimBase->ulMsgBlockCount; ulIdx++) {
        Q_INSERT_FIFO_TAIL(&pSharedMem->qFreeBufPool,
                pInterimBase->pShMemWrk) ;
        pInterimBase->pShMemWrk += MH_MAX_MSG_BLOCK_SIZE ;
    }
}
