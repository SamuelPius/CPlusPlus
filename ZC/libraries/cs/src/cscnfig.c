#include "cs.h"
#include "cscnfig.h"

#ifdef INTERNAL_PROLOG
**************************************************************************
*-  Name: rCsReadConfigParams
**************************************************************************
*
*-  Description:
*       Reads each configuration record, locates the keyword, and stores
*       the associated parameter value into the specified values array.
*       Alternatively, if the associated keyword table entry specifies
*       a non-NULL parameter handling routine address, the parameter handler
*       is called.
*
*-  Return Values:
*       A return code specifying the outcome of the operation.  Any value
*       returned by rCsConfigOpen, or rCsConfigRead.
*
**************************************************************************
#endif

RETCODE
rCsReadConfigParams(
    int                 iNumKeys,       /* I - # of entries in pConfigKeys */
    CS_CONFIG_KEYINFO   *pConfigKeys,   /* I -> config keyword info */
    CS_CONFIG_KEYWORD   **ppKeywords,   /* I ->-> resulting configuration */
    void                *pvParam        /* I - passed to param handlers */
){
    // unused parameters
    (void)pvParam;

    RETCODE     rc ;
    int         i ;
    INT16       p ;
    PARSED_STRING Str ;
    CS_CONFIG_KEYWORD           *pKeywords ;
    CS_CONFIG_PARAM             *pParams ;
    
/*
 * allocate storage for the config parameter values array.  there is one
 * element for each possible config keyword.
 */
    pKeywords = CS_CALLOC((sizeof (CS_CONFIG_KEYWORD))*iNumKeys) ;
    if (pKeywords == NULL)  {
        return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_MEMORY)) ;
    }
    if (!CS_SUCCESS(rc=rCsConfigOpen()))  {
        return(rc) ;
    }
    while (CS_SUCCESS(rCsConfigRead(&Str)))  {
        /*
         * locate the keyword name in the table.
         */
        for (i=0 ; i<iNumKeys ; i++)  {
            if (bCsStrMatch(pConfigKeys[i].sKeyword,Str.sToken[0]))  {
                /*
                 * located the keyword, allocate storage for another instance
                 * of this keyword.
                 */
                pKeywords[i].iNumInstances++ ;      /* count another inst. */
                if (pKeywords[i].pInst == NULL)  {  /* if first instance */
                    pKeywords[i].pInfo = &pConfigKeys[i] ;
                    pParams = CS_CALLOC(sizeof *pParams) ;
                }
                else  {
                    pParams = CS_REALLOC(pKeywords[i].pInst,
                        (sizeof *pParams)*(pKeywords[i].iNumInstances)) ;
                }
                if (pParams == NULL)  {     /* if no storage available */
                    return(RETURN_CODE(CS_STATUS_ERROR,
                        CS_REASON_INSUF_MEMORY)) ;
                }
                pKeywords[i].pInst = pParams ;  /* update instances pointer */
                pParams = &pParams[pKeywords[i].iNumInstances-1] ;
                /*
                 * for each token, clone to dynamic storage and convert to
                 * a long.
                 */
                pParams->iNumValues = (int)Str.wNumTokens-1 ;
                pParams->pValue = CS_CALLOC(pParams->iNumValues*
                    sizeof (CS_CONFIG_PARAM_VALUE)) ;
                for (p=0 ; p<(Str.wNumTokens-1) ; p++)  { /* for each token */
                    sCsStrClone(&pParams->pValue[p].sStr,Str.sToken[p+1]) ;
                    if (pParams->pValue[p].sStr == NULL)  {
                        return(RETURN_CODE(CS_STATUS_ERROR,
                            CS_REASON_INSUF_MEMORY)) ;
                    }
                    pParams->pValue[p].lNumeric = 
                        strtol(pParams->pValue[p].sStr,NULL,0) ;
                }
                break ;
            }
        }
    }
    vCsConfigClose() ;
    *ppKeywords = pKeywords ;   /* store pointer to keyword table */
    return(rc) ;
}
