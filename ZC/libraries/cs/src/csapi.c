#ifdef FILE_PROLOG
**************************************************************************
*- File: csapi.c - Common Services Application Programming Interface
**************************************************************************
*  Copyright (c) 1999 - 2002 TransCore.  All rights reserved.
*
*-  Description:
*       This file contains functions which implement an event driven 
*       application programming interface for developing device and 
*       operating system independent programs.
*
*+  Revision History:
*       S. Freyder, M. Monaco   1-Apr-2000  - Original code
*       M. Monaco               6-Nov-2002  - Add support for asynchronously 
*                                             opened persistent channels.
*  
**************************************************************************
#endif

#define __CSAPI__INTERNAL

#include "csapi.h"
#include "csintrnl.h"
#include "arcstxid.h"
#include "csnewdeb.h"
#include "mhintrnl.h"

#if defined(_CSAPI_BETA)

#include "printf_p.c"

#endif

#undef AMQ_SUPPORT

/*****************************************************************************/
/* Tunable parameters                                                        */
/*****************************************************************************/

#define MAX_DUMP_LINE                   10
#define OBJTABLE_REALLOC_INC            10
#define OBJ_TYPE_PREFIX_LEN             32

/*****************************************************************************/
/* External references                                                       */
/*****************************************************************************/

extern CS_CVT *pCsCvt ;

/*****************************************************************************/
/* Code generating macro definitions                                         */
/*****************************************************************************/

/*
 * This symbol prefaces all exported functions implemented by CSAPI
 */
#define CS_API

/*
 * CSAPI compliant applications must not make any direct calls to
 * rCsEventWaitAndDispatch so the name is redefined in csapi.h.
 *
 * Undefining the symbol here makes it possible to call the
 * wait and dispatch function again.
 */
#undef rCsEventWaitAndDispatch

#define CSN_RC_INVOBJ RETURN_CODE(CS_STATUS_FATAL,CS_IOERR_INVALID_ARCS_NUM)

#define FOR_EACH_OBJECT(i,p)                    \
    for (i=0 ; i<((CSAPI_SB*)pCsCvt->pCsApi)->iCsNumObjects ; i++)  {       \
        p = ((CSAPI_SB*)pCsCvt->pCsApi)->ppCsObjectTable[i] ;               \
        if (p != NULL &&                        \
            p->Object.iIndex != CS_INVALID_OBJECT)     \

#define END_FOR_EACH_OBJECT }

#define OBJ_API(rc,p,obj,rcdef)             \
    RETCODE rc ;                            \
    CS_OBJECT_INFO *p = pCsNFindObject(obj) ;  \
    if (p == NULL)  {                       \
        return(CSN_RC_INVOBJ) ;  \
    }                                       \
    rc = rcdef

#define _SETF(x,y) ((x) |= (y))
#define _CLRF(x,y) ((x) &= ~(y))
#define _ISSETF(x,y)  (((x) & (y)) != 0)
#define _ISCLRF(x,y)  (((x) & (y)) == 0)

/*****************************************************************************/
/* Private data structures                                                   */
/*****************************************************************************/

typedef struct {
    char    *sBuffer ;
    int     iIndex ;
    int     iSize ;
} CSAPI_DEBUG_INFO ;

#define CSAPI_OBJECT_EVENT(_evt,_hand,_pobj,_ios,_iob,_iol,_psb)    \
        if ((_pobj)->pHook[(_evt)] != NULL)  {                      \
            CSAPI_IO_INFO Io ;                                      \
            Io.Type = (_evt) ;                                      \
            Io.pHandler = (_hand) ;                                 \
            Io.pvObject = (_pobj) ;                                 \
            Io.prStatus = &(_ios) ;                                 \
            Io.sBuffer = (_iob) ;                                   \
            Io.pulLength = &(_iol) ;                                \
            Io.pvSB = (_psb) ;                                      \
            Io.bCallUser = TRUE ;                                   \
            Io.rcUser = (_ios) ;                                    \
            bCsNCallHooks((_pobj),&Io) ;                            \
            rcUser = CSAPI_CALL_USER_HANDLER(&Io) ;                 \
        }                                                           \
        else  {                                                     \
            rcUser = (*(((P_EVENT_HANDLER)(_hand))))(                                  \
                (_pobj)->Object,                                    \
                (_ios),                                             \
                (_iob),                                             \
                (_iol),                                             \
                (_psb)                                              \
            ) ;                                                     \
        }

typedef struct __handler_info  {
    P_EVENT_HANDLER Handler ;
    char            *sBuffer ;
    char            *sDynBuffer ;
    ULONGWORD       ulIoLength ;
    ULONGWORD       ulBytes ;
    CS_FILE         fHandle ;
    UWORD           uwEvent ;
    UWORD           uwFlags ;
#define H_IOACTIVE      0x0001      /* I/O is active */
#define H_DYNBUFFER     0x0002      /* buffer was dynamically allocated */
#define H_DOSTARTIO     0x0004      /* channel needs StartIo call */
#define H_BLOCKING      0x0008      /* blocking I/O */
#define H_INHANDLER     0x0010      /* in user completion handler */
#define H_ASYOPEN       0x0020      /* final I/O type is persistent network */
#define H_CHANOPEN      0x0040      /* asych open has completed, channel open */
#define H_FREEREQ       0x0080      /* deferred object free requested */
#define H_IMMEDIATE     0x0100      /* Immediate mode reads requested */
#define H_OPENING       0x0200      /* asynch open in progress */
#define H_OPENDELAY     0x0400      /* waiting for next open attempt */
} HANDLER_INFO ;

#define CSN_DEBUG_ATTR "csdebug"

typedef struct __cs_object_info {
    char            *sName ;
    CSOBJECT        Object ;
    void            *pSB ;
    void            *pvAuxSB ;
    CSAPI_DEBUG_INFO *pDebugInfo ;
    CSAPI_HOOK      *pHook[EVT_N_TYPES] ;
    BOOLEAN         bTimer ;
    BOOLEAN         bConfigSettingsApplied ;

    HANDLER_INFO    hiRead ;
    HANDLER_INFO    hiWrite ;

    TERM_TABLE      *pTermTable ;
    ULONGWORD       ulTimerDuration ;   /* current timer duration, default kept in hiRead */

    OPEN_MODE       OpenMode ;          /* Read, Write, Append... */
    UWORD           uwOpenFlags ;       /* uwFlags from csoOpen */
    UWORD           uwIoType ;          /* CSIO_FILE, CSIO_MH ... */
    UWORD           uwReqIoType ;       /* requested type (from type%) */
    P_EVENT_HANDLER OpenHandler ;
    P_EVENT_HANDLER UserDebugHandler ;
    ULONGWORD       ulReOpenAttempts ;
    CS_LOCAL_TIME_T tOpenStarted ;

    UWORD           uwDebugFlags ;      /* definitions in CSNEWDEB.H */
    DESTID          DestId ;
    UWORD           uwWriteProxyEvent ;
} CS_OBJECT_INFO ;

typedef struct _csapi_info {
    void            *pUserSB ;
    int             iCsNumObjects ;
    CS_OBJECT_INFO  **ppCsObjectTable ;
    UWORD           uwCurrentEvent ;
    CS_EVENT_ROUTINE_BINDING *pCurrentEvent ;
    BOOLEAN         bCsNDoStartIo ; 
#if defined(AMQ_SUPPORT)
    BOOLEAN         bAmqSysStartupWaitDone ;
#endif
    void            *pvDebugReply ;
    CS_STR_LIST     ConfigSettings ;
} CSAPI_SB ;

/*****************************************************************************/
/* STATIC data                                                               */
/*****************************************************************************/


/*****************************************************************************/
/* Prototypes for private forward referenced functions                       */
/*****************************************************************************/

PRIVATE RETCODE rCsNReopen(
    void            *pvParam
) ;

PRIVATE RETCODE rCsNOpenHandler(
    void            *pvParam
) ;

PRIVATE RETCODE rCsNWriteHandler( 
    void            *pvParam
) ;

CS_API void *
pvCsSetSB(
    void *pvSB
){
    void *pPrevSB = NULL ;

    if (pCsCvt != NULL)  {
        if (pCsCvt->pCsApi != NULL)  {
            pPrevSB = ((CSAPI_SB *)pCsCvt->pCsApi)->pUserSB ;
            if (pvSB != NULL)  {
                ((CSAPI_SB *)pCsCvt->pCsApi)->pUserSB = pvSB ;
            }
        }
    }
    return(pPrevSB) ;
}

/* ---------------------------------------------------------------------------- */
/* potential new package - keep it all together here for now.                   */
/* ---------------------------------------------------------------------------- */

#define CS_FLAG_NAME_SIZE 32

typedef ULONGWORD CS_FLAGS_T ;

typedef struct  {
    char *sName ;
    CS_FLAGS_T Set ;
    CS_FLAGS_T Clear ;
} CS_FLAGS_MAP ;

PRIVATE CS_FLAGS_MAP *
pFindFlagsMap(
    CS_FLAGS_MAP *pMap,
    char *sName
){
    while (pMap->sName != NULL)  {
        if (strcmp(pMap->sName,sName) == 0)  {
            return(pMap) ;
        }
        pMap++ ;
    }
    return(NULL) ;
}

PRIVATE RETCODE
rCsDecodeFlagsString(
    CS_FLAGS_MAP *pFlagsMap,
    char *sFlagStr,
    CS_FLAGS_T *pFlags
){
/*
 * syntax:
 *
 * operators are "+" and "-" and white space.
 *
 * tokens can be either flag names, or numeric constants suitable for strtoul.
 * note that tokens are first looked up in the specified mapping table and if
 * found then NO check is done for a numeric constant.
 *
 * remember this is a BIT manipulator and not an arithmetic expression
 * executor - ie "+" means BIT-SET, and "-" means "BIT-CLEAR".
 *
 * operators are "locking".  the last operator seen is implied in the case
 * where there is no operator (ie, tokens separated by white space with no
 * operator between them).
 */
    char c ;
    char sName[CS_FLAG_NAME_SIZE+1] ;
    CS_FLAGS_MAP *p ;
    CS_FLAGS_T BitsToSet ;
    CS_FLAGS_T BitsToClear ;
    unsigned i = 0 ;
    BOOLEAN bError = FALSE ;
    char cLastOp = 0 ;
    char *sStr = sFlagStr ;

    for (;;)  {
        c = *sStr++ ;
        if (c == ' ' || c == '+' || c == '-' || c == 0)  {
            if (i != 0)  {          /* we actually had a flag name */
                sName[i] = 0 ;
                i = 0 ;
                if ((p=pFindFlagsMap(pFlagsMap,sName)) != NULL)  {
                    BitsToSet = p->Set ;
                    BitsToClear = p->Clear ;
                }
                else if (sName[0] >= '0' && sName[0] <= '9')  { /* number */
                    BitsToSet = BitsToClear = strtoul(sName,NULL,0) ;
                }
                else  {
                    CS_LPRINTF("Invalid flag name '%s' ignored.\n",sName) ;
                    bError = TRUE ;
                    BitsToSet = BitsToClear = 0 ;
                }
                if (cLastOp == 0)  {
                    *pFlags = 0 ;
                    cLastOp = '+' ;
                }
                if (cLastOp == '+')  {
                    *pFlags |= BitsToSet ;
                }
                else if (cLastOp == '-') {
                    *pFlags &= ~(BitsToClear) ;
                }
            }
            if (c == 0)  {
                break ;
            }
            if (c != ' ')  {
                cLastOp = c ;
            }
        }
        else if (i < sizeof sName-1)  {
            sName[i++] = c ;
        }
    }
    if (bError)  {
        CS_LPRINTF("In flags string '%s'\n",sFlagStr) ;
    }
    return(CS_RETCODE_SUCCESS) ;
}

#undef R
#undef W
#undef RD
#undef WD
#undef _CSFT

#define _CSFT(x) (CS_FLAGS_T)(x)

#define R   _CSFT(CS_OBJECT_READ_TRACE)
#define W   _CSFT(CS_OBJECT_WRITE_TRACE)
#define RD  _CSFT(CS_OBJECT_READ_TRACE|CS_OBJECT_READ_TRACE_D)
#define WD  _CSFT(CS_OBJECT_WRITE_TRACE|CS_OBJECT_WRITE_TRACE_D)

static CS_FLAGS_MAP DebugFlagsMap[] = {
    { "ri",     R,RD },
    { "wi",     W,WD},
    { "rid",    RD,R },
    { "wid",    WD,W },
    { "rm",     R,RD },
    { "wm",     W,WD },
    { "rmd",    RD,R },
    { "wmd",    WD,W },
    { "ts",     W,W },
    { "tc",     WD,WD},
    { "te",     RD,RD },
    { "all",    _CSFT(R|W|RD|WD),_CSFT(R|W|RD|WD) },
    { NULL,0,0 }
} ;

#undef R
#undef W
#undef RD
#undef WD
#undef _CSFT


PRIVATE RETCODE
rCsSetObjectDebug(
    CS_OBJECT_INFO *p,
    char *sStr
){
    CS_FLAGS_T Flags = p->uwDebugFlags ;

    rCsDecodeFlagsString(DebugFlagsMap,sStr,&Flags) ;
    p->uwDebugFlags = (UWORD)Flags ;

    return(CS_RETCODE_SUCCESS) ;
}

/*****************************************************************************/
/* CSAPI Code...                                                                   */
/*****************************************************************************/

PRIVATE void
vCsNLogRetCode(
    CHAR            *sErr,
    RETCODE         rRC
) {
    if ( !CS_SUCCESS( rRC ) )  {
        CS_LPRINTF( "%s, status %s reason %s.\n", 
            sErr, sCsStatus( rRC ), sCsReason( rRC ) ) ;
    }
}

PRIVATE void
vCsNLogObjectError(
    CHAR            *sErr,
    CS_OBJECT_INFO  *p,
    RETCODE         rRC
) {
    if ( !CS_SUCCESS( rRC ) )  {
        CS_LPRINTF( "%s on object %s, status %s reason %s.\n", 
            sErr, p->sName, sCsStatus( rRC ), sCsReason( rRC ) ) ;
    }
}

static BOOLEAN
bCsNCallHooks(
    CS_OBJECT_INFO  *p,
    CSAPI_IO_INFO   *pIo
){
    CSAPI_HOOK *pHook ;
    BOOLEAN bStatus = FALSE ;
            
    for (pHook = p->pHook[(int)pIo->Type] ; pHook != NULL ;
        pHook = pHook->pNext)  {
        if (!pHook->bActive)  {
            pHook->bActive = TRUE ;
            bStatus = (*(pHook->bHandler))(pHook->pvParam,pIo) ;
            pHook->bActive = FALSE ;
            if (bStatus)  {
                break ;
            }
        }
    }
    return(bStatus) ;
}
    
static void
vCsNAddHook(
    CSAPI_HOOK **ppListHead,
    CSAPI_HOOK *pEntry
){
    CSAPI_HOOK *p ;
    CSAPI_HOOK *pPrev = NULL ;

    for (p = *ppListHead ; p != NULL ; p = p->pNext)  {
        if (p->uwPriority > pEntry->uwPriority)  {
            break ;
        }
        pPrev = p ;
    }
    if (pPrev == NULL)  {
        pEntry->pNext = *ppListHead ;
        *ppListHead = pEntry ;
    }
    else  {
        pEntry->pNext = pPrev->pNext ;
        pPrev->pNext = pEntry ;
    }
}

static void
vCsNFreeHookList(
    CSAPI_HOOK *pEntry
){
    CSAPI_HOOK *pNext ;

    while (pEntry != NULL)  {
        pNext = pEntry->pNext ;
        vCsFreeOrNot(pEntry->pvParam) ;
        vCsFreeOrNot(pEntry) ;
        pEntry = pNext ;
    }
}

static void
vCsNFreeObjectHooks(
    CS_OBJECT_INFO *p
){
    int i ;

    for (i=0 ; i<EVT_N_TYPES ; i++)  {
        vCsNFreeHookList(p->pHook[i]) ;
    }
}

PRIVATE void *
pvCsNGetDebugReply(
    void
){
    CSAPI_SB        *pCsApiSB = pCsCvt->pCsApi ;

    if (pCsApiSB->pvDebugReply == NULL)  {
        pCsApiSB->pvDebugReply = malloc(MH_MAX_MSG_SIZE) ;
        if (pCsApiSB->pvDebugReply == NULL)  {
            CS_LPRINTF("Out of memory - cannot allocate debug reply!\n") ;
        }
    }
    return(pCsApiSB->pvDebugReply) ;
}

PRIVATE UWORD
uwCsFileIoType(
    CS_FILE fHandle
){
    IO_CONTROL *pIoControl = CsIoGetIOC(fHandle) ;
    if (pIoControl != NULL)  {
        return((UWORD)pIoControl->eIoType) ;
    }
    return(0xffff) ;
}

PRIVATE void
vCsNSendDebugReply(
    ARCS_CSIO_DEBUG_TX *pTx,
    int iVarLen
){
    RETCODE rc ;
    size_t stLen ;
    BOOLEAN bRaw ;
    BOOLEAN bFlow ;
    UCHAR   ucGuar ;
    DESTID  DestId ;

    if (uwCsFileIoType(STDMHIN) == CSIO_MH)  {

        pTx->uwTxId = __ARCS_TXID_CSIO_DEBUG_REPLY ;
        if (iVarLen < 0)  {
            iVarLen = strlen(pTx->pcName) ;
        }
        /*
         * save raw mode, flow control, TFM type, destid.
         */
        rCsIoControl(STDMHOUT,CSIOCTL_GET(CSIOCTL_RAW_DATA_MODE),0,&bRaw) ;
        rCsIoControl(STDMHOUT,CSIOCTL_GET(CSIOCTL_FLOW_CONTROL),0,&bFlow) ;
        rCsIoControl(STDMHOUT,CSIOCTL_GET(CSIOCTL_GUARANTEED),0,&ucGuar) ;
        rCsIoControl(STDMHOUT,CSIOCTL_GET(CSIOCTL_DEST),0,&DestId) ;
        /*
         * turn off RAW mode, turn on flow control, set non-guaranteed,
         * set reply destid.
         */
        rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_RAW_DATA_MODE),FALSE,NULL) ;
        rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_FLOW_CONTROL),TRUE,NULL) ;
        rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_GUARANTEED),MHTFM_NONE,NULL) ;
        vCsSetReply() ;
        /*
         * send that baby.
         */
        rc = rCsIoWrite(pTx,1,_CSOFS_(ARCS_CSIO_DEBUG_TX,pcName)+
            iVarLen+1,&stLen,STDMHOUT) ;
        vCsNLogRetCode( "Debug reply failed", rc ) ;
        /*
         * restore previous RAW mode, flow, TFM type, destid.
         */
        rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_RAW_DATA_MODE),bRaw,NULL) ;
        rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_FLOW_CONTROL),bFlow,NULL) ;
        rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_GUARANTEED),ucGuar,NULL) ;
        rCsIoControl(STDMHOUT,CSIOCTL_SET(CSIOCTL_DEST),DestId,NULL) ;
    }
}

