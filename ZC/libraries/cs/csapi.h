#if !defined(_CSAPI_H_DEFINED)
#define _CSAPI_H_DEFINED

#include "cs.h"
#include "cslowio.h"
#include "cscfgpar.h"

#undef  PRIVATE
#define PRIVATE static

struct __csobject {
    int             iIndex ;
} ;
typedef struct __csobject CSOBJECT ;

typedef ULONGWORD CSAPI_IOLEN_T ;

typedef RETCODE (*P_EVENT_HANDLER)(
    CSOBJECT        Object,
    RETCODE         rStatus,
    char            *sBuffer,
    CSAPI_IOLEN_T   ulLength,
    void            *pvSB
) ;

typedef struct  {
    size_t          stSBOffset ;
    char            *sName ;
    ULONGWORD       ulIoLength ;
    P_EVENT_HANDLER Handler ;
} CS_STATIC_OBJECT_TABLE_ENTRY ;

typedef enum  {
    EVT_CSAPI_READ=1,
    EVT_CSAPI_READ_DONE,
    EVT_CSAPI_WRITE,
    EVT_CSAPI_WRITE_DONE,
    EVT_N_TYPES
} CSAPI_EVT_T ;

typedef struct  {
    CSAPI_EVT_T Type ;
    P_EVENT_HANDLER pHandler ;      /* -> event handler */
    void *pvObject ;                /* -> CS_OBJECT_INFO */
    RETCODE *prStatus ;             /* -> I/O status */
    char *sBuffer ;                 /* -> I/O buffer */
    ULONGWORD   *pulLength ;        /* -> length */
    void *pvSB ;                    /* -> associated SB */
    RETCODE rcUser ;                /* retcode from user handler */
    BOOLEAN bCallUser ;             /* TRUE if user should be called */
} CSAPI_IO_INFO ;

typedef    BOOLEAN (*P_HOOK_HANDLER)(void *pvParam,CSAPI_IO_INFO *pInfo) ;

typedef struct __csapi_hook {
    struct __csapi_hook *pNext ;    /* -> next in list */
    P_HOOK_HANDLER bHandler ;       /* hook handler */
    void    *pvParam ;              /* passed to FreeOrNot when hook is freed */
    UWORD   uwPriority ;            /* priority - controls order in list */
    BOOLEAN bActive ;
} CSAPI_HOOK ;

#define CSAPI_CALL_USER_HANDLER(_pio)                       \
    (_pio)->rcUser = (((_pio)->bCallUser ? (*((_pio)->pHandler))(    \
        ((CS_OBJECT_INFO *)((_pio)->pvObject))->Object,     \
        *((_pio)->prStatus),                                    \
        (_pio)->sBuffer,                                    \
        *((_pio)->pulLength),                                   \
        (_pio)->pvSB                                        \
        )                                                   \
        : (_pio)->rcUser))

#define _CSOFS_(t,m) \
    (((char *)&((((t *)0)->m)))-((char *)(((t *)0))))

#define CS_OBJ(t,mem,na,len,h) { \
    _CSOFS_(t,mem),na,len,h }

#define CSOBJ_FUNC                  0x10000000
#define CSOBJ_FUNCLEN               0x0fffffff
#define CSOBJ_F_TERMS               0x10000001
#define CSOBJ_F_NBWRITE             0x10000002
#define CSOBJ_F_AUXSB               0x10000003
#define CSOBJ_F_PURGEINPUT          0x10000004
#define CSOBJ_F_IMMEDIATE           0x10000005
#define CSOBJ_F_REOPENDELAY         0x10000006
#define CSOBJ_F_OPENHANDLER         0x10000007
#define CSOBJ_F_OPENFLAGS           0x10000008
#define CSOBJ_F_USERDEBUGHANDLER    0x10000009

