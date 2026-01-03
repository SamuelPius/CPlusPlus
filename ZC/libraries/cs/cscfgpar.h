/* CSCFGPAR.H - Config parsing definitions */

#ifdef INTERNAL_DOCUMENTATION
*****************************************************************************
*
* before making ANY modifications to the content of this file, contact:
*
*       Steve Freyder       steve@freyder.net   858.459.1607    or:
*       Mike Monaco         michael.monaco@transcore.com
*
* for approval/discussion.
*
*****************************************************************************
#endif

#include "csstreqv.h"
 
struct _cs_cfgpar_key  {
    char *sName ;                       /* keyword name */
    size_t stOffset ;                   /* offset from XXSB */
    int stSize ;                        /* size */
    int iType ;                         /* value type */
#define CS_KT_COUNTED       0x0080
#define CS_KT_APPEND        0x0100
#define CS_KT_REQUIRED      0x0200
#define CS_KT_UNLABELED     0x0400
#define _CS_KM(x)           (x&0xff00)

#define _CS_KT(x)           (x&0x07f)
#define CS_KT_USER          0           /* user defined - no checking */
#define CS_KT_INTEGER       1
#define CS_KT_STRING        2
#define CS_KT_STRLIST       4           /* string list */
#define CS_KT_STRLIST_U     5           /* unique string list */
#define CS_KT_STRLIST_VO    6           /* string list with Values Only (no names) */
#define CS_KT_BOOLEAN       7
#define CS_KT_STRUCT        8
#define CS_KT_STRUCTLIST    9
#define CS_KT_MAPPED       10

    RETCODE (*rHandler)(void *pvSb,struct _cs_cfgpar_key *pKey,PARSED_STRING *) ;
    int iDuplicates ;

#define CS_KT_MISSING       0
#define CS_KT_FOUND         1
#define CS_KT_DUP_OK        2
    union  {
        void *vValue ;
        char *sValue ;
        long lValue ;
    } Default ;

    CS_VALUE_MAP *pMap ;
} ;
typedef struct _cs_cfgpar_key CS_CONFIG_KEYWORD_INFO ;

#define _CS_CONFIG_KEYMAPPED(kn,imem,xxsbtype,itype,han,def,map)  \
    { kn,_CS_OFFSETOF(xxsbtype,imem),sizeof ((xxsbtype *)NULL)->imem,   \
        itype,han,CS_KT_MISSING,{ (void *)(def) }, map }

#define _CS_CONFIG_KEY(kn,imem,xxsbtype,itype,han,def)  \
    { kn,_CS_OFFSETOF(xxsbtype,imem),sizeof ((xxsbtype *)NULL)->imem,   \
        itype,han,CS_KT_MISSING,{ (void *)(def) }, NULL }

#define _CS_CONFIG_STRUCT(kn,imem,xxsbtype,itype,structtype,structinfo) \
    { kn,_CS_OFFSETOF(xxsbtype,imem),sizeof ((xxsbtype *)NULL)->imem,   \
      (_CS_KM(itype)|CS_KT_STRUCTLIST),NULL,CS_KT_MISSING,             \
      (void *)(structinfo), (void*)(sizeof(structtype)) }

#define _CS_OFFSETOF(t,m) \
    (((char *)&((((t *)0)->m)))-((char *)(((t *)0))))

#define CS_CONFIG_TABLE_BEGIN(x)  CS_CONFIG_KEYWORD_INFO x[] = {
#define CS_CONFIG_TABLE_END       { NULL } } ;

#define CS_CFG(xxsbtype,imem,kn,itype,def)  \
    _CS_CONFIG_KEY(kn,imem,xxsbtype,itype,NULL,def)
#define CS_CFG_USER(xxsbtype,imem,kn,def,han)  \
    _CS_CONFIG_KEY(kn,imem,xxsbtype,CS_KT_USER,han,def)
#define CS_CFG_MAPPED(xxsbtype,imem,kn,map,def)  \
    _CS_CONFIG_KEYMAPPED(kn,imem,xxsbtype,CS_KT_MAPPED,NULL,def,map)
#define CS_CFG_STRUCT(xxsbtype,imem,kn,itype,yysbtype,yyinfo)  \
    _CS_CONFIG_STRUCT(kn,imem,xxsbtype,itype,yysbtype,yyinfo)


#define CS_CFG_BEGIN(x) CS_CONFIG_TABLE_BEGIN(x)
#define CS_CFG_END CS_CONFIG_TABLE_END

/*
 * Prototypes for functions provided by cscfgpar.c, cspersist.c and csstr.c
 */
RETCODE rCsSetStructMemberPointerValue(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p,
    void                    *vValue
) ;

RETCODE rCsSetStructMemberValue(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p,
    LONGWORD                lValue
) ;

void *pvCsGetStructMemberAddr(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p
) ;

RETCODE rCsGetStructMemberPointerValue(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p,
    void                    **pvDest
) ;

LONGWORD lCsStructMemberValue(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p
) ;

void vCsGetStructMemberValue(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p,
    void                    **pvReturnedValue
) ;

void *pvCsStructMemberValue(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p
) ;

RETCODE rCsSerializeStruct(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo,
    CS_SAFE_STR             *pSS,
    LONGWORD                iType
) ;

RETCODE rCsDeallocateStruct(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo
) ;

RETCODE rCsDeserializeStruct(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pStructInfo,
    PARSED_STRING           *pStr,
    LONGWORD                iType
) ;
 
void vCsResetDuplicateKeywordFlags(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo
) ;

RETCODE rCsConfigureDataItem(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo,
    PARSED_STRING           *pStr
) ;

RETCODE rCsApplyConfigurationDefaults(
    void                    *pSb,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo
) ;

RETCODE rCsConfigureTask(
    void                    *pSb,
    COMP_ID                 ComponentId,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo
) ;

RETCODE rCsPersistData(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo,
    CHAR                    *sFileName
) ;

RETCODE rCsRestoreData(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo,
    CHAR                    *sFileName
) ;

void vCsSetDataDelimiters(
    CHAR                    *sInDelimiters,
    CHAR                    *sOutDelimiter,
    CHAR                    *sStringDelimiter
) ;

void vCsSetDefaultDataDelimiters(
    void
) ;