PRIVATE void
vCsNIncCounter(
    CS_OBJECT_INFO *p,
    ULONGWORD *pulCounter,
    ULONGWORD ulInc
){
    if (p->uwIoType == CSIO_MH)  {
        ulInc = 1 ;
    }
    *pulCounter += ulInc ;
}

PRIVATE void
vCsNEnumerateObjects(
    void
){
    int i ;
    CS_OBJECT_INFO *p ;
    int iIndex = 0 ;
    ARCS_CSIO_DEBUG_TX *pTx = pvCsNGetDebugReply() ;

    if (pTx != NULL)  {
        FOR_EACH_OBJECT(i,p)  {
            if (p->Object.iIndex > 0)  {
                sprintf(&pTx->pcName[iIndex],
                    "%04X %10lu %10lu %s\n",
                    p->uwDebugFlags,
                    p->hiRead.ulBytes,p->hiWrite.ulBytes,p->sName) ;
                iIndex += strlen(&pTx->pcName[iIndex]) ;
                if (p->UserDebugHandler != NULL && p->pDebugInfo != NULL)  {
                    p->pDebugInfo->sBuffer = &pTx->pcName[iIndex] ;
                    p->pDebugInfo->iIndex = iIndex ;
                    p->pDebugInfo->iSize = MH_MAX_MSG_SIZE ;
                    (*(p->UserDebugHandler))(
                        p->Object,
                        CS_RETCODE_SUCCESS,
                        NULL,
                        0,
                        p->pSB
                    ) ;
                    iIndex = p->pDebugInfo->iIndex ;
                    p->pDebugInfo->iSize = p->pDebugInfo->iIndex = 0 ;
                }
            }
        } END_FOR_EACH_OBJECT
        pTx->uwSubTxId = CSIO_DEBUG_ENUMOBJECTS ;
        vCsNSendDebugReply(pTx,iIndex) ;
    }
}

PRIVATE RETCODE
rCsNModifyObjectDebug(
    CS_OBJECT_INFO *p,
    ARCS_CSIO_DEBUG_TX *pMsg
){
    RETCODE rc = CS_RETCODE_SUCCESS ;

    switch (pMsg->uwSubTxId)  {
        case CSIO_DEBUG_WRITEFLAGS:  {
            rCsSetObjectDebug(p,pMsg->pcName) ;
            break ;
        }
        case CSIO_DEBUG_ZEROCOUNT:  {
            p->hiRead.ulBytes = 0 ;
            p->hiWrite.ulBytes = 0 ;
            break ;
        }
    }
    return(rc) ;
}


PRIVATE void
vDumpLine(
    size_t  stOffset,
    UCHAR   *pucData,
    size_t  stLen
){
    size_t  i ;
    char sHex[(MAX_DUMP_LINE*3)+2] ;
    char sAscii[MAX_DUMP_LINE+1] ;
    UCHAR c ;

    memset(sHex,' ',sizeof sHex-1) ;
    sHex[sizeof sHex-1] = 0 ;

    for (i=0 ; i<stLen ; i++)  {
        sprintf(&sHex[3*i]," %02X",pucData[i]) ;
        c = (UCHAR) (pucData[i] & 0xff ) ;  /* get next byte */
        if ((c < 32) || (c>=127)) {         /* if c is a non-printable */
            c = '.' ;
        }
        sAscii[i] = c ;
    }
    sAscii[i] = 0 ;
    sHex[3*i] = ' ' ;
    CS_LPRINTF("%3d: %s %s\n",stOffset,sHex,sAscii) ;
}

void
vCSAPIHexToLog(
    UCHAR   *pucData,
    size_t  stLen
){
    size_t  i ;

    for (i=0 ; stLen >= MAX_DUMP_LINE ; i+=MAX_DUMP_LINE)  {
        vDumpLine(i,&pucData[i],MAX_DUMP_LINE) ;
        stLen -= MAX_DUMP_LINE ;
    }
    if (stLen > 0)  {
        vDumpLine(i,&pucData[i],stLen) ;
    }
}

PRIVATE char *
sCsNShortName(
    char *sName
){
    char *s = strchr(sName,'%') ;

    if (s++ == NULL)  {
        s = sName ;
    }
    return(s) ;
}

PRIVATE char *
sMhDestIdToName(
    char *sName,                /* of size MH_SIZE_DEST_NAME */
    DESTID DestId
){
    DIST_LIST *pDistList ;
    RETCODE rc = rMhGetDestListN(DestId,&pDistList) ;

    if (CS_SUCCESS(rc) && (pDistList->etType == DIST_TASK ||
        pDistList->etType == DIST_LIST_FIRST))  {
        strncpy(sName,pDistList->sDestName,MH_SIZE_DEST_NAME-1) ;
        sName[MH_SIZE_DEST_NAME-1] = 0 ;    /* guarantee termination */
    }
    else  {
        sprintf(sName,"#%u",DestId) ;
    }
    return(sName) ;
}

CS_API void *
pGetMhReadInfo(
    CS_FILE fHandle,
    MH_STATUS **ppMh,
    char *sBuffer,
    ULONGWORD *pulIoLength
){
    void *pvTxId ;
    BOOLEAN bRaw ;
    MH_STATUS *pMh ;

    rCsIoControl(fHandle,CSIOCTL_GET(CSIOCTL_RAW_DATA_MODE),0,&bRaw) ;

    if (bRaw)  {                    /* channel is in RAW mode */
        pMh = (void *)sBuffer ;     /* MH header is in the read buffer */
        pvTxId = (void *)&pMh[1] ;  /* TX ID immediately follows header */
        if (pulIoLength != NULL)  {
            *pulIoLength -= sizeof (MH_STATUS) ;    /* length of data */
        }
        *ppMh = pMh ;           /* update MH header pointer */
    }
    else  {                     /* channel is not in RAW mode */
        pMh = *ppMh ;           /* get MH header pointer */
        /*
         * obtain the "interesting" header fields using I/O control calls.
         */
        rCsIoControl(fHandle,CSIOCTL_GET(CSIOCTL_SOURCE),0,&pMh->SrcId) ;
        rCsIoControl(fHandle,CSIOCTL_GET(CSIOCTL_DEST),0,&pMh->DestId) ;
        rCsIoControl(fHandle,CSIOCTL_GET(CSIOCTL_GUARANTEED),0,
            &pMh->ucTFMType) ;
        rCsIoControl(fHandle,CSIOCTL_GET(CSIOCTL_SEQUENCE),0,
            &pMh->ulSequence) ;
        pvTxId = (void *)sBuffer ;
    }

    return(pvTxId) ;
}

PRIVATE void
vCsNIoTrace(
    CS_OBJECT_INFO *p,
    char cReadWrite,            /* 'r' or 'w' */
    char *sBuffer,
    ULONGWORD ulIoLength,
    RETCODE rc
){
    MH_STATUS Hdr ;
    MH_STATUS *pMh = &Hdr ;
    UWORD *puwTxId ;
    UWORD uwSR ;
    CS_FILE fHandle ;
    char cSR ;
    char sId1[MH_SIZE_DEST_NAME] ;
    char sId2[MH_SIZE_DEST_NAME] ;

    if (STATUS(rc) == 0 || REASON(rc) != 0)  {
        uwSR = REASON(rc) ;
        cSR = 'R' ;
    }
    else  {
        uwSR = STATUS(rc) ;
        cSR = 'S' ;
    }
    if (p->uwIoType == CSIO_MH)  {
        fHandle = (cReadWrite == 'r' ? STDMHIN : p->hiWrite.fHandle) ;
        puwTxId = pGetMhReadInfo(fHandle,&pMh,sBuffer,NULL) ;
        CS_LPRINTF("!%cm %s %c=%u L=%lu %s->%s (%u) S=%lu Tx=%u\n",
            cReadWrite,sCsNShortName(p->sName),
            cSR,uwSR,
            ulIoLength,
            sMhDestIdToName(sId1,pMh->SrcId),
            sMhDestIdToName(sId2,pMh->DestId),
            pMh->ucTFMType,
            pMh->ulSequence,
            *puwTxId
        ) ;
    }
    else  {
        CS_LPRINTF("!%ci %s %c=%u L=%lu%s\n",
            cReadWrite,sCsNShortName(p->sName),
            cSR,uwSR,
            ulIoLength,
            ( _ISSETF( p->hiWrite.uwFlags, H_CHANOPEN ) ? "" : " (closed)")

        ) ;
    }
}

PRIVATE CS_OBJECT_INFO *
pCsNFindObject(
    CSOBJECT Object
){
    CSAPI_SB        *pCsApiSB = pCsCvt->pCsApi ;

    if (Object.iIndex < pCsApiSB->iCsNumObjects &&
        Object.iIndex > 0 &&
        pCsApiSB->ppCsObjectTable[Object.iIndex] != NULL &&
        pCsApiSB->ppCsObjectTable[Object.iIndex]->Object.iIndex == Object.iIndex)  {
        return(pCsApiSB->ppCsObjectTable[Object.iIndex]) ;
    }
    CS_LPRINTF( "Error - reference to invalid object #%d.\n", Object.iIndex ) ;
    return(NULL) ;
}

PRIVATE CS_OBJECT_INFO **
ppCsExpandObjectTable(
    void
){
    CS_OBJECT_INFO  **p ;
    CSAPI_SB        *pCsApiSB = pCsCvt->pCsApi ;

    pCsApiSB->ppCsObjectTable = pvCsReAllocateOrDie(
        (pCsApiSB->iCsNumObjects+OBJTABLE_REALLOC_INC)*sizeof *pCsApiSB->ppCsObjectTable,
        (void *)pCsApiSB->ppCsObjectTable) ;
    /*
     * make sure the new allocation is zeroed out.
     */
    p = &pCsApiSB->ppCsObjectTable[pCsApiSB->iCsNumObjects] ;
    memset(p,0,OBJTABLE_REALLOC_INC*sizeof *pCsApiSB->ppCsObjectTable) ;
    pCsApiSB->iCsNumObjects += OBJTABLE_REALLOC_INC ;
    return(p) ;
}

PRIVATE CS_OBJECT_INFO **
ppFindUnusedObject(
    void
){
    int         i ;
    CSAPI_SB    *pCsApiSB = pCsCvt->pCsApi ;
    
    for (i=0 ; i < pCsApiSB->iCsNumObjects ; i++)  {
        if (pCsApiSB->ppCsObjectTable[i] == NULL)  {
            return(&pCsApiSB->ppCsObjectTable[i]) ;
        }
        else if (pCsApiSB->ppCsObjectTable[i]->Object.iIndex ==
            CS_OBJECT_HANDLE_UNUSED)  {
            return(&pCsApiSB->ppCsObjectTable[i]) ;
        }
    }
    return(ppCsExpandObjectTable()) ;
}

CS_API RETCODE
rCsAddApiHook(
    CSOBJECT    Object,
    UWORD   uwHookEvent,
    P_HOOK_HANDLER Handler,
    void *pvParam,                  /* allocated with AllocateOrDie or NULL */
    UWORD uwPriority
){
    CSAPI_HOOK *pHook ;
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    pHook = pvCsAllocateOrDie(sizeof *pHook) ;

    pHook->pvParam = pvParam ;
    pHook->bHandler = Handler ;
    pHook->uwPriority = uwPriority ;
    vCsNAddHook(&p->pHook[uwHookEvent],pHook) ;
    return(rc) ;
}