#define CS_OBJ_TERMS(termstr)       { 0,termstr,CSOBJ_F_TERMS,    NULL }
#define CS_OBJ_NBWRITE(h)           { 0,NULL,   CSOBJ_F_NBWRITE,  h }
#define CS_OBJ_AUXSB(t,m)           { _CSOFS_(t,m),NULL,CSOBJ_F_AUXSB,NULL }
#define CS_OBJ_PURGEINPUT           { 0,NULL,CSOBJ_F_PURGEINPUT,  NULL }
#define CS_OBJ_IMMEDIATE            { 0,NULL,CSOBJ_F_IMMEDIATE,  NULL }
#define CS_OBJ_OPENHANDLER(h)       { 0,NULL,CSOBJ_F_OPENHANDLER, h }
#define CS_OBJ_USER_DEBUG_HANDLER(h)  { 0,NULL,CSOBJ_F_USERDEBUGHANDLER, h }
#define CS_OBJ_REOPEN_DELAY(d)      { 0,NULL,CSOBJ_F_REOPENDELAY, ((P_EVENT_HANDLER)(d)) }
#define CS_OBJ_OPENFLAGS(flags)     { (size_t)(flags),NULL,CSOBJ_F_OPENFLAGS,NULL }

#define CS_INVALID_OBJECT           (-1)
#define CS_OBJECT_TABLE_EOT         CS_INVALID_OBJECT
#define CS_OBJECT_TABLE_TERMINATOR  { 0,NULL,0,NULL }
#define CS_OBJECT_CURRENT_TIMEOUT   (0xffffffff)  /* use current timeout */
#define CS_OBJECT_CANCEL_TIMER      (0xfffffffe)  /* cancel timer */
#define CS_OBJECT_CONTINUE_READ     (0xfffffffd)
#define CS_OBJECT_DEFAULT_TIMEOUT   (0xfffffffc)  /* use timeout from table or config */
#define CS_OBJECT_TIMER_DISABLED    (0xfffffffb)
#define CS_OBJECT_CONFIGURED_TIMEOUT (0xfffffffa)
#define CS_OBJECT_LAST_TIMEOUT      (0xfffffff9)
#if defined(__CSAPI__INTERNAL)
#define _CS_OBJLEN_ISFUNC(x)  ((x)>=(0xfffffff0))
#endif

/*
 * returning this RETCODE from a read handler tells the framework to skip
 * issuing another read on the associated channel.
 */
#define CS_OBJECT_SUSPEND_READ      RETURN_CODE(CS_STATUS_SUCCESS,1)

#define CS_OBJECT_TABLE_BEGIN(x)    CS_STATIC_OBJECT_TABLE_ENTRY x[] = {
#define CS_OBJ_BEGIN(x)             CS_OBJECT_TABLE_BEGIN(x)
#define CS_OBJECT_TABLE_END         CS_OBJECT_TABLE_TERMINATOR } ;
#define CS_OBJ_END                  CS_OBJECT_TABLE_END

#define CS_OBJECT_HANDLE_UNUSED     (-1)

#define CS_FILEPOS_CUR              SEEK_CUR
#define CS_FILEPOS_END              SEEK_END
#define CS_FILEPOS_SET              SEEK_SET

#define CS_FLUSH_CACHE              0x00000001
#define CS_FLUSH_COMMIT             0x00000002


#define rCsInitialize(a,b,c) rCsInitialize__(a,b,sizeof **(c),(void **)c)

RETCODE rCsInitialize__(
    CS_STATIC_OBJECT_TABLE_ENTRY *pTable,
    CS_CONFIG_KEYWORD_INFO *pKeyInfo,
    ULONGWORD       ulSBSize,
    void            **ppSB
) ;

RETCODE rCsWrite(
    CSOBJECT        Object,
    void            *pvBuffer,
    ULONGWORD       ulIoLength
) ;

RETCODE rCsRead(
    CSOBJECT        Object,
    void            *pvBuffer,
    ULONGWORD       ulLength,
    ULONGWORD       *ulResultLen
) ;

