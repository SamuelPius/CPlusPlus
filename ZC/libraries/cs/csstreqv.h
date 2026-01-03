/* CSSTREQV.H */

#if !defined(_CSSTREQV_H_DEFINED)
#define _CSSTREQV_H_DEFINED


struct _cs_dynstr_info  {
    char *sName ;
    char *sValue ;
    void *pvParam ;
} ;
typedef struct _cs_dynstr_info CS_DYNSTR_INFO ;

struct _cs_str_equiv  {
    struct _cs_str_equiv *pNext ;
    CHAR *sName ;
    CHAR *sValue ;
    void (*vDynEval)(CS_DYNSTR_INFO *) ;
    void *pvDynParam ;
    UCHAR ucLen ;
    UCHAR ucValOffset ;
} ;
typedef struct _cs_str_equiv CS_STR_EQUIV ;

struct _cs_str_list  {
    CS_STR_EQUIV *pFirst ;
    CS_STR_EQUIV *pLast ;
    CHAR *sListName ;
    CS_STR_EQUIV *pIterationContext ;
    UCHAR ucValOffset ;
} ;
typedef struct _cs_str_list CS_STR_LIST ;

/*
 * Struct Lists
 */
struct _cs_struct_list_member  {
    struct  _cs_struct_list_member *pNext ;
    CHAR    *sName ;
    void    *pvStruct ;
} ;
typedef struct _cs_struct_list_member CS_STRUCT_LIST_MEMBER ;

struct _cs_struct_list  {
    CHAR    *sListName ;
    size_t  stStructSize ;
    CS_STRUCT_LIST_MEMBER *pFirst ;
    CS_STRUCT_LIST_MEMBER *pLast ;
    CS_STRUCT_LIST_MEMBER *pIterationContext ;
} ;
typedef struct _cs_struct_list CS_STRUCT_LIST ;

/*
 * Safe Strings
 */
typedef struct _cs_safestring {
    ULONGWORD   ulLen ;
    ULONGWORD   ulMaxLen ;
    BOOLEAN     bTruncated ;
    CHAR        sStr[1] ;
} CS_SAFE_STR ;

/*
 * String to Value Mapping
 */
typedef struct _cs_vmap {
    CHAR                *sValue ;
    LONGWORD            lValue ;
} CS_VALUE_MAP ;

#define CS_VALUE_MAP_BEGIN(x)       static CS_VALUE_MAP x[] = {
#define CS_VALUE_MAP(s,v)               { s, v }
#define CS_VALUE_MAP_END            { NULL, 0 } } ;

/* Prototypes */

void vCsFreeOrNot(
    void    *pvMem
) ;

CS_STR_LIST * pCsCreateStrList(
    const CHAR *sListName
) ;

char * sCsStrListName(
    CS_STR_LIST *pList
) ;

BOOLEAN bCsAddStrEquiv(
    CS_STR_LIST *pList,
    const CHAR *sName,
    const CHAR *sValue
) ;

void vCsAppendStrEquiv(
    CS_STR_LIST *pList,
    const CHAR *sName,
    const CHAR *sValue
) ;

void vCsReplaceStrEquiv(
    CS_STR_LIST *pList,
    const CHAR *sName,
    const CHAR *sValue
) ;

CHAR * sCsStrEquiv(
    CS_STR_LIST *pList,
    const CHAR *sName
) ;

void vCsResetStrEquivIteration(
    CS_STR_LIST *pList
) ;

BOOLEAN bCsIterateStrEquiv(
    CS_STR_LIST *pList,
    const CHAR **psName,
    const CHAR **psValue
) ;

BOOLEAN bCsDeleteStrEquiv(
    CS_STR_LIST *pList,
    const CHAR *sName
) ;

char * sCsCloneStringOrDie(
    const char    *sStr
) ;

void vCsReallocateString(
    char            **psStr,
    const char      *sNewStr
) ;

void vCsDestroyStrList(
    CS_STR_LIST     *pStrList
) ;

BOOLEAN bCsStringSubstitution(
    char    *sOutput,
    const char    *sInput,
    CS_STR_LIST *pStrList
) ;

void vCsAddDynamicStrEquiv(
    CS_STR_LIST *pList,
    const CHAR *sName,
    size_t stValueSize,
    void (*vDynEval)(CS_DYNSTR_INFO *),
    void *pvParam
) ;

ULONGWORD ulCsStrListCount(
    CS_STR_LIST     *pStrList
) ;

CS_STR_LIST * pCsCloneStrList(
    CS_STR_LIST     *pList
) ;
   
BOOLEAN bCsCompareStrList(
    CS_STR_LIST     *pList1,
    CS_STR_LIST     *pList2
) ;

/* Safe String functions */

void vCsSafeStringAppend(
    CHAR            *sDest,
    CHAR            *sSource,
    ULONGWORD       ulMaxLen
) ;

void vCsSafeStrClear(
    CS_SAFE_STR     *pSS
) ;

CS_SAFE_STR *pCsSafeStrCreate(
    ULONGWORD       ulMaxLen
) ;

void vCsSafeStrAppend(
    CS_SAFE_STR     *pSS,
    CHAR            *s
) ;

void vCsSafeStrAppendQuoted( 
    CS_SAFE_STR     *pSS,
    const CHAR      *sIn,
    ULONGWORD       ulInSize
) ;

CHAR *sCsSafeStrGet(
    CS_SAFE_STR     *pSS
) ;
 
BOOLEAN bCsSafeStrTruncated(
    CS_SAFE_STR     *pSS
) ;

/*
 * String to Value mapping functions
 */
 
RETCODE rCsMapStringToValue(
    CS_VALUE_MAP            *pValueMap,
    CHAR                    *sEquiv,
    LONGWORD                *plValue
) ;

RETCODE rCsMapValueToString(
    CS_VALUE_MAP            *pValueMap,
    LONGWORD                lValue,
    CHAR                    **psEquiv
) ;

CHAR *sCsMapValueToString(
    CS_VALUE_MAP            *pValueMap,
    LONGWORD                lValue,
    RETCODE                 *pRetCode
) ;


CS_STRUCT_LIST *pCsCreateStructList(
    const CHAR  *sListName,
    size_t      stStructSize
) ;

CHAR *sCsStructListName(
    CS_STRUCT_LIST *pList
) ;

void *pvCsAppendStruct(
    CS_STRUCT_LIST  *pList,
    const CHAR      *sName
) ;

void vCsAppendStruct(
    CS_STRUCT_LIST  *pList,
    const CHAR      *sName,
    void            *pvData
) ;

void vCsAppendStruct(
    CS_STRUCT_LIST  *pList,
    const CHAR      *sName,
    void            *pvData
) ;

BOOLEAN bCsAddStruct(
    CS_STRUCT_LIST  *pList,
    const CHAR      *sName,
    void            *pvData
) ;

void vCsReplaceStruct(
    CS_STRUCT_LIST  *pList,
    const CHAR      *sName,
    void            *pvData
) ;

void vCsResetStructListIteration(
    CS_STRUCT_LIST  *pList
) ;

BOOLEAN bCsIterateStructList(
    CS_STRUCT_LIST  *pList,
    const CHAR      **psName,
    void            **ppvStruct
) ;

BOOLEAN bCsIterateStructList(
    CS_STRUCT_LIST  *pList,
    const CHAR      **psName,
    void            **ppvStruct
) ;

void vCsDestroyStructList(
    CS_STRUCT_LIST  *pList
) ;

#endif