PRIVATE CHAR *
sCsNObjectAttributeString(
    CS_OBJECT_INFO *p,
    char *sAttrName
){
    char sKeyword[128] ;
    CSAPI_SB        *pAPISB = (CSAPI_SB*)pCsCvt->pCsApi ;

    if (p != NULL)  {
        strcpy(sKeyword,sCsNShortName(p->sName)) ;
    }
    else  {
        sKeyword[0] = 0 ;
    }
    strcat(sKeyword,".") ;
    strcat(sKeyword,sAttrName) ;
    return(sCsStrEquiv(&pAPISB->ConfigSettings,sKeyword)) ;
}

PRIVATE void
vCsNConfigDebugFlags(
    CS_OBJECT_INFO *p
){
    rCsSetObjectDebug(p,sCsNObjectAttributeString(NULL,CSN_DEBUG_ATTR)) ;
    rCsSetObjectDebug(p,sCsNObjectAttributeString(p,CSN_DEBUG_ATTR)) ;
//    CS_LPRINTF("Object %s debug flags %04X\n",p->sName,p->uwDebugFlags) ;
}

PRIVATE void
vCsNApplyConfigSettings(
    CS_OBJECT_INFO *p
){
    vCsNConfigDebugFlags(p) ;
    p->bConfigSettingsApplied = TRUE ;
}



PRIVATE CS_OBJECT_INFO *
pAllocateObject(
    char            *sName
){
    CSAPI_SB        *pCsApiSB = pCsCvt->pCsApi ;
    CS_OBJECT_INFO  **ppObject = ppFindUnusedObject() ;

    if (*ppObject == NULL)  {       /* no table for this slot yet */
        *ppObject = pvCsAllocateOrDie(sizeof **ppObject) ;
    }
    (*ppObject)->Object.iIndex = ppObject-pCsApiSB->ppCsObjectTable ;
    (*ppObject)->sName = sCsCloneStringOrDie(sName) ;
    return(*ppObject) ;
}

PRIVATE RETCODE
rCsNSetBlockingState(
    CS_OBJECT_INFO  *p,
    HANDLER_INFO    *pHandlerInfo,
    BOOLEAN         bState
) {
    RETCODE         rc ;

    rc = rCsIoControl( pHandlerInfo->fHandle, CSIOCTL_SET( CSIOCTL_BLOCKING ),
         bState, NULL ) ;
    vCsNLogObjectError( "rCsIoControl() error setting blocking state", p, rc ) ;
    return( rc ) ;
}

PRIVATE RETCODE
rCsNGetEventNumber(
    UWORD           *puwEvent
) {
    RETCODE         rc ;

    rc = rCsGetEventNumber( puwEvent ) ;
    vCsNLogRetCode( "rCsGetEventNumber() error", rc ) ;
    return( rc ) ;
}

PRIVATE UWORD 
uwCsNGetBlockingEvent( 
    void 
){ 
    static UWORD    uwEvent = CS_NULLEVENT ; 

    if ( uwEvent == CS_NULLEVENT )  {   /* No event allocated */
        if ( !CS_SUCCESS( rCsNGetEventNumber( &uwEvent ) ) ) {
            exit( 22 ) ;                /* Serious problem, bail */
        } 
    } 
    return( uwEvent ) ; 
} 

PRIVATE RETCODE
rCsNDisableBindingAndFreeEvent(
    UWORD           *puwEvent
) {
    RETCODE         rc = CS_RETCODE_SUCCESS ;

    vCsEventDisableWait( *puwEvent ) ;
    if ( ( *puwEvent != uwCsNGetBlockingEvent() ) && ( *puwEvent != 0 ) )  {
        rc = rCsFreeEventNumber( *puwEvent ) ;
        if ( !CS_SUCCESS( rc ) )  {
            vCsNLogRetCode( "rCsFreeEventNumber() error", rc ) ;
        }
    }
    *puwEvent = 0 ;
    return( rc ) ;
}

PRIVATE RETCODE
rCsNGetOpenCompletionEvent(
    CS_OBJECT_INFO  *p,
    UWORD           *puwEvent
) {
    RETCODE         rc ;

    rc = rCsIoControl( p->hiWrite.fHandle, 
        CSIOCTL_GET( CSIOCTL_EVENT_NUMBER ), 0, puwEvent ) ;
    if ( !CS_SUCCESS( rc ) ) {
        vCsNLogObjectError( "rCsIoControl() error getting open completion event number",
             p, rc ) ;
    }
    else {
        /*
         * Set the event flag in the control block - this has the side effect
         * of clearing the internal CS flag that causes the event flag to be
         * released when the file is closed.   We need to prevent that because
         * CSAPI manages the use of the open completion event flags.
         */
        rc = rCsIoControl( p->hiWrite.fHandle, 
            CSIOCTL_SET( CSIOCTL_EVENT_NUMBER ), *puwEvent, 0 ) ;
        if ( !CS_SUCCESS( rc ) ) {
            vCsNLogObjectError( "rCsIoControl() error setting open completion event number",
                 p, rc ) ;
        }
    }
    return( rc ) ;
}

PRIVATE RETCODE
rCsNFreeOpenCompletionEvent(
    CS_OBJECT_INFO  *p
) {
    RETCODE         rc ;
    UWORD           uwEvent ;

    rc = rCsNGetOpenCompletionEvent( p, &uwEvent ) ;
    if ( !CS_SUCCESS( rc ) ) {
        return( rc ) ;
    }
    rc = rCsNDisableBindingAndFreeEvent( &uwEvent ) ;
    if ( !CS_SUCCESS( rc ) ) {
        return( rc ) ;
    }
    /*
     * By default, writes are blocking.  Set the write IO completion event
     * flag to the common blocking event flag number until and unless the
     * write channel is set to non-blocking.  Another event flag will be
     * allocated at that time.
     */
    p->hiWrite.uwEvent = uwCsNGetBlockingEvent() ;
    rc = rCsIoControl( p->hiWrite.fHandle, 
        CSIOCTL_SET( CSIOCTL_EVENT_NUMBER ), p->hiWrite.uwEvent, NULL ) ;
    if ( !CS_SUCCESS( rc ) ) {
        vCsNLogObjectError( "rCsIoControl() error setting write event number",
             p, rc ) ;
    }
    return( rc ) ;
}

PRIVATE RETCODE
rCsNSetTimer(
    UWORD           uwEventNumber,
    ULONGWORD       ulInterval
) {
    RETCODE         rc ;

    rc = rCsSetTimer( uwEventNumber, ulInterval, uwEventNumber ) ;
    vCsNLogRetCode( "rCsSetTimer() error", rc ) ;
    return( rc ) ;
}

PRIVATE RETCODE
rCsNCancelTimerObj(
    CS_OBJECT_INFO  *p
){
    RETCODE         rc = CS_RETCODE_SUCCESS ;

    if ( _ISSETF( p->hiRead.uwFlags, H_IOACTIVE ) )  {
        _CLRF( p->hiRead.uwFlags, H_IOACTIVE ) ;
        rc = rCsCancelTimer( p->hiRead.uwEvent ) ;
        if ( !CS_SUCCESS( rc ) )  {
            vCsNLogObjectError( "rCsCancelTimer() error", p, rc ) ;
            return( rc ) ;
        }
        rc = rCsClearEvent(p->hiRead.uwEvent) ;
        if ( !CS_SUCCESS( rc ) )  {
            vCsNLogObjectError( "rCsClearEvent() error", p, rc ) ;
            return( rc ) ;
        }
        if ( p->uwDebugFlags & CS_OBJECT_WRITE_TRACE_D ) {
            CS_LPRINTF( "!tc %s T=%lu\n",
                sCsNShortName( p->sName ), p->ulTimerDuration ) ;
        }
    }
    return( rc ) ;
}

PRIVATE RETCODE
rCsNApplyTerminatorTable(
    CS_OBJECT_INFO  *p
){
    RETCODE         rc = CS_RETCODE_SUCCESS ;

    if ( p->pTermTable != NULL )  {
        rc = rCsIoControl( p->hiRead.fHandle,
            CSIOCTL_SET( CSIOCTL_TERM_BITMAP ),
            0, p->pTermTable ) ;
        vCsNLogObjectError( "rCsIoControl() error setting terminator table", p, rc ) ;
    }
    return( rc ) ;
}

PRIVATE RETCODE
rCsNSetImmediate(
    CS_OBJECT_INFO  *p,
    BOOLEAN         bImmediate
){
    RETCODE         rc ;

    rc = rCsIoControl( p->hiRead.fHandle, CSIOCTL_SET( CSIOCTL_IMMEDIATE ),
        bImmediate, NULL ) ;
    vCsNLogObjectError( "rCsIoControl() error setting immediate mode", p, rc ) ;
    return( rc ) ;
}

PRIVATE RETCODE
rCsNIssueRead(
    CS_OBJECT_INFO  *p,
    void            *sBuffer,
    ULONGWORD       ulIoLength,
    size_t          *pstTransferCount
){
    RETCODE         rc = CS_RETCODE_SUCCESS ;
    size_t          stLen = 0 ;

    if ( _ISSETF( p->hiRead.uwFlags, H_CHANOPEN ) )  {
        if ( _ISCLRF( p->hiRead.uwFlags, H_IOACTIVE ) )  {
            rc = rCsIoRead( sBuffer, (size_t) 1, (size_t) ulIoLength,
                &stLen, p->hiRead.fHandle ) ;
            if ( CS_SUCCESS( rc ) ) {
                if ( _ISCLRF( p->hiRead.uwFlags, H_BLOCKING ) )  {
                    _SETF( p->hiRead.uwFlags, H_IOACTIVE ) ;
                }
                else  {
                    vCsNIncCounter(p,&p->hiRead.ulBytes,stLen) ;
                    /*
                     * provide debugging assistance
                     */
                    if ( p->uwDebugFlags & CS_OBJECT_READ_TRACE ) {
                        vCsNIoTrace(p,'r',sBuffer,stLen,rc) ;
                        if ( p->uwDebugFlags & CS_OBJECT_READ_TRACE_D ) {
                            vCSAPIHexToLog( (UCHAR *)sBuffer,stLen) ;
                        }
                    }
                }
                p->hiRead.sBuffer = sBuffer ;
            }
            else {
                vCsNLogObjectError( "rCsIoRead() error", p, rc ) ;
            }
        }
    }
    if ( pstTransferCount != NULL ) { /* Return transfer count to caller */
        *pstTransferCount = stLen ;
    }
    return( rc ) ;
}

PRIVATE RETCODE
rCsNStartIo(
    CS_OBJECT_INFO  *p
){
    RETCODE         rc = CS_RETCODE_SUCCESS ;

    if (!p->bConfigSettingsApplied)  {
        vCsNApplyConfigSettings(p) ;
    }
    if (_ISSETF(p->hiRead.uwFlags,H_DOSTARTIO))  {
        _CLRF(p->hiRead.uwFlags,H_DOSTARTIO) ;
        rc = rCsNIssueRead( p, p->hiRead.sDynBuffer, 
            p->hiRead.ulIoLength, NULL ) ;
    }
    return(rc) ;
}

PRIVATE void
vCsNSetStartIo(
    CS_OBJECT_INFO *p,
    HANDLER_INFO *pHandlerInfo
){
    CSAPI_SB        *pCsApiSB = pCsCvt->pCsApi ;

    _SETF(pHandlerInfo->uwFlags,H_DOSTARTIO) ;
    pCsApiSB->bCsNDoStartIo = TRUE ;
    p++ ;
}

PRIVATE RETCODE
rCsNStartIoAll(
    void
){
    CS_OBJECT_INFO *p ;
    RETCODE rc = CS_RETCODE_SUCCESS ;
    CSAPI_SB        *pCsApiSB = pCsCvt->pCsApi ;
    int i ;

    if ( pCsApiSB->bCsNDoStartIo )  {
        pCsApiSB->bCsNDoStartIo = FALSE ;
        FOR_EACH_OBJECT(i,p)  {
            rc = rCsNStartIo(p) ;
            if (!CS_SUCCESS(rc))  {
                vCsNLogObjectError( "rCsNStartIo() error", p, rc ) ;
                break ;
            }
        } END_FOR_EACH_OBJECT
#if defined(AMQ_SUPPORT)
        if (!pCsApiSB->bAmqSysStartupWaitDone)  {
            void sys_enable(void) ;
            sys_enable() ;
            pCsApiSB->bAmqSysStartupWaitDone = TRUE ;
        }
#endif
    }
    return(rc) ;
}

void
vCsStartIoAll(
    void
){
    rCsNStartIoAll() ;
}

PRIVATE RETCODE
rCsNIoDone(
    CS_OBJECT_INFO  *p,
    HANDLER_INFO    *pInfo,
    RETCODE         *prIoStatus,
    ULONGWORD       *pulIoLength
){
    RETCODE         rc ;
    UWORD           uwTransferCount = 0 ;

    _CLRF( pInfo->uwFlags,H_IOACTIVE ) ;
    rc = rCsIoControl( pInfo->fHandle, CSIOCTL_GET( CSIOCTL_STATUS ),
        0, prIoStatus ) ;
    if ( !CS_SUCCESS( rc ) ) {
        vCsNLogObjectError( "rCsIoControl() error getting I/O completion status",
             p, rc ) ;
        return( rc ) ;
    }
    rc = rCsIoControl( pInfo->fHandle, CSIOCTL_GET( CSIOCTL_TRANSFER_COUNT ),
        0, &uwTransferCount ) ;
    if ( !CS_SUCCESS( rc ) ) {
        vCsNLogObjectError( "rCsIoControl() error getting I/O transfer count",
             p, rc ) ;
        return( rc ) ;
    }
    *pulIoLength = (ULONGWORD) uwTransferCount ;
    return( rc ) ;
}

PRIVATE RETCODE
rCsNSetBlocking(
    CS_OBJECT_INFO  *p,
    HANDLER_INFO    *pInfo
){
    RETCODE         rc = CS_RETCODE_SUCCESS ;

    rc = rCsIoControl( pInfo->fHandle, CSIOCTL_SET( CSIOCTL_EVENT_NUMBER ),
        uwCsNGetBlockingEvent(), NULL ) ;
    if ( !CS_SUCCESS( rc ) ) {
        vCsNLogObjectError( "rCsIoControl() error setting blocking event number", p, rc ) ;
        return( rc ) ;
    }
    rc = rCsNSetBlockingState( p, pInfo, TRUE ) ;
    _SETF( pInfo->uwFlags, H_BLOCKING ) ;
    return( rc ) ;
}

PRIVATE RETCODE
rCsNSetNonBlocking(
    CS_OBJECT_INFO  *p,
    HANDLER_INFO    *pInfo,
    RETCODE         (*pPrimaryHandler)(void *)
){
    RETCODE         rc = CS_RETCODE_SUCCESS ;

    rc = rCsNGetEventNumber( &pInfo->uwEvent ) ;
    if ( CS_SUCCESS( rc ) )  {
        rc = rCsIoControl( pInfo->fHandle,
            CSIOCTL_SET( CSIOCTL_EVENT_NUMBER ),
            pInfo->uwEvent, NULL ) ;
        vCsNLogObjectError( "rCsIoControl() error setting event number",
             p, rc ) ;
    }
    if ( CS_SUCCESS( rc ) )  {
        rc = rCsNSetBlockingState( p, pInfo, FALSE ) ;
        _CLRF( pInfo->uwFlags, H_BLOCKING ) ;
    }
    vCsEventWaitRoutine( pInfo->uwEvent, pPrimaryHandler, p ) ;
    return( rc ) ;
}