CSOBJECT csoOpen(
    char            *sName,
    OPEN_MODE       Mode,
    UWORD           uwFlags,
    RETCODE         *pRc
) ;

RETCODE rCsGetFilePosition(
    CSOBJECT        Object,
    ULONGWORD       *pulOffset
) ;

RETCODE rCsSetFilePosition(
    CSOBJECT        Object,
    ULONGWORD       ulOffset,
    LONGWORD        lOrigin
) ;

RETCODE rCsSetReadHandler(
    CSOBJECT        Object,
    ULONGWORD       ulIoLength,
    P_EVENT_HANDLER pHandler
) ;

RETCODE rCsSetWriteHandler(
    CSOBJECT        Object,
    P_EVENT_HANDLER pHandler
) ;

RETCODE rCsSetOpenHandler(
    CSOBJECT        Object,
    P_EVENT_HANDLER pHandler
) ;

RETCODE rCsSetUserDebugHandler(
    CSOBJECT        Object,
    P_EVENT_HANDLER pHandler
) ;

RETCODE rCsSetTerminators(
    CSOBJECT        Object,
    char            *sTerms
) ;

RETCODE rCsSetAuxSB(
    CSOBJECT        Object,
    void            *pvAuxSB
) ;
    
void *pvCsGetAuxSB(
    CSOBJECT        Object
) ;

char *sCsObjectName(
    CSOBJECT        Object
) ;

/*
 * Support old function name which did not quite meet naming conventions
 */
#define sObjectName sCsObjectName

RETCODE rCsCloseObject__(
    CSOBJECT        *pObject
) ;

RETCODE rCsPurgeInput(
    CSOBJECT        Object
) ;

RETCODE rCsSetImmediate(
    CSOBJECT        Object,
    BOOLEAN         bImmediate
) ;

RETCODE rCsSetMsgFlowControl(
    CSOBJECT        Object,
    BOOLEAN         bImmediate
) ;

RETCODE rCsSetMsgPriority(
    CSOBJECT        Object,
    LONGWORD        Priority
) ;

RETCODE rCsSetMsgGuaranteed(
    CSOBJECT        Object,
    BOOLEAN         bGuaranteed
) ;

RETCODE rCsFlush(
    CSOBJECT        Object,
    ULONGWORD       ulFlags
) ;

RETCODE rCsSetBaudRate(
    CSOBJECT        Object,
    ULONGWORD       ulBaudRate
) ;

RETCODE rCsSetDeviceCommAttributes(
    CSOBJECT        Object,
    CSDEV_COMM_ATTRS *pAttrs
) ;

#define rCsClose(Object) (rCsCloseObject__(&(Object)))

RETCODE rCsDoEvents(
    void
) ;

RETCODE rCsDoEvent(
    void
) ;

/*
 * CSAPI compliant applications must not make any direct calls to
 * rCsEventWaitAndDispatch.  Undefining the symbolic definition
 * for the actual function guarantees that it will not be called.
 */
#define rCsEventWaitAndDispatch rCsDoEvents

#define bValidObject(o)  ((o).iIndex > 0)

#define CS_DPRINTF rCsNDebugPrintF

RETCODE
rCsNDebugPrintF(CSOBJECT,char *fmt,...) ;

RETCODE
rCsAddApiHook(
    CSOBJECT    Object,
    UWORD   uwHookEvent,
    P_HOOK_HANDLER Handler,
    void *pvParam,                  /* allocated with AllocateOrDie or NULL */
    UWORD uwPriority
) ;

RETCODE
rCsGetObjectPointer(
    CSOBJECT    Object,
    void        **ppvObject
) ;

RETCODE
rCsGetObjectHandle(
    CSOBJECT    Object,
    CS_FILE     *pCsFile,
    int         iReadWrite
) ;


void *
pvCsSetSB(
    void *pvSB
) ;

void
vCsStartIoAll(
    void
) ;

#endif
