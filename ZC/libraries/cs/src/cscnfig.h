#ifndef _CSCNFIG_H
#define _CSCNFIG_H


/*
 * CS_CONFIG_KEYINFO - define config keyword attributes.
 */
typedef struct  {
    char    *sKeyword ;     /* keyword name */
} CS_CONFIG_KEYINFO ;

#define CS_DEF_CONFIG_KEYWORD(x)  { x }
#define CS_NUM_CONFIG_KEYWORDS(x)  ((sizeof x)/(sizeof x[0]))
/*
 * CS_CONFIG_PARAM_VALUE - individual configuration parameter values.
 */
typedef struct  {
    LONGWORD    lNumeric ;  /* numeric value (strtol(x,NULL,0)) */
    char        *sStr ;     /* string value (direct from config file) */
} CS_CONFIG_PARAM_VALUE ;
/*
 * CS_CONFIG_PARAM - parameters for a given keyword.
 *
 * represents the parameter values of a single occurrance of a given
 * configuration keyword.
 */
typedef struct  {
    CS_CONFIG_PARAM_VALUE *pValue ; /* -> value array */
    int         iNumValues ;        /* # of elements present in pParam */
} CS_CONFIG_PARAM ;
/*
 * CS_CONFIG_KEYWORD - instances of a single keyword.
 *
 * represents all values of all parameters of all instances of a given
 * keyword.
 */
typedef struct  {
    CS_CONFIG_KEYINFO *pInfo ;      /* -> associated parameter info */
    CS_CONFIG_PARAM *pInst ;        /* -> keyword instances */
    int         iNumInstances ;     /* number of instances of keyword */
} CS_CONFIG_KEYWORD ;

RETCODE
rCsReadConfigParams(
    int                 iNumKeys,       /* I - # of entries in pConfigKeys */
    CS_CONFIG_KEYINFO   *pConfigKeys,   /* I -> config keyword info */
    CS_CONFIG_KEYWORD   **ppKeywords,   /* I ->-> resulting configuration */
    void                *pvParam        /* I - passed to param handlers */
) ;

#endif