PRIVATE RETCODE
rCsNCloseChannel(
    HANDLER_INFO    *pInfo
){
    CS_FILE         fHandle = pInfo->fHandle ;
    RETCODE         rc = CS_RETCODE_SUCCESS ;

    if (fHandle != STDMHIN && fHandle != STDMHOUT)  {
        if ( pInfo->uwEvent != 0 )  {
            rc = rCsNDisableBindingAndFreeEvent( &pInfo->uwEvent ) ;
            if ( !CS_SUCCESS( rc ) )  {
                return( rc ) ;
            }
        }
        rc = rCsIoClose( fHandle ) ;
        vCsNLogRetCode( "rCsIoClose() error", rc ) ;
        pInfo->fHandle = 0 ;
        _CLRF( pInfo->uwFlags, H_CHANOPEN ) ;
        _CLRF( pInfo->uwFlags, H_IOACTIVE ) ;
    }
    return( rc ) ;
}

PRIVATE RETCODE
rCsNCloseObjectChannels(
    CS_OBJECT_INFO  *p
){
    RETCODE         rc = CS_RETCODE_SUCCESS ;
    CS_FILE         f = p->hiRead.fHandle ;

    if ( _ISSETF( p->hiWrite.uwFlags, H_OPENDELAY ) ) {
        _CLRF( p->hiWrite.uwFlags, H_OPENDELAY ) ;
        rc = rCsCancelTimer( p->hiWrite.uwEvent ) ;
        if ( !CS_SUCCESS( rc ) )  {
            return( rc ) ;
        }
        rc = rCsClearEvent( p->hiWrite.uwEvent ) ;
        if ( !CS_SUCCESS( rc ) )  {
            return( rc ) ;
        }
        rc = rCsNDisableBindingAndFreeEvent( &p->hiWrite.uwEvent ) ;
        if ( !CS_SUCCESS( rc ) )  {
            return( rc ) ;
        }
    }
    if ( f != 0 )  {
        rc = rCsNCloseChannel( &p->hiRead ) ;
        if ( !CS_SUCCESS( rc ) )  {
            return( rc ) ;
        }
        /*
         * If read handle and write handle are the same then
         * write file is already closed too. (CSIO_FILEs)
         */        
        if ( f == p->hiWrite.fHandle )  {
            p->hiWrite.fHandle = 0 ;
            _CLRF( p->hiWrite.uwFlags, H_CHANOPEN ) ;
            _CLRF( p->hiWrite.uwFlags, H_IOACTIVE ) ;
        }
    }
    /* 
     * Close write handle, if still open
     */
    if ( p->hiWrite.fHandle != 0 )  {
        rc = rCsNCloseChannel( &p->hiWrite ) ;
    }
    return( rc ) ;
}

PRIVATE RETCODE
rCsNIssueOpen(
    CS_OBJECT_INFO  *p
){
    RETCODE         rc ;

    rc = rCsIoOpen( sCsNShortName( p->sName ), p->OpenMode, 
        (UWORD)(((p->uwOpenFlags&(~(CSIO_IOTYPE_MASK))) | (p->uwReqIoType&CSIO_IOTYPE_MASK))),
        &p->hiWrite.fHandle ) ;
    vCsNLogObjectError( "Open exception", p, rc ) ;
    return( rc ) ;
}

PRIVATE void
vCsGetReOpenWaitPolicy(
    CS_OBJECT_INFO  *p,
    ULONGWORD       *pulReOpenDelay,
    BOOLEAN         *pbLogOpenAttempt
) {
    static ULONGWORD ulReOpenDelays[] = 
        { 0, 1, 5, 10, 50, 100, 100, 500, 1000, 1000, 6000, 12000 } ;
    ULONGWORD       ulMaxIndex = (((sizeof ulReOpenDelays)/(sizeof ulReOpenDelays[0])) - 1) ;
    ULONGWORD       ulIndex = p->ulReOpenAttempts ;
    BOOLEAN         bLogAttempt = TRUE ;
    ULONGWORD       ulDelay ;

    if ( ulIndex > ulMaxIndex )  {
        ulIndex = ulMaxIndex ;
        bLogAttempt = FALSE ;
    }
    ulDelay = ulReOpenDelays[ulIndex] ;
    if ( ulDelay == 0 )  {
        bLogAttempt = FALSE ;
    }
    if (p->OpenHandler != NULL)  {
        bLogAttempt = FALSE ;
    }
    *pulReOpenDelay = ulDelay ;
    *pbLogOpenAttempt = bLogAttempt ;
    return ;
}

PRIVATE RETCODE
rCsNStartReopen(
    CS_OBJECT_INFO  *p
) {
    RETCODE         rc = CS_RETCODE_SUCCESS ;
    BOOLEAN         bLogIt ;
    CHAR            sTime[25] ;
    CHAR            sSince[50] ;

    rc = rCsNCloseObjectChannels( p ) ;
    /*
     * To prevent excessive spinning, queue a timer for a delay
     * before making the reopen attempt.
     */
    if ( p->ulReOpenAttempts == 0 )  {
        vCsTimeTToLocalTimeT( &p->tOpenStarted, time( NULL ) ) ;
    }
    vCsGetReOpenWaitPolicy( p, &p->ulTimerDuration, &bLogIt ) ;
    rc = rCsNGetEventNumber( &p->hiWrite.uwEvent ) ;
    if ( !CS_SUCCESS( rc ) )  {
        return( rc ) ;
    }
    if ( p->ulTimerDuration == 0 ) {
        rc = rCsSetEvent( p->hiWrite.uwEvent ) ;
    }
    else {
        rc = rCsNSetTimer( p->hiWrite.uwEvent, p->ulTimerDuration )  ;
    }
    if ( !CS_SUCCESS( rc ) )  {
        return( rc ) ;
    }
    _SETF( p->hiWrite.uwFlags, H_OPENDELAY ) ;
    vCsEventWaitRoutine( p->hiWrite.uwEvent, rCsNReopen, p ) ;
    if ( bLogIt ) {
        if ( ( p->ulTimerDuration % 100 ) != 0 ) {
            sprintf( sTime, "%lu.%02lu", p->ulTimerDuration / 100, 
                p->ulTimerDuration % 100 ) ;
        }
        else {
            sprintf( sTime, "%lu", p->ulTimerDuration/100 ) ;
        }
        sCsFormatLocalTimeT( sSince, &p->tOpenStarted ) ;
        CS_LPRINTF( "%lu reopen attempts on object %s since %s, next attempt in %s seconds.\n",
            p->ulReOpenAttempts, p->sName, sSince, sTime ) ;
    } 
    return( rc ) ;
}

PRIVATE RETCODE
rCsNReopen(
    void            *pvParam
) {
    CS_OBJECT_INFO  *p = pvParam ;
    RETCODE         rc ;
    UWORD           uwEvent ;

    _CLRF( p->hiWrite.uwFlags, H_OPENDELAY ) ;
    /*
     * Free the event flag used by the reopen delay timer
     */
    rc = rCsNDisableBindingAndFreeEvent( &p->hiWrite.uwEvent ) ;
    if ( !CS_SUCCESS( rc ) ) {
        return( rc ) ;
    }
    p->ulReOpenAttempts++ ;
    rc = rCsNIssueOpen( p ) ;   /* Reopen the write channel */
    if ( !CS_SUCCESS( rc ) ) {
        rc = rCsNOpenHandler( p ) ;
        return( rc ) ;
    }
    /*
     * Register asynchronous open completion handler.
     *
     * The assumption here is that the destination was originally opened
     * asynchronously and is being opened asynchronously again, so CsIoOpen()
     * allocated an open completion event flag.
     */
    rc = rCsNGetOpenCompletionEvent( p, &uwEvent ) ;
    if ( !CS_SUCCESS( rc ) ) {
        return( rc ) ;
    }
    if ( uwEvent != 0 )  {
        vCsEventWaitRoutine( uwEvent, rCsNOpenHandler, p ) ;
        _SETF( p->hiWrite.uwFlags, H_OPENING ) ;
    }
    else {
        rc = RETURN_CODE( CS_STATUS_FATAL, CS_REASON_NO_EVENT ) ;
        vCsNLogObjectError( "Asynchronous reopen occurred synchronously", p, rc ) ;
    }
    return( rc ) ;
}

PRIVATE RETCODE
rCsNOpenHandler(
    void            *pvParam
) {
    CS_OBJECT_INFO  *p = pvParam ;
    RETCODE         rc = CS_RETCODE_SUCCESS ;
    RETCODE         rIoStatus = RETURN_CODE( CS_STATUS_WARNING, CS_REASON_CONNECTFAIL ) ;
    ULONGWORD       ulIoLength = 0 ;
    CHAR            sSince[50] ;

    _CLRF( p->hiWrite.uwFlags, H_OPENING ) ;
    if ( p->hiWrite.fHandle != 0 ) {    /* Open completed successfully */
        rc = rCsNFreeOpenCompletionEvent( p ) ;
        if ( !CS_SUCCESS( rc ) ) {
            return( rc ) ;
        }
        rc = rCsNIoDone( p, &p->hiWrite, &rIoStatus, &ulIoLength ) ;
        if ( !CS_SUCCESS( rc ) ) {
            return( rc ) ;
        }
    }
    else {
        rIoStatus = RETURN_CODE( CS_STATUS_WARNING, CS_REASON_CONNECTFAIL ) ;
        ulIoLength = 0 ;
    }
    if ( !CS_SUCCESS( rIoStatus ) ) {
        if (p->OpenHandler == NULL)  {
            vCsNLogObjectError( "Asynchronous open exception", p, rIoStatus ) ;
        }
        else  {
            _SETF( p->hiWrite.uwFlags, H_INHANDLER ) ;
            rc = (*(p->OpenHandler))(
                p->Object,
                rIoStatus,
                NULL,
                0,
                p->pSB
            ) ;
            _CLRF( p->hiWrite.uwFlags, H_INHANDLER ) ;
            if ( !CS_SUCCESS( rc ) )  {
                vCsNLogObjectError( "Open handler error", p, rc ) ;
                if ( CS_FATAL( rc ) ) {
                    return( rc ) ;
                }
            }
        }
        rc = rCsNStartReopen( p ) ;
        return( rc ) ;
    }
    /*
     * New channel opened successfully...
     */
    if (p->OpenHandler == NULL)  {
        sCsFormatLocalTimeT( sSince, &p->tOpenStarted ) ;
        CS_LPRINTF( "%s successfully opened after %lu failed attempts since %s.\n",
            p->sName, p->ulReOpenAttempts-1, sSince ) ;
    }
    p->ulReOpenAttempts = 0 ;
    if ( _ISSETF( p->hiWrite.uwFlags, H_BLOCKING ) )  {
        /*
         * Write channel had been set to blocking mode so (re-)set
         * new channel to blocking mode also.
         */
        rc = rCsNSetBlocking( p, &p->hiWrite ) ;
    }
    else  {
        rc = rCsNSetNonBlocking( p, &p->hiWrite, rCsNWriteHandler ) ;
    }
    if ( CS_SUCCESS( rc ) )  {
        /*
         * Write channel is now open, (re-)create a separate read channel
         */
        _SETF( p->hiWrite.uwFlags, H_CHANOPEN ) ;
        p->uwIoType = uwCsFileIoType( p->hiWrite.fHandle ) ;
        if ( _ISCLRF( p->hiRead.uwFlags, H_BLOCKING ) ) {
            /*
             * Note that asynchronously opened channels explicitly
             * DO NOT SUPPORT blocking read operations.
             */
            rc = rCsSetReadHandler( p->Object, p->hiRead.ulIoLength, p->hiRead.Handler ) ;

            if ( CS_SUCCESS( rc ) )  {
                rc = rCsNApplyTerminatorTable( p ) ;
            }
            if ( CS_SUCCESS( rc ) )  {
                if ( _ISSETF( p->hiRead.uwFlags, H_IMMEDIATE ) )  {
                    rc = rCsNSetImmediate( p, TRUE ) ;
                }
            }
        }
        else if (p->OpenMode != Write)  {
            rc = RETURN_CODE( CS_STATUS_ERROR, CS_REASON_UNSUPPORTED_CONFIG ) ;
            vCsNLogObjectError( "Persistent objects do not support blocking reads", p, rc ) ;
        }
    }

    if ( CS_SUCCESS( rc ) )  {
        if ( p->OpenHandler != NULL )  {
            _SETF( p->hiRead.uwFlags, H_INHANDLER ) ;
            rc = (*(p->OpenHandler))(
                p->Object,
                rIoStatus,
                p->hiRead.sBuffer,
                p->hiRead.ulIoLength,
                p->pSB
            ) ;
            _CLRF( p->hiRead.uwFlags, H_INHANDLER ) ;
            if ( !CS_SUCCESS( rc ) )  {
                vCsNLogObjectError( "Open handler exception", p, rc ) ;
                if ( CS_FATAL( rc ) ) {
                    return( rc ) ;
                }
            }
        }
    }
    return( rc ) ;    
}

PRIVATE RETCODE
rCsNWriteHandler( 
    void            *pvParam
) {
    CS_OBJECT_INFO  *p = pvParam ;
    RETCODE         rIoStatus ;
    RETCODE         rc ;
    ULONGWORD       ulIoLength ;

    if ( _ISSETF( p->hiWrite.uwFlags, H_CHANOPEN ) )  {
        rc = rCsNIoDone( p, &p->hiWrite, &rIoStatus, &ulIoLength ) ;
        if ( !CS_SUCCESS( rc ) ) {
            return( rc ) ;
        }
    }
    else  {
        /*
         * Artificial write I/O completion caused by a write
         * to a asynchronously opened file that is currently closed.
         *
         * Simulate the normal completion of the write.  Buffer pointer
         * and I/O length were saved when the write was queued.
         *
         * This code will deliver only one write completion event even
         * if the application makes multiple calls to rCsWrite() before
         * returning to the event processing loop.
         */
        rc = rCsNDisableBindingAndFreeEvent( &p->uwWriteProxyEvent ) ;
        if ( !CS_SUCCESS( rc ) ) {
            return( rc ) ;
        }
        ulIoLength = p->hiWrite.ulIoLength ;
        rIoStatus = CS_RETCODE_SUCCESS ;
    }
    _SETF( p->hiWrite.uwFlags, H_INHANDLER ) ;
    rc = (*(p->hiWrite.Handler))(
        p->Object,
        rIoStatus,
        p->hiWrite.sBuffer,
        ulIoLength,
        p->pSB
    ) ;
    _CLRF( p->hiWrite.uwFlags, H_INHANDLER ) ;
    if ( !CS_SUCCESS( rc ) )  {
        vCsNLogObjectError( "Write completion handler exception", p, rc ) ;
    }
    return( rc ) ;
}

PRIVATE size_t
stStringLength(
    char *sStr,
    size_t stMaxLen
){
    size_t i ;

    for (i=0 ; i<stMaxLen && sStr[i] != 0 ; i++) ;

    return(i) ;
}

PRIVATE RETCODE
rCsNReadHandler( 
    void *pvParam
) {
    CS_OBJECT_INFO *pTable = pvParam ;
    RETCODE rIoStatus ;
    RETCODE rc ;
    RETCODE rcUser = CS_RETCODE_SUCCESS ;
    ULONGWORD ulIoLength ;
    CS_OBJECT_INFO *p ;
    CS_OBJECT_INFO *pHandler ;
    ARCS_CSIO_DEBUG_TX *pDbgCtlMsg ;
    MH_STATUS Hdr ;
    MH_STATUS *pMh = &Hdr ;
    BOOLEAN bMessageProcessed = FALSE ;
    BOOLEAN bObjectFound = FALSE ;
    ULONGWORD ulIoLengthDbg ;
    int     i ;

    rc = rCsNIoDone(pTable,&pTable->hiRead,&rIoStatus,&ulIoLength) ;
    if ( !CS_SUCCESS( rc ) ) {
        return( rc ) ;
    }
    pHandler = pTable ;   /* default Handler object */
    if ( pTable->hiRead.fHandle == STDMHIN ) {
        /*
         * intercept private control messages 
         */
        ulIoLengthDbg = ulIoLength ;

        if (pTable->uwIoType == CSIO_MH)  {
            pDbgCtlMsg = (ARCS_CSIO_DEBUG_TX *)
                pGetMhReadInfo(STDMHIN,&pMh,pTable->hiRead.sBuffer,&ulIoLengthDbg) ;
        }
        else  {
            pDbgCtlMsg = (ARCS_CSIO_DEBUG_TX *)pTable->hiRead.sBuffer ;
        }

        if ( ulIoLengthDbg >= sizeof ( ARCS_CSIO_DEBUG_TX ) ) {
            if ( pDbgCtlMsg->uwTxId == __ARCS_TXID_CSIO_DEBUG )  {
                bMessageProcessed = TRUE ;
                switch (pDbgCtlMsg->uwSubTxId)  {
                    case CSIO_DEBUG_ZEROCOUNT:
                        /* fall through */
                    case CSIO_DEBUG_USER:
                        /* fall through. */
                    case CSIO_DEBUG_WRITEFLAGS:  {
                        char *sObjName ;
                        char *s ;
                        char *s1 = pDbgCtlMsg->pcName ;
                        char *s2 = strchr(s1,'\1') ;

                        if (s2 != NULL)  {
                            *s2++ = 0 ;
                            /*
                             * special check here for user debug because ADCTRL
                             * packs the command arguments in the same order
                             * regardless of function and the "u" option has the
                             * object name BEFORE the parameter.
                             */
                            if (pDbgCtlMsg->uwSubTxId == CSIO_DEBUG_USER)  {
                                sObjName = s1 ;
                                s = s2 ;
                            }
                            else  {
                                s = s1 ;
                                sObjName = s2 ;
                            }
                            /*
                             * go through the object list and select the specified
                             * object or all objects, and apply the required
                             * treatment.
                             */
                            {
                                char *sObjFrag = sObjName ;
                                char *sMatch ;
                                char *sObjTerm = strstr(sObjName,"...") ;
                                if (sObjTerm != NULL)  {
                                    if (sObjTerm == sObjName)  {
                                        sObjFrag = &sObjName[3] ;
                                        sObjTerm = strstr(sObjFrag,"...") ;
                                        if (sObjTerm != NULL)  {
                                            *sObjTerm = 0 ;
                                        }
                                    }
                                    else  {
                                        *sObjTerm = 0 ;
                                    }
                                }

                            FOR_EACH_OBJECT(i,p)  {
                                if (p->Object.iIndex <= 0)  {
                                    continue ;
                                }
                                sMatch = strstr(p->sName,sObjFrag) ;
                                if (sMatch)  {
                                    if (pDbgCtlMsg->uwSubTxId !=
                                        CSIO_DEBUG_USER)  {
                                        rc = rCsNModifyObjectDebug(p,pDbgCtlMsg) ;
                                    }
                                    else if (p->UserDebugHandler != NULL)  {
                                        /*
                                         * call user-specified debug handler.
                                         * use the read handler's "in handler"
                                         * flag - maybe no reason to do this but
                                         * the debug handler might call some of
                                         * the other framework that looks at the
                                         * "in handler" flag.
                                         */
                                        _SETF( p->hiRead.uwFlags, H_INHANDLER ) ;
                                        rc = (*(p->UserDebugHandler))(
                                            p->Object,
                                            rc,
                                            s,
                                            stStringLength(s,
                                                ulIoLengthDbg-
                                                (s-(char *)pDbgCtlMsg)),
                                            p->pSB
                                        ) ;
                                        _CLRF( p->hiRead.uwFlags, H_INHANDLER ) ;
                                    }
                                    bObjectFound = TRUE ;
                                    /* NO break here! */
                                }
                            } END_FOR_EACH_OBJECT
                            if (sObjTerm != NULL)  {
                                *sObjTerm = '.' ;
                            }
                            }
                            /*
                             * provide diagnostics if no matching object found
                             */
                            if ( !bObjectFound ) {
                                CS_LPRINTF( "Object \"%s\" is unknown.\n",
                                    sObjName ) ;
                            }
                        }
                        /* fall through to enumerate object flags. */
#if defined __has_attribute
#  if __has_attribute(fallthrough)
                        __attribute__ ((fallthrough));
#  endif
#endif
                    }
                    case CSIO_DEBUG_ENUMOBJECTS:  {
                        vCsNEnumerateObjects() ;
                        break ;
                    }
                    case CSIO_DEBUG_COMPIDDEBUG:  {
                        vCsAlterDebugStates(pDbgCtlMsg->pcName) ;
                        strcpy(pDbgCtlMsg->pcName,"OK\n") ;
                        pDbgCtlMsg->uwSubTxId = CSIO_DEBUG_ENUMOBJECTS ;
                        vCsNSendDebugReply(pDbgCtlMsg,-1) ;
                        break ;
                    }
                }
            }
        }
        if ((!bMessageProcessed) && pTable->uwIoType == CSIO_MH) {
            /*
             * Search the object table to see if there are any
             * channels open to this destination
             */
            //todo - make a linked list of private MH channels sorted by
            //destid so that this search looks only at MH channels and not
            //all objects.
            //
            FOR_EACH_OBJECT(i,p)  {
                if (p->DestId == pMh->SrcId &&
                    p->hiRead.Handler != NULL) {
                    /*
                     * Handler for messages from this destination found.
                     * Call the specified user handler function making it
                     * it look like the message came from a private channel
                     * to/from this destination.
                     */
                    pHandler = p ;
                    break ; /* Take the first match */
                }
            } END_FOR_EACH_OBJECT
        }
    } /* end if STDMHIN */
    /*
     * call the user-specified i/o completion handler
     * unless the message has been processed internally
     */
    if ( ! bMessageProcessed ) {
        pTable->hiRead.sBuffer[ulIoLength] = 0 ;    /* terminate */
        vCsNIncCounter(pHandler,&pHandler->hiRead.ulBytes,ulIoLength) ;
        /*
         * provide debugging assistance
         */
        if ( pTable->uwDebugFlags & CS_OBJECT_READ_TRACE ) {
            vCsNIoTrace(pTable,'r',pTable->hiRead.sBuffer,ulIoLength,rc) ;
            if ( pTable->uwDebugFlags & CS_OBJECT_READ_TRACE_D ) {
                vCSAPIHexToLog( (UCHAR*) pTable->hiRead.sBuffer, ulIoLength ) ;
            }
        }
        /*
         * Check for I/O errors on disconnectable channels
         */
        if ( !CS_SUCCESS( rIoStatus ) )  {
            if ( _ISSETF( pTable->hiRead.uwFlags, H_ASYOPEN ) ) {
                /*
                 * I/O error on a persistent channel,
                 * close and reopen channel on all errors.
                 */
                vCsNLogObjectError( "Read error", pTable, rIoStatus ) ;
                rc = rCsNStartReopen( pTable ) ;
                /*
                 * Skip queueing another read request until
                 * the channel is closed and reopened.
                 */
                return( CS_RETCODE_SUCCESS ) ;            
            }
            /*
             * Do not call user read completion handler if an
             * I/O error occurred, rather simply requeue the read.
             */
            bMessageProcessed = TRUE ;
        }
        else  {
            /*
             * This looks a little bit funny, and it masks a success reason
             * code, but it goes with the code below which checks the rcUser
             * value for CS_RETCODE_SUCCESS and sets up for a canonical handler
             * which returns the same RETCODE we passed it and expects a
             * successful I/O status to result in a requeued read operation.
             */
            rIoStatus = CS_RETCODE_SUCCESS ;
        }
        /* 
         * Call User-defined read completion handler
         */
        if (!bMessageProcessed)  {
            _SETF(pHandler->hiRead.uwFlags,H_INHANDLER) ;

            CSAPI_OBJECT_EVENT(
                EVT_CSAPI_READ_DONE,
                pHandler->hiRead.Handler,
                pHandler,
                rIoStatus,
                pTable->hiRead.sBuffer,
                ulIoLength,
                pHandler->pSB
            ) ;

            _CLRF(pHandler->hiRead.uwFlags,H_INHANDLER) ;
        }
    }
    if ( !CS_SUCCESS( rcUser ) )  {
        vCsNLogObjectError( "Read handler exception", pTable, rcUser ) ;
        return( rcUser ) ;
    }
    /*
     * queue another read if we need to. (If non-blocking)
     */
    if ( ( CS_SUCCESS( rc ) ) && ( rcUser != CS_OBJECT_SUSPEND_READ ) )  {
        rc = rCsNIssueRead( pTable, pTable->hiRead.sDynBuffer, 
            pTable->hiRead.ulIoLength, NULL ) ;
    }
    return( rc ) ;
}

PRIVATE RETCODE
rCsNFreeObject(
    CS_OBJECT_INFO  *p
){
    RETCODE         rc ;

    vCsNFreeObjectHooks(p) ;

    if (p->hiRead.sDynBuffer != NULL && _ISSETF(p->hiRead.uwFlags,H_DYNBUFFER))  {
        CS_FREE(p->hiRead.sDynBuffer) ;    /* drop any dynamic buffer */
    }
    if ( !p->bTimer )  {
        rc = rCsNCloseObjectChannels( p ) ; /* Close channels, stop I/O */
        if ( !CS_SUCCESS( rc ) )  {
            return( rc ) ;
        }
    }
    else { /* timer */
        if ( _ISCLRF( p->hiRead.uwFlags, H_FREEREQ ) )  {
            rc = rCsNCancelTimerObj( p ) ;     
            if ( !CS_SUCCESS( rc ) )  {
                return( rc ) ;
            }
            rc = rCsNDisableBindingAndFreeEvent( &p->hiRead.uwEvent ) ;
            if ( !CS_SUCCESS( rc ) )  {
                return( rc ) ;
            }
            if ( _ISSETF( p->hiRead.uwFlags, H_INHANDLER ) )  {
                _SETF( p->hiRead.uwFlags, H_FREEREQ ) ;
                return( CS_RETCODE_SUCCESS ) ;
            }
        }
    }
    vCsFreeOrNot(p->sName) ;
    vCsFreeOrNot((void *)p->pTermTable) ;
    memset(p,0,sizeof *p) ;
    p->Object.iIndex = CS_INVALID_OBJECT ;
    return( CS_RETCODE_SUCCESS ) ;
}

CS_API RETCODE
rCsSetReadHandler(
    CSOBJECT        Object,
    ULONGWORD       ulIoLength,
    P_EVENT_HANDLER pHandler
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    p->hiRead.Handler = pHandler ;
    if ( ( CS_SUCCESS( rc ) ) && ( pHandler != NULL ) &&
        (!((p->uwIoType == CSIO_MH) && (p->hiRead.fHandle == 0))))  {
        _CLRF( p->hiRead.uwFlags, H_BLOCKING ) ;
        if ( p->bTimer )  {
            /*
             * if the timer was not configured as "disabled", and the
             * user specified an explicit timeout (not a meta-function),
             * then store the specified value as the "last timeout".
             */
            if (p->ulTimerDuration != CS_OBJECT_TIMER_DISABLED)  {
                if (!_CS_OBJLEN_ISFUNC(ulIoLength))  {
                    p->ulTimerDuration = ulIoLength ;
                }
            }
        }
        else {
            p->hiRead.ulIoLength = ulIoLength ;
            /*
             * Allocate read buffer if not already allocated.
             *
             * This buffer is not allocated using vCsAllocateOrDie() so
             * that applications that specify an absurd read buffer size
             * will receive a more reasonable response than instant death.
             */
            if ( _ISCLRF( p->hiRead.uwFlags, H_DYNBUFFER ) )  {
                /*
                 * Allocate read buffer one byte larger than specified by the
                 * application to allow room for a terminating null byte to be
                 * appended to the data read.
                 */
                p->hiRead.sDynBuffer = CS_CALLOC( p->hiRead.ulIoLength + 1 ) ;
                if ( p->hiRead.sDynBuffer == NULL ) {
                    return(RETURN_CODE(CS_STATUS_FATAL,CS_REASON_INSUF_MEMORY)) ;
                }
                else {
                    _SETF( p->hiRead.uwFlags, H_DYNBUFFER ) ;
                }
            }
            if ( _ISCLRF( p->hiRead.uwFlags, H_CHANOPEN ) )  {
                /*
                 * No read channel open yet.
                 *
                 * Create the read channel from the write channel if the write
                 * channel is open.  If it is not open, the read channel will
                 * be created by this function when it is called from the open
                 * completion handler.
                 */
                if ( _ISSETF( p->hiWrite.uwFlags, H_CHANOPEN ) )  {
                    if ( p->uwIoType != CSIO_MH )  {
                        rc = rCsDupCsFile( &p->hiRead.fHandle, p->hiWrite.fHandle ) ;
                    }
                    _SETF( p->hiRead.uwFlags, H_CHANOPEN ) ;
                }
            }
            if ( ( CS_SUCCESS( rc ) ) && 
                 ( _ISSETF( p->hiRead.uwFlags, H_CHANOPEN ) ) )  {
                rc = rCsNSetNonBlocking( p, &p->hiRead, rCsNReadHandler ) ;
                if ( !CS_SUCCESS( rc ) ) {
                    return( rc ) ;
                }
                vCsNSetStartIo( p, &p->hiRead ) ;
            }
        }
    }
    return( rc ) ;
}

CS_API RETCODE
rCsRead(
    CSOBJECT        Object,
    void            *sBuffer,
    ULONGWORD       ulIoLength,
    ULONGWORD       *pulLength
){
    size_t          stLen = 0 ;
    OBJ_API(rc,p,Object,CSN_RC_INVOBJ) ;

    if ( !p->bTimer )  {
        if ( p->hiRead.fHandle != 0 )  {
            /*
             * check for read continue on non-blocking file.
             */
            if ( ( _ISCLRF( p->hiRead.uwFlags, H_BLOCKING ) &&
                   ulIoLength == CS_OBJECT_CONTINUE_READ ) )  {
                /*
                 * if there is already a read pending, this will no-op
                 */
                rc = rCsNIssueRead( p, p->hiRead.sDynBuffer, p->hiRead.ulIoLength, NULL ) ;
            }
            else  {
                if ( ( sBuffer == NULL ) && 
                     ( _ISCLRF( p->hiRead.uwFlags, H_BLOCKING ) ) ) {
                    sBuffer = p->hiRead.sDynBuffer ;
                }
                rc = rCsNIssueRead( p, sBuffer, ulIoLength, &stLen ) ;
            }
        }
        else  {
            CS_LPRINTF( "Read attempt on write-only file \"%s\".\n", p->sName ) ;
            rc = RETURN_CODE( CS_STATUS_ERROR, CS_IOERR_ACCESS_TYPE ) ;
        }
    }
    if ( pulLength != NULL )  {
        *pulLength = (ULONGWORD)stLen ;
    }
    return( rc ) ;
}

static void
vCsNLogHighres(
    CS_OBJECT_INFO *p,
    char cWhat
){
    CS_LPRINTF( "!h%c %s T=%ld.%09lds (%s)\n",
        cWhat,
        sCsNShortName(p->sName),
        ((CS_HIGHRES_TIME_T*)p->hiRead.sDynBuffer)->Seconds,
        ((CS_HIGHRES_TIME_T*)p->hiRead.sDynBuffer)->NanoSeconds,
        ((p->hiWrite.ulIoLength == CS_TIME_ABSOLUTE) ?
            "abs" : "delta" )) ;
}

PRIVATE RETCODE
rCsDoInternalWrite(
    CSOBJECT    Object,
    RETCODE     rc,
    char        *sBuffer,
    ULONGWORD   ulIoLength,
    void        *pvParam
){
    // unused parameter
    (void)Object;
    
    size_t          nb ;
    char            *sKind ;
    CS_OBJECT_INFO  *p = pvParam ;

    if ( p->bTimer )  {
        rc = rCsNCancelTimerObj( p ) ;
        if ( !CS_SUCCESS( rc ) )  {
            return( rc ) ;
        }
        if ( ulIoLength != CS_OBJECT_CANCEL_TIMER )  {
            if ( sBuffer == NULL )  {
                /*
                 * we have:
                 *
                 * ulIoLength           = value supplied by user - possibly a
                 *                        meta-function.
                 *
                 * p->hiRead.ulIoLength = value from config record
                 *
                 * p->ulTimerDuration   = last timeout, or if the timer was
                 *                        disabled in the configuration file
                 *                        the value CS_OBJECT_TIMER_DISABLED.
                 */
                sKind = "" ;
                if ( ulIoLength == CS_OBJECT_LAST_TIMEOUT )  {

                    ulIoLength = p->ulTimerDuration ;
                    sKind = " (LAST)" ;
                }
                else if ( ulIoLength == CS_OBJECT_CURRENT_TIMEOUT)  {
                    sKind = " (CUR)" ;
                    goto configured_timeout ;
                }
                else if ( ulIoLength == CS_OBJECT_CONFIGURED_TIMEOUT )  {
                    sKind = " (CFG)" ;
configured_timeout: ;
                    ulIoLength = p->hiRead.ulIoLength ;
                    p->ulTimerDuration = ulIoLength ;
                }
                else if (!_CS_OBJLEN_ISFUNC(ulIoLength))  {
                    p->ulTimerDuration = ulIoLength ;
                }
                else  {
                    CS_LPRINTF("!rCsWrite(%s,NULL,%08lX) invalid function.\n",
                        p->sName,ulIoLength) ;
                    return(RETURN_CODE(
                        CS_STATUS_ERROR,
                        CS_REASON_INVALID_FUNCTION
                    )) ;
                }
                if ( p->ulTimerDuration == CS_OBJECT_TIMER_DISABLED )  {
                    if ( p->uwDebugFlags & CS_OBJECT_WRITE_TRACE ) {
                        CS_LPRINTF( "!td %s\n", sCsNShortName( p->sName ) ) ;  
                    }
                }
                else {  /* Set timer for requested duration */
                    rc = rCsNSetTimer( p->hiRead.uwEvent, ulIoLength) ;
                    if ( p->uwDebugFlags & CS_OBJECT_WRITE_TRACE ) {
                        CS_LPRINTF( "!ts %s T=%lu%s\n",
                            sCsNShortName(p->sName),  
                            ulIoLength,sKind ) ;
                    }
                }
            }
            else  {
                rc = rCsSetHighResTimer( p->hiRead.uwEvent, (void *)sBuffer,
                    p->hiRead.uwEvent, ulIoLength) ;
                if (p->hiRead.sDynBuffer == NULL)  {
                    p->hiRead.sDynBuffer = CS_CALLOC(
                        sizeof (CS_HIGHRES_TIME_T)) ;
                    if (p->hiRead.sDynBuffer == NULL)  {
                        return(RETURN_CODE(
                            CS_STATUS_FATAL,CS_REASON_INSUF_MEMORY
                        )) ;
                    }
                    _SETF(p->hiRead.uwFlags,H_DYNBUFFER) ;
                }
                {
                    CS_HIGHRES_TIME_T *pTime = (void *)p->hiRead.sDynBuffer ;

                    *pTime = *((CS_HIGHRES_TIME_T *)sBuffer) ;
                    p->hiWrite.ulIoLength = ulIoLength ;
                }
                /*
                 * Log "High Resolution Timer Set" event
                 */
                if ( p->uwDebugFlags & CS_OBJECT_WRITE_TRACE ) {
                    vCsNLogHighres(p,'s') ;
                }
                vCsNLogObjectError( "rCsSetHighResTimer() error", p, rc ) ;
            }
            if (CS_SUCCESS(rc))  {
                vCsNIncCounter(p,&p->hiWrite.ulBytes,1) ;
                _SETF(p->hiRead.uwFlags,H_IOACTIVE) ;
            }
        }
    }
    else  { /* Write to non-timer */
        if ( _ISCLRF( p->hiWrite.uwFlags, H_CHANOPEN ) )  {
            /*
             * Async open not complete yet, no-op the write
             */
            if ( _ISCLRF( p->hiWrite.uwFlags, H_BLOCKING ) )  {
                /*
                 * Non-Blocking Write.
                 *
                 * Save the address of the write buffer and the write count
                 * so that the write I/O completion handler can be called.
                 */
                p->hiWrite.sBuffer = sBuffer ;
                p->hiWrite.ulIoLength = ulIoLength ;
                /*
                 * Set the write I/O completion event flag so that the
                 * completion handler will be called when normal
                 * event dispatching resumes.  This is done instead
                 * of calling the write completion handler directly
                 * to avoid any possibility of recursion if the write
                 * handler makes further calls to rCsWrite().
                 */
                rc = rCsNGetEventNumber( &p->uwWriteProxyEvent ) ;
                if ( !CS_SUCCESS( rc ) )  {
                    return( rc ) ;
                }
                vCsEventWaitRoutine( p->uwWriteProxyEvent, rCsNWriteHandler, p ) ;
                rc = rCsSetEvent( p->uwWriteProxyEvent ) ;
                vCsNLogRetCode( "rCsSetEvent() error", rc ) ;
            }
            else  {
                /*
                 * Blocking write to closed channel.
                 *
                 * Return success.  No I/O occurs.
                 */
                if ( p->uwDebugFlags & CS_OBJECT_WRITE_TRACE ) {
                    vCsNIoTrace(p,'w',sBuffer,ulIoLength,rc) ;
                }

                rc = RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_LINKDISCONNECT ) ;
            }
        }
        else {
            /*
             * Channel open, proceed with starting the write
             */
            if ( p->hiWrite.fHandle != 0 ) {
                if (_ISCLRF(p->hiWrite.uwFlags,H_BLOCKING) &&
                    _ISSETF(p->hiWrite.uwFlags,H_IOACTIVE))  {
                    rc = RETURN_CODE( CS_STATUS_WARNING, CS_REASON_NOT_QUEUED ) ;
                    vCsNLogObjectError( "Write attempt while write active", p, rc ) ;
                    return( rc ) ;
                }
                rc = rCsIoWrite( sBuffer, 1, (size_t)ulIoLength, &nb, p->hiWrite.fHandle ) ;
                vCsNLogObjectError( "rCsIoWrite() error", p, rc ) ;
                if ( CS_SUCCESS( rc ) )  {
                    vCsNIncCounter(p,&p->hiWrite.ulBytes,ulIoLength) ;
                    /*
                     * successful write, if this is a non-blocking write
                     * then remember write is active, and what buffer.
                     */
                    if (_ISCLRF(p->hiWrite.uwFlags,H_BLOCKING))  {
                        p->hiWrite.sBuffer = sBuffer ;
                        _SETF( p->hiWrite.uwFlags, H_IOACTIVE ) ;
                    }
                }
                else  {
                    /*
                     * Error during write, if the channel is persistent then
                     * use this as a signal to close and reopen the channel.
                     */
                    if ( _ISSETF( p->hiWrite.uwFlags, H_ASYOPEN ) )  {
                        rc = rCsNStartReopen( p ) ;
                    }
                }
                /*
                 * provide debugging assistance
                 */
                if ( p->uwDebugFlags & CS_OBJECT_WRITE_TRACE ) {
                    vCsNIoTrace(p,'w',sBuffer,ulIoLength,rc) ;
                    if ( p->uwDebugFlags & CS_OBJECT_WRITE_TRACE_D ) {
                        vCSAPIHexToLog( (UCHAR*)sBuffer, ulIoLength ) ;
                    }
                }
            }
            else  {
                rc = CSN_RC_INVOBJ ;
                vCsNLogObjectError( "Write detected to closed file", p, rc ) ;
            }
        }
    }
    return( rc ) ;
}

CS_API RETCODE
rCsWrite(
    CSOBJECT        Object,
    void            *sBuffer,
    ULONGWORD       ulIoLength
){
    RETCODE rcUser ;
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    CSAPI_OBJECT_EVENT(
        EVT_CSAPI_WRITE,
        rCsDoInternalWrite,
        p,
        rc,
        sBuffer,
        ulIoLength,
        p
    ) ;

    return(rcUser) ;
}

PRIVATE RETCODE
rCsSetTermTableL(
    CSOBJECT Object,
    void *pvTerms,
    size_t stTermLen
){
    TERM_TABLE *pTermTable ;
    UCHAR *pucMask ;
    UCHAR c ;
    size_t i ;
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

#define MASK_LEN (256/8)

    if (p->uwIoType == CSIO_DEVICE ||
        p->uwIoType == CSIO_NET)  {
        pTermTable = p->pTermTable ;
        if (pTermTable == NULL)  {
            pTermTable = pvCsAllocateOrDie((sizeof *pTermTable)+MASK_LEN) ;
            p->pTermTable = pTermTable ;
            pTermTable->pucTermMasks = (void *)&pTermTable[1] ;
            pTermTable->uwLength = MASK_LEN ;
        }
        pucMask = pTermTable->pucTermMasks ;
        memset(pucMask,0,MASK_LEN) ;
        for (i=0 ; i<stTermLen ; i++)  {
            c = ((UCHAR *)pvTerms)[i] ;
            pucMask[c>>3] |= (1<<(c&7)) ;
        }
    }
    return(rc) ;
}

PRIVATE RETCODE
rTimerExpired(
    void            *pvParam
){
    CS_OBJECT_INFO  *p = pvParam ;
    RETCODE         rc ;
    /*
     * Log Timer Expired event
     */
    if ( p->uwDebugFlags & CS_OBJECT_READ_TRACE ) {
        if (p->hiRead.sDynBuffer != NULL)  {
            vCsNLogHighres(p,'e') ;
        }
        else  {
            CS_LPRINTF( "!te %s T=%lu\n",
                sCsNShortName( p->sName),  p->ulTimerDuration ) ;
        }
    }
    _CLRF( p->hiRead.uwFlags, H_IOACTIVE ) ;
    vCsNIncCounter( p, &p->hiRead.ulBytes, 1 ) ;
    /*
     * call user-specified timer handler
     */
    _SETF( p->hiRead.uwFlags, H_INHANDLER ) ;
    rc = (*( p->hiRead.Handler ))(
        p->Object,
        CS_RETCODE_SUCCESS,
        p->hiRead.sBuffer,
        p->ulTimerDuration,
        p->pSB ) ;
    _CLRF( p->hiRead.uwFlags, H_INHANDLER ) ;
    vCsNLogObjectError( "Timer handler exception", p, rc ) ;
    if ( _ISSETF( p->hiRead.uwFlags, H_FREEREQ ) )  {
        rCsNFreeObject( p ) ;
    }       
    return( rc ) ;
}

PRIVATE RETCODE
rCsNInitializeNotTimer( 
    CS_OBJECT_INFO *p
) {
    RETCODE rc ;
    char sFileType[OBJ_TYPE_PREFIX_LEN] ;
    unsigned iLen ;
    char *s ;
    INT16 wIoType ;
    CHAR *sTargetName ;

    p->ulTimerDuration = 0 ;
    p->ulReOpenAttempts = 0 ;
    /*
     * Check if this is canonical MH input/output.  If this the case, then
     * there is no open call needed, just stash the required handles.
     */
    if ( bCsStrMatch( p->sName, "mh" ) )  {
        p->hiRead.fHandle = STDMHIN ;
        p->hiWrite.fHandle = STDMHOUT ;
        p->uwReqIoType = CSIO_MH ;
        p->uwIoType = CSIO_MH ;
        /*
         * Ignore what the user specified for the size of the read buffer and 
         * use the maximum message size.  This prevents the task from failing
         * if another task sends it a message too large for its MH read buffer.
         */
        p->hiRead.ulIoLength = MH_MAX_MSG_SIZE ;
        rc = rCsIoControl( p->hiRead.fHandle, 
            CSIOCTL_GET( CSIOCTL_EVENT_NUMBER ), 0, &p->hiRead.uwEvent ) ;
        if ( !CS_SUCCESS( rc ) ) {
            return( rc ) ;
        }
    }
    else  {
        /*
         * Find out the likely I/O type.
         *
         * If a configuration record has been specified for this object name
         * then use the I/O type specified in the configuration file.
         *
         * If no configuration record is found, see if an I/O type was specified
         * as part of the object name (type%name).  rCsTranslateFileName does this,
         * except that it does not support text%, which CSAPI provides.
         *
         * If all else fails, use the I/O type specified in the object table
         * or explicitly by calling csoOpen().
         */
        p->uwReqIoType = (UWORD) (p->uwOpenFlags & CSIO_IOTYPE_MASK) ;
        s = strchr(p->sName,'%') ;
        if (s != NULL)  {                       /* have type% prefix */
            iLen = s-p->sName;                  /* length of I/O type string */
            s++ ;                               /* point to destination name */
            if (iLen < sizeof sFileType)  {     /* I/O type is OK */
                strncpy(sFileType,p->sName,iLen) ;
                sFileType[iLen] = 0 ;           /* guarantee termination */
                if ((wIoType=wCsGetFileType(sFileType)) != -1)  {
                    p->uwReqIoType = (UWORD)wIoType ;
                }
                else if (bCsStrMatch(sFileType,"text"))  {
                    p->uwReqIoType = CSIO_FILE ;
                    p->OpenMode |= Text ;
                }
            }
            else  {
                rc = RETURN_CODE( CS_STATUS_ERROR, CS_IOERR_INVALID_FILETYPE ) ;
                vCsNLogObjectError( "Object type prefix too long", p, rc ) ;
                return( rc ) ;
            }
        }
        else  { /* No type% specified, use value specified by user */
            p->uwReqIoType = (UWORD) (OPEN_FLAGS_IOTYPE(p->uwOpenFlags)) ;
            s = p->sName ;
        }
        /*
         * use TranslateFileName to determine if there is a configuration
         * file IO statement for this filename.  if not, use the requiested
         * I/O type, otherwise use the configured one.
         */
        rc = rCsTranslateFileName( s, &sTargetName, &p->uwIoType ) ;
        if ( !CS_SUCCESS( rc ) )  {
            if (REASON(rc) != CS_CONFIG_DID_NOT_FIND_KEYWORD)  {
                return( rc ) ;
            }
            rc = CS_RETCODE_SUCCESS ;
            p->uwIoType = p->uwReqIoType ;
        }
        /*
         * If the requested or the likely final I/O type is CSIO_NET, then
         * open the channel asynchronously.
         */
        if ( p->uwIoType != CSIO_NET ) {
            /*
             * Initiate open processing on the write channel.
             */
            vCsTimeTToLocalTimeT( &p->tOpenStarted, time( NULL ) ) ;
            rc = rCsNIssueOpen( p ) ;
            if ( !CS_SUCCESS( rc ) )  {
                return( rc ) ;
            }
            /*
             * Open completed, determine final I/O type.
             */
            p->uwIoType = uwCsFileIoType( p->hiWrite.fHandle ) ;
            vCsNApplyConfigSettings(p) ;
        }
        else {
            /*
             * Network destinations are opened asynchronously by default.
             */
            p->uwOpenFlags |= CSIO_ASYOPEN ;
            _SETF( p->hiWrite.uwFlags, H_ASYOPEN ) ; 
            _SETF( p->hiRead.uwFlags,  H_ASYOPEN ) ; 
            rc = rCsNStartReopen( p ) ;   
            return( rc ) ;
        }
    }
    /*
     * See if an event flag has been allocated
     */
    rc = rCsNGetOpenCompletionEvent( p, &p->hiWrite.uwEvent ) ;
    if ( !CS_SUCCESS( rc ) ) {
        return( rc ) ;
    }
    if ( p->hiWrite.uwEvent != 0 )  {
        /*
         * An event flag was allocated by the open function which indicates
         * that the final I/O type is network.  Mark the channel as using 
         * asynchronous open protocol and currently not open, but with an
         * open request in progress on the write channel.
         */
        _SETF( p->hiWrite.uwFlags, H_ASYOPEN ) ; 
        _CLRF( p->hiWrite.uwFlags, H_CHANOPEN ) ; 
        _SETF( p->hiWrite.uwFlags, H_OPENING ) ;

        _SETF( p->hiRead.uwFlags,  H_ASYOPEN ) ; 
        _CLRF( p->hiRead.uwFlags,  H_CHANOPEN ) ;
        /*
         * Register asynchronous open completion handler 
         */
        vCsEventWaitRoutine( p->hiWrite.uwEvent, rCsNOpenHandler, p ) ;
    }
    else  {
        /*
         * Normal synchronous open.
         *
         * Mark write channel as already open, read channel still closed
         */
        _CLRF( p->hiWrite.uwFlags, H_ASYOPEN ) ; 
        _SETF( p->hiWrite.uwFlags, H_CHANOPEN ) ; 

        _CLRF( p->hiRead.uwFlags,  H_ASYOPEN ) ; 
        _CLRF( p->hiRead.uwFlags,  H_CHANOPEN ) ;
        /*
         * set write channel for blocking i/o (the default)
         */
        rc = rCsNSetBlocking( p, &p->hiWrite ) ;
        if ( !CS_SUCCESS( rc ) ) {
            return( rc ) ;
        }
    }
    /*
     * Get a read handle if we need one and if the channel is already open.
     *
     * Force MH% and FILE% channels to blocking I/O.
     */
    if ( p->uwIoType == CSIO_MH )  {                /* MH channel */
        _SETF( p->hiRead.uwFlags, H_CHANOPEN ) ;    /* MH read channel already open */
        if ( p->hiRead.fHandle == 0 )  {            /* not STDMHIN */
            _SETF( p->hiRead.uwFlags, H_BLOCKING ) ;/* so that no buffer will be allocated */
            rc = rCsIoControl( p->hiWrite.fHandle,
                CSIOCTL_GET( CSIOCTL_DEST ),
                0, &p->DestId ) ;
            vCsNLogObjectError( "rCsIoControl() error getting MH DestId", p, rc ) ;
        }
        else {
            _CLRF( p->hiRead.uwFlags, H_BLOCKING ) ;/* MH read channel always non-blocking */
            /*
             * 2006/06/11 S. Freyder
             *
             * reset the I/O type in case it was redirected - probably to a
             * UDP socket if so.
             */
            p->uwIoType = uwCsFileIoType(p->hiRead.fHandle) ;
            if (p->uwIoType == CSIO_FILE)  {        /* redirected to a file */
                _SETF(p->hiRead.uwFlags,H_BLOCKING) ;  /* use blocking - no read handler will be set */
            }
        }
    }
    else if (p->uwIoType == CSIO_FILE)  {
        _SETF( p->hiRead.uwFlags, H_BLOCKING ) ;
        _SETF( p->hiRead.uwFlags, H_CHANOPEN ) ;
        p->hiRead.fHandle = p->hiWrite.fHandle ;
    }
    else if ( p->hiRead.Handler == NULL )  {        /* no read handler */
        _SETF( p->hiRead.uwFlags, H_BLOCKING ) ;    /* always blocking */
    }
    if ( CS_SUCCESS( rc ) ) {
        if ( _ISCLRF( p->hiRead.uwFlags, H_BLOCKING ) )  {
            if ( _ISSETF( p->hiWrite.uwFlags, H_CHANOPEN ) )  {
                rc = rCsSetReadHandler( p->Object, p->hiRead.ulIoLength,
                    p->hiRead.Handler ) ;
            }
        }
    }
    return( rc ) ;
}

PRIVATE RETCODE
rCsNObjInit(
    CS_OBJECT_INFO *p
){
    RETCODE rc ;

    _SETF(p->hiWrite.uwFlags,H_BLOCKING) ;
    if (bCsStrNMatch(p->sName,"timer%",6))  {
        p->bTimer = TRUE ;
        p->ulTimerDuration = p->hiRead.ulIoLength ; /* Default timer duration */
        _CLRF(p->hiRead.uwFlags,H_BLOCKING) ;
        rc = rCsNGetEventNumber(&p->hiRead.uwEvent) ;
        if (CS_SUCCESS(rc))  {
#if defined(ARCS_TIMER_FORKSEL)
            /*
             * slight hack for FORKSEL - create the timer process right away instead
             * of waiting for the first time we set the timer.  check the codepath
             * in csunixio - this is a no-op - it creates the process but does not
             * send it a timer message (although it does set the event so we clear it
             * right here upon return).
             */
            CS_HIGHRES_TIME_T NullTime = {0,0} ;
            rCsSetHighResTimer( p->hiRead.uwEvent,&NullTime,
                p->hiRead.uwEvent,0) ;
            rCsClearEvent(p->hiRead.uwEvent) ;
#endif
            vCsEventWaitRoutine(p->hiRead.uwEvent,rTimerExpired,p) ;
        }
    }
    else  {
        p->bTimer = FALSE ;
        rc = rCsNInitializeNotTimer(p) ;
    }
    return(rc) ;
}

CS_API RETCODE
rCsSetWriteHandler(
    CSOBJECT        Object,
    P_EVENT_HANDLER pHandler
){
    OBJ_API(rc,p,Object,CSN_RC_INVOBJ) ;

    if ( !p->bTimer )  {
        p->hiWrite.Handler = pHandler ;
        if ( _ISSETF( p->hiWrite.uwFlags, H_CHANOPEN ) )  {
            rc = rCsNSetNonBlocking( p, &p->hiWrite, rCsNWriteHandler ) ;
        }
        else {  /* Write channel will be set non-blocking when open completes */
            _CLRF( p->hiWrite.uwFlags, H_BLOCKING ) ;
            rc = CS_RETCODE_SUCCESS ;
        }
    }
    return(rc) ;
}

CS_API RETCODE
rCsSetOpenHandler(
    CSOBJECT        Object,
    P_EVENT_HANDLER pHandler
){
    OBJ_API(rc,p,Object,CSN_RC_INVOBJ) ;

    if ( !p->bTimer )  {
        p->OpenHandler = pHandler ;
        rc = CS_RETCODE_SUCCESS ;
    }
    return( rc ) ;
}

CS_API RETCODE
rCsSetUserDebugHandler(
    CSOBJECT        Object,
    P_EVENT_HANDLER pHandler
){
    OBJ_API(rc,p,Object,CSN_RC_INVOBJ) ;

    p->UserDebugHandler = pHandler ;
    p->pDebugInfo = pvCsAllocateOrDie(sizeof *(p->pDebugInfo)) ;
    rc = CS_RETCODE_SUCCESS ;

    return( rc ) ;
}

CS_API RETCODE
rCsSetAuxSB(
    CSOBJECT Object,
    void *pvAuxSB
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    p->pvAuxSB = pvAuxSB ;
    return(rc) ;
}
    
CS_API void *
pvCsGetAuxSB(
    CSOBJECT Object
){
    CS_OBJECT_INFO *p = pCsNFindObject(Object) ;

    if (p == NULL)  {
        return(NULL) ;
    }
    return(p->pvAuxSB) ;
}
    
PRIVATE RETCODE
rParseTimerInterval(
    CHAR            *sToken,
    ULONGWORD       *pulTimerInterval
)  {
    RETCODE         rc = CS_RETCODE_SUCCESS ;
    CHAR            c = *sToken ;

    if ( bCsStrMatch( "disabled", sToken ) )  {
        *pulTimerInterval = CS_OBJECT_TIMER_DISABLED ;
    }
    else if ( ( c >= '0' ) && ( c <= '9' ) )  {
        *pulTimerInterval = (ULONGWORD) atol( sToken ) ;
    }
    else  {
        CS_LPRINTF( "Invalid timer value \"%s\".  Must be a number or \"disabled\".\n",
            sToken ) ;
        rc = RETURN_CODE( CS_STATUS_ERROR, CS_REASON_BAD_CONFIG_FORMAT ) ;
    }
    return( rc ) ;
}

PRIVATE RETCODE
rCsNConfigureTimers(
    void
) {
    RETCODE         rc ;
    PARSED_STRING   Str ;
    PARSED_STRING   *pStr = &Str ;
    CS_OBJECT_INFO  *p ;
    int             i ;
    CSAPI_SB        *pAPISB = (CSAPI_SB*)pCsCvt->pCsApi ;

    if ( !CS_SUCCESS( rc = rCsConfigOpen() ) )  {
        vCsNLogRetCode( "Error opening configuration file", rc ) ;       
        return( rc ) ;
    }
    while (CS_SUCCESS(rCsConfigReadParsed(pStr,vCsExtendedStringParse)))  {
        /*
         * any keywords which contain "." are added to the ConfigSettings
         * string list.
         */
        if (strchr(pStr->sToken[0],'.') != NULL)  {
            if (pStr->sToken[0][0] == '+')  {   /* appending */
                vCsAppendStrEquiv(&pAPISB->ConfigSettings,&pStr->sToken[0][1],
                    (pStr->wNumTokens > 1 ? pStr->sToken[1] : "")) ;
            }
            else  {
                vCsReplaceStrEquiv(&pAPISB->ConfigSettings,pStr->sToken[0],
                    (pStr->wNumTokens > 1 ? pStr->sToken[1] : "")) ;
            }
            continue ;
        }
        FOR_EACH_OBJECT( i, p )  {
            if ( p->bTimer && bCsStrMatch(sCsNShortName(p->sName),
                pStr->sToken[0]))  {
                if ( pStr->wNumTokens < 2 )  {
                    CS_LPRINTF( "Insufficient tokens: %s.\n", pStr->sToken[0] ) ;
                    rc = RETURN_CODE( CS_STATUS_FATAL,CS_REASON_BAD_CONFIG_FORMAT ) ;
                    vCsNLogRetCode( "Timer configuration error", rc ) ;
                    return( rc ) ;
                }
                rc = rParseTimerInterval( pStr->sToken[1], &p->hiRead.ulIoLength ) ;
                p->ulTimerDuration = p->hiRead.ulIoLength ; /* Set current timer duration */
                if ( !CS_SUCCESS( rc ) )  {
                    return( rc ) ;
                }
                break ;
            }
        } END_FOR_EACH_OBJECT
    }
    vCsConfigClose() ;
    return( rc ) ;
}
 
CS_API RETCODE
rCsInitialize__(
    CS_STATIC_OBJECT_TABLE_ENTRY *pTable,
    CS_CONFIG_KEYWORD_INFO *pKeyInfo,
    ULONGWORD ulSBSize,
    void    **ppSB
){
    RETCODE rc ;
    CS_OBJECT_INFO *p ;
    CS_STATIC_OBJECT_TABLE_ENTRY *pSObj ;
    CSOBJECT *pSbObject ;
    void    *pSB = *ppSB ;
    static BOOLEAN bInitDone = FALSE ;
    CSAPI_SB        *pCsApiSB = NULL ;

    if ( ( !bInitDone ) || ( pSB == NULL ) )  {
        pSB = pvCsAllocateOrDie(ulSBSize) ;
        *ppSB = pSB ;                       /* communicate SB to caller */
    }
    if (!bInitDone)  {
        if (pCsCvt == NULL)  {              /* rCsInit() not yet called */
            rc = rCsInit() ;
            if (!CS_SUCCESS(rc))  {
                fprintf( stderr, "rCsInit() error, status %s, reason %s.\n",
                   sCsStatus( rc ), sCsReason( rc ) ) ;
                return( rc ) ;
            }
        }
        rc = rCsEventInit() ;
        if (!CS_SUCCESS(rc))  {
            vCsNLogRetCode( "rCsEventInit failed", rc ) ;
            return(rc) ;
        }
        pCsApiSB = pvCsAllocateOrDie( sizeof *pCsApiSB ) ;
        pCsCvt->pCsApi = pCsApiSB ;
/*
 * check with Monacom on this.
 */
#define SB_ONCEONLY 0

#if SB_ONCEONLY
        pCsApiSB->pUserSB = pSB ;
#endif
        pCsApiSB->iCsNumObjects = 0 ;
        pCsApiSB->ppCsObjectTable = NULL ;
        pCsApiSB->bCsNDoStartIo = FALSE ;
        pCsApiSB->pvDebugReply = NULL ;
        pCsApiSB->uwCurrentEvent = CS_MIN_EVENT_NUMBER ;
        pCsApiSB->pCurrentEvent = pCsCvt->pEventBindings ;
        pAllocateObject("__object zero__") ;
        bInitDone = TRUE ;
    }

#if !SB_ONCEONLY
    ((CSAPI_SB *)pCsCvt->pCsApi)->pUserSB = pSB ;
#endif

    if ( pKeyInfo != NULL )  {
        rc = rCsConfigureTask( pSB, CF, pKeyInfo ) ;
        if ( !CS_SUCCESS( rc ) )  {
            if ( CS_WARNING( rc ) )  {
                vCsNLogRetCode( "Application configuration completed with warnings.", rc ) ;
            }
            else  {
                vCsNLogRetCode( "rCsInitialize aborting due to configuration errors.", rc ) ;
                return( rc ) ;
            }
        }
    }
    rc = CS_RETCODE_SUCCESS ;
    p = NULL ;
    for (pSObj=pTable ; pSObj->sName != NULL ||
        _ISSETF(pSObj->ulIoLength,CSOBJ_FUNC) ; pSObj++)  {
        /*
         * check for special functions which manipulate the attributes of
         * the last-opened file.
         */
        if (_ISSETF(pSObj->ulIoLength,CSOBJ_FUNC))  {
            switch (pSObj->ulIoLength)  {
                case CSOBJ_F_TERMS:  {
                    rCsSetTerminators(p->Object,pSObj->sName) ;
                    break ;
                }
                case CSOBJ_F_NBWRITE:  {
                    rc = rCsSetWriteHandler(p->Object,pSObj->Handler) ;
                    break ;
                }
                case CSOBJ_F_PURGEINPUT:  {
                    rc = rCsPurgeInput(p->Object) ;
                    break ;
                }
                case CSOBJ_F_IMMEDIATE:  {
                    rc = rCsSetImmediate(p->Object,TRUE) ;
                    break ;
                }
                case CSOBJ_F_AUXSB:  {
                    rc = rCsSetAuxSB(p->Object,(((char *)pSB)+
                        pSObj->stSBOffset)) ;
                    break ;
                }
                case CSOBJ_F_OPENHANDLER:  {
                    rc = rCsSetOpenHandler( p->Object, pSObj->Handler ) ;
                    break ;
                }
                case CSOBJ_F_USERDEBUGHANDLER:  {
                    rc = rCsSetUserDebugHandler( p->Object, pSObj->Handler ) ;
                    break ;
                }
                case CSOBJ_F_OPENFLAGS:  {
                    p->uwOpenFlags |= (UWORD) pSObj->stSBOffset ;
                    break ;
                }
                default:  {
                    CS_LPRINTF("Invalid function code %08lX\n",
                        pSObj->ulIoLength) ;
                    break ;
                }
            }
            continue ;
        }
        /*
         * Propagate static object table information into the new object information.
         */
        p = pAllocateObject(pSObj->sName) ;
        p->hiRead.Handler = pSObj->Handler ;
        p->hiRead.ulIoLength = pSObj->ulIoLength ;
        p->OpenMode = ReadWrite ;
        p->pSB = pSB ;
        rc = rCsNObjInit(p) ;
        if (CS_SUCCESS(rc))  {
            pSbObject = (void *)(((char *)pSB)+pSObj->stSBOffset) ;
            *pSbObject = p->Object ;
        }
    }
    if ( !CS_SUCCESS( rc ) )  {
        vCsNLogRetCode( "Error processing object table", rc ) ;
        return( rc ) ;
    }
    rc = rCsNConfigureTimers() ;
    /*
     * apply config settings to all objects.
     */
     {
        int i ;
        FOR_EACH_OBJECT(i,p)  {
            if (p->Object.iIndex > 0)  {
                vCsNConfigDebugFlags(p) ;
            }
        } END_FOR_EACH_OBJECT
    }

    return( rc ) ;
}

CS_API CSOBJECT
csoOpen(
    char            *sName,
    OPEN_MODE       Mode,
    UWORD           uwFlags,
    RETCODE         *pRc
){
    RETCODE         rc ;
    CSOBJECT        Object = { CS_INVALID_OBJECT } ;
    CS_OBJECT_INFO  *p ;
    CSAPI_SB        *pCsApiSB = pCsCvt->pCsApi ;
        
    p = pAllocateObject( sName ) ;
    p->OpenMode = Mode ;
    p->uwOpenFlags = uwFlags ;
    p->pSB = pCsApiSB->pUserSB ;
    /*
     * assume reads are blocking.  writes are always assumed to be blocking
     * (set by ObjInit()) unless changed to non-blocking later.
     */
    _SETF( p->hiRead.uwFlags,H_BLOCKING ) ;
    rc = rCsNObjInit( p ) ;
    if ( CS_SUCCESS( rc ) )  {
        Object = p->Object ;
    }
    else  {
        rCsNFreeObject( p ) ;
    }
    if ( pRc != NULL )  { /* Return completion status to caller */
        *pRc = rc ; 
    }
    return( Object ) ;
}

CS_API RETCODE
rCsCloseObject__(
    CSOBJECT        *pObject
){
    CS_OBJECT_INFO  *p = pCsNFindObject(*pObject) ;
    CSOBJECT        csoInvalidObject = { CS_INVALID_OBJECT } ;

    *pObject = csoInvalidObject ; /* invalidate user''s object reference */
    if (p != NULL)  {
        return(rCsNFreeObject(p)) ;
    }
    return( CSN_RC_INVOBJ ) ;
}

CS_API RETCODE
rCsSetImmediate(
    CSOBJECT        Object,
    BOOLEAN         bImmediate
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    if ( _ISSETF( p->hiRead.uwFlags, H_CHANOPEN ) )  {
        rc = rCsNSetImmediate( p, bImmediate ) ;
    }
    if ( bImmediate )  {
        _SETF( p->hiRead.uwFlags, H_IMMEDIATE ) ;
    }
    else  {
        _CLRF( p->hiRead.uwFlags, H_IMMEDIATE ) ;
    }
    return( rc ) ;
}

CS_API RETCODE
rCsSetMsgFlowControl(
    CSOBJECT Object,
    BOOLEAN bFlow
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    rc = rCsIoControl(p->hiWrite.fHandle,CSIOCTL_SET(CSIOCTL_FLOW_CONTROL),
        bFlow,NULL) ;
    vCsNLogObjectError( "rCsIoControl() error setting flow control mode", p, rc ) ;
    return(rc) ;
}

CS_API RETCODE
rCsSetMsgPriority(
    CSOBJECT Object,
    LONGWORD Priority
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    rc = rCsIoControl(p->hiWrite.fHandle,CSIOCTL_SET(CSIOCTL_PRIORITY),
        (long)Priority,NULL) ;
    vCsNLogObjectError( "rCsIoControl() error setting priority", p, rc ) ;
    return(rc) ;
}

CS_API RETCODE
rCsSetMsgGuaranteed(
    CSOBJECT Object,
    BOOLEAN bGuaranteed
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    rc = rCsIoControl(p->hiWrite.fHandle,CSIOCTL_SET(CSIOCTL_GUARANTEED),
        (long)bGuaranteed,NULL) ;
    return(rc) ;
}

CS_API RETCODE
rCsPurgeInput(
    CSOBJECT Object
){
    CHAR    cFlushBuffer[2] ;
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    if ( _ISCLRF( p->hiRead.uwFlags, H_CHANOPEN ) )  {
        return( CS_RETCODE_SUCCESS ) ;
    }
    if (_ISSETF(p->hiRead.uwFlags,H_IOACTIVE))  {
        return(CS_RETCODE_SUCCESS) ;
    }
    if (p->uwIoType == CSIO_DEVICE ||
        p->uwIoType == CSIO_NET)  {
        for (;;)  {
            rc = rCsNIssueRead( p, cFlushBuffer, 1, NULL ) ;
            if ( !CS_SUCCESS( rc ) )  {
                return( rc ) ;
            }
            if (REASON(rc=rCsClearEvent(p->hiRead.uwEvent)) ==
                CS_REASON_EVENT_WAS_CLEAR)  {
                rc = rCsIoControl( p->hiRead.fHandle,
                    CSIOCTL_SET( CSIOCTL_CANCEL ), 0, 0 ) ;
                if ( !CS_SUCCESS( rc ) ) {
                    vCsNLogObjectError( "rCsIoControl() error canceling read", p, rc ) ;
                    return( rc ) ;
                }
                break ;
            }
            else if (REASON(rc) != CS_REASON_EVENT_WAS_SET)  {
                return(rc) ;
            }
        }
    }
    return(CS_RETCODE_SUCCESS) ;
}

CS_API RETCODE
rCsSetFilePosition(
    CSOBJECT        Object,
    ULONGWORD       ulOffset,
    LONGWORD        lOrigin
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    rc = rCsIoControl( p->hiWrite.fHandle, CSIOCTL_SEEK,
        ulOffset, (void *) lOrigin ) ; /* assumes 1:1 mapping with C runtime library */
    vCsNLogObjectError( "rCsIoControl() error setting file position", p , rc ) ;
    return( rc ) ;
}

CS_API RETCODE
rCsGetFilePosition(
    CSOBJECT        Object,
    ULONGWORD       *pulOffset
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    rc = rCsIoControl( p->hiWrite.fHandle, CSIOCTL_GET( CSIOCTL_POSITION ),
        0, (void *) pulOffset ) ;
    vCsNLogObjectError( "rCsIoControl() error getting file position", p , rc ) ;
    return( rc ) ;
}

CS_API char *
sCsObjectName(
    CSOBJECT        Object
){
    CS_OBJECT_INFO  *p = pCsNFindObject(Object) ;

    if (p != NULL)  {
        return(p->sName) ;
    }
    return("__invalid_object__") ;
}

PRIVATE RETCODE
rCsNDoEvent(
    void
){
    RETCODE     rc ;
    CSAPI_SB    *pCsApiSB = pCsCvt->pCsApi ;

    rc = rCsWaitEventsMaskP( pCsCvt->EventWaitMask ) ;
    if (!CS_SUCCESS(rc))  {
        return( rc ) ;
    }
    for ( ;; ) {    /* Loop until a set event flag is found */
        pCsApiSB->uwCurrentEvent++ ;
        pCsApiSB->pCurrentEvent++ ;
        if ( pCsApiSB->uwCurrentEvent > CS_MAX_EVENT_NUMBER ) {
            pCsApiSB->uwCurrentEvent = CS_MIN_EVENT_NUMBER ;
            pCsApiSB->pCurrentEvent = pCsCvt->pEventBindings ;
            break ;
        }
        if (__CS_EVENT_ISSET(pCsCvt->EventWaitMask, pCsApiSB->uwCurrentEvent) &&
            (pCsApiSB->pCurrentEvent->rRoutine != NULL))  {
            rc = rCsClearEvent( pCsApiSB->uwCurrentEvent ) ;
            if (REASON(rc) == CS_REASON_EVENT_WAS_SET)  {
                rc = (*(pCsApiSB->pCurrentEvent->rRoutine))(
                    pCsApiSB->pCurrentEvent->pvParam) ;
                break ;
            }
        }
    }
    return( rc ) ;
}

CS_API RETCODE
rCsDoEvent(
    void
){
    RETCODE rc ;

    rc = rCsNStartIoAll() ;
    if (CS_SUCCESS(rc))  {
        rc = rCsNDoEvent() ;
    }
    return(rc) ;
}

CS_API RETCODE
rCsDoEvents(
    void
){
    RETCODE rc = CS_RETCODE_SUCCESS ;
    while ( CS_SUCCESS( rc ) )  {
        rc = rCsNStartIoAll() ;
        if (CS_SUCCESS(rc))  {
            rc = rCsNDoEvent() ;
        }
    }
    return( rc ) ;
}

CS_API RETCODE
rCsSetTerminators(
    CSOBJECT        Object,
    char            *sTerms
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    rc = rCsSetTermTableL( Object, sTerms, strlen( sTerms ) ) ;
    if ( CS_SUCCESS( rc ) )  {
        /*
         * If the channel is already open then the terminator
         * table can take effect immediately.  Otherwise the
         * terminator table will be set when the channel opens.
         */
        if ( _ISSETF( p->hiRead.uwFlags, H_CHANOPEN ) )  {
            rc = rCsNApplyTerminatorTable( p ) ;
        }
    }
    return( rc ) ;
}

CS_API RETCODE
rCsFlush(
    CSOBJECT        Object,
    ULONGWORD       ulFlags
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    if ( _ISSETF( ulFlags, CS_FLUSH_CACHE ) ) {
        rc = rCsIoControl( p->hiWrite.fHandle, CSIOCTL_FLUSH, 0, NULL ) ;
        vCsNLogObjectError( "rCsIoControl( CS_FLUSH_CACHE ) error", p, rc ) ;
    }
    if ( !CS_SUCCESS( rc ) ) {
        return( rc ) ;
    }
    if ( _ISSETF( ulFlags, CS_FLUSH_COMMIT ) ) {
        rc = rCsIoControl( p->hiWrite.fHandle, CSIOCTL_COMMIT_FILE, 0, NULL ) ;
        vCsNLogObjectError( "rCsIoControl( CS_FLUSH_COMMIT ) error", p, rc ) ;
    }
    return( rc ) ;
}

CS_API RETCODE
rCsSetBaudRate(
    CSOBJECT Object,
    ULONGWORD ulBaudRate
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    rc = rCsSetBaud(p->hiWrite.fHandle, ulBaudRate);
    return(rc) ;
}

/*
 * This function, used by CSAPI, has not been officially exposed by CS.
 */
RETCODE rCsSetDeviceCommAttrs(
    CS_FILE fDevice,
    CSDEV_COMM_ATTRS *pAttrs
) ;

CS_API RETCODE
rCsSetDeviceCommAttributes(
    CSOBJECT Object,
    CSDEV_COMM_ATTRS *pAttrs
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    rc = rCsSetDeviceCommAttrs(p->hiWrite.fHandle,pAttrs) ;
    return(rc) ;
}

CS_API RETCODE
rCsNDebugPrintF(
    CSOBJECT Object,
    char *fmt,
    ...
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;
    
#if defined(_CSAPI_BETA)
    {
    CSAPI_DEBUG_INFO *pDebug = p->pDebugInfo ;

    if (pDebug != NULL && pDebug->iIndex < pDebug->iSize)  {
        va_list ap ;
    
        va_start(ap,fmt) ;

        pDebug->iIndex += __cs_snprintf(
            pDebug->sBuffer,pDebug->iSize-pDebug->iIndex,fmt,ap) ;

    }
    }
#else
    
    // unused parameter
    (void)fmt;
    
#endif

    return(rc) ;
}

CS_API RETCODE
rCsGetObjectPointer(
    CSOBJECT    Object,
    void        **ppvObject
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    *ppvObject = p ;

    return(rc) ;
}

CS_API RETCODE
rCsGetObjectHandle(
    CSOBJECT    Object,
    CS_FILE     *pCsFile,
    int         iReadWrite
){
    OBJ_API(rc,p,Object,CS_RETCODE_SUCCESS) ;

    switch (iReadWrite)  {
        case Read:  {
            *pCsFile = p->hiRead.fHandle ;
            break ;
        }
        case Write:  {
            *pCsFile = p->hiWrite.fHandle ;
            break ;
        }
        default:  {
            rc = RETURN_CODE(CS_STATUS_ERROR,CS_REASON_UNSPECIFIED) ;
            break ;
        }
    }
    return(rc) ;
}

