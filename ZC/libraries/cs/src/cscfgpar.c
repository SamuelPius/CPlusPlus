#ifdef PVCS_PROLOG
/******************************************************************************
*                           Copyright (C) TransCore 2002
*
*******************************************************************************
* MODULE SPECIFICATION
*   %PCMS_HEADER_SUBSTITUTION_START%
* Name:
*   %PID%
*   %PM%
* Revision:
*   %PR%
* Revision Date/Time:
*   %PRT%
* Status:
*   %PS%
* System:
*   %PP%
*
* Description:
*   %PD%
*
* Related Change Documents:
* %PIRC%
*
* MODIFICATIONS
* %PL%
* %PCMS_HEADER_SUBSTITUTION_END%
******************************************************************************/
#endif
#ifdef FILE_PROLOG
**************************************************************************
*-  File: cscfgpar.c - configuration file parsing functions
**************************************************************************
*   Copyright (c) 1991 - 2002 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains functions that read and interpret configuration
*       files as well as persisting and restoring user data items.
*
*+  Contents:
*
*       EXTERNAL rCsConfigureDataItem - update data item from text description
*       EXTERNAL rCsConfigureTask - Process task configuration records.
*
*+  Revision History:
*       16-Mar-2000     M. Monaco,
*                       S. Freyder      - Original code.
*       18-Sep-2002     M. Monaco       - factor out configuration code
*                                         to allow re-use.
*                                       - implement data persisting functions
*                                       - add documentation
*        4-Nov-2003     M. Monaco       - implement string to value mapping functions.
*                                       - implement substructure functions.
*        5-Jan-2003     M. Monaco       - implement struct lists
*
***********************************************************************
#endif

#include "cs.h"
#include "cscfgpar.h"

#define CompId CF


RETCODE 
rCsSetStructMemberPointerValue(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p,
    void                    *vValue
) {
    void                    *pvValue = ((char *)pStruct)+p->stOffset ;

    if ( p->stSize != sizeof (void *) )  {
        CS_LPRINTF( "Unable to assign pointer value to %lu byte entity %s.  Loss of precision would result.\n",
            p->stSize, p->sName ) ;
        return( RETURN_CODE( CS_STATUS_FATAL, CS_REASON_INVALID_ITEM_SIZE ) ) ;
    }
    *((char**)pvValue) = vValue ;
    return( CS_RETCODE_SUCCESS ) ;
}

RETCODE 
rCsSetStructMemberValue(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p,
    LONGWORD                lValue
) {
    void                    *pvValue = ((char *)pStruct)+p->stOffset ;
    RETCODE                 rc = CS_RETCODE_SUCCESS ;

    if ( p->stSize == sizeof (LONGWORD) )  {
        *((LONGWORD *)pvValue) = lValue ;
    }
    else if ( p->stSize == sizeof (INT16) )  {
        *((INT16 *)pvValue) = (INT16) lValue ;
        if ( ( lValue > 65535L ) || ( lValue < -32768L ) ) {
            rc = RETURN_CODE( CS_STATUS_FATAL, CS_REASON_INVALID_ITEM_SIZE ) ;
        }
    }
    else if ( p->stSize == sizeof (char) )  {
        *((char *)pvValue) = (char) lValue ;
        if ( ( lValue > 255 ) || ( lValue < -128 ) ) {
            rc = RETURN_CODE( CS_STATUS_FATAL, CS_REASON_INVALID_ITEM_SIZE ) ;
        }
    }
    else  {
        rc = RETURN_CODE( CS_STATUS_FATAL, CS_REASON_INVALID_ITEM_SIZE ) ;
    }
    if ( !CS_SUCCESS( rc ) )  {
        CS_LPRINTF( "Unable to assign value 0x%08x to %lu byte entity %s.  Loss of precision would result.\n",
            lValue, p->stSize, p->sName ) ;
    }
    return( rc ) ;
}

void *
pvCsGetStructMemberAddr(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p
) {
    void                    *pvValue = ((char *)pStruct)+p->stOffset ;
    return( pvValue ) ;
}

void 
vCsGetStructMemberValue(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p,
    void                    **pvReturnedValue
) {
    void                    *pvValue = ((char *)pStruct)+p->stOffset ;

    if (p->stSize == sizeof (LONGWORD))  {
        *((LONGWORD *)pvReturnedValue) = *((LONGWORD *)pvValue) ;
    }
    else if (p->stSize == sizeof (INT16))  {
        *((INT16 *)pvReturnedValue) = *((INT16 *)pvValue) ;
    }
    else if (p->stSize == sizeof (char))  {
        *((char*)pvReturnedValue) = *((char *)pvValue) ;
    }
}    

void *
pvCsStructMemberValue(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p
) {
    void                    *pvValue = 0 ;
    vCsGetStructMemberValue( pStruct, p, &pvValue ) ;
    return( pvValue ) ;
}

LONGWORD
lCsStructMemberValue(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p
) {
    void                    *pvValue = 0 ;
    vCsGetStructMemberValue( pStruct, p, &pvValue ) ;
    return( (LONGWORD) pvValue ) ;
}

RETCODE
rCsGetStructMemberPointerValue(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p,
    void                    **pvDest
) {
    if ( p->stSize != sizeof (void *) )  {
        CS_LPRINTF( "Unable to assign pointer value from %lu byte entity %s.  Loss of precision would result.\n",
            p->stSize, p->sName ) ;
        return( RETURN_CODE( CS_STATUS_FATAL, CS_REASON_INVALID_ITEM_SIZE ) ) ;
    }
    *pvDest = pvCsStructMemberValue( pStruct, p ) ;
    return( CS_RETCODE_SUCCESS ) ;
}

RETCODE
rCsSerializeStructMember(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p,
    CS_SAFE_STR             *pSS
) {
    int                     iType ;
    RETCODE                 rc = CS_RETCODE_SUCCESS ;

    iType = _CS_KT( p->iType ) ;
    if ( p->rHandler != NULL ) {
        PARSED_STRING *pStr = pvCsAllocateOrDie( sizeof *pStr ) ;
        rc = (*(p->rHandler))( pStruct, p, pStr ) ;
        vCsSafeStrAppend( pSS, pStr->sToken[0] ) ;
        vCsFreeOrNot( pStr ) ;
    }
    else {
        switch ( iType )  {
            case CS_KT_BOOLEAN :  {
                BOOLEAN bValue = (BOOLEAN) lCsStructMemberValue( pStruct, p  ) ;
                vCsSafeStrAppend( pSS, ( bValue ? "TRUE" : "FALSE" ) ) ;
                break ;
            }
            case CS_KT_INTEGER :  {
                CHAR sTempVal[20] ;
                LONGWORD lValue = lCsStructMemberValue( pStruct, p ) ;
                sprintf( sTempVal, "%ld", lValue ) ;
                vCsSafeStrAppend( pSS, sTempVal ) ;
                break ;
            }
            case CS_KT_STRING :  {
                CHAR *s = NULL ;
                rc = rCsGetStructMemberPointerValue( pStruct, p, (void**)&s ) ;
                if ( CS_SUCCESS( rc ) )  {
                    vCsSafeStrAppend( pSS, "\"" ) ;
                    if ( s != NULL ) {
                        vCsSafeStrAppendQuoted( pSS, s, strlen( s ) ) ;
                    }
                    vCsSafeStrAppend( pSS, "\"" ) ;
                }
                break ;
            }
            case CS_KT_MAPPED : {
                LONGWORD lValue = lCsStructMemberValue( pStruct, p ) ;
                vCsSafeStrAppend( pSS, sCsMapValueToString( p->pMap, lValue, NULL ) ) ;
                break ;
            }
        }
    }
    return( rc ) ;
}

RETCODE
rCsSerializeStruct(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo,
    CS_SAFE_STR             *pSS,
    LONGWORD                iType
) {
    CS_CONFIG_KEYWORD_INFO  *p ;
    RETCODE                 rc = CS_RETCODE_SUCCESS ;
    RETCODE                 rFinalRC = CS_RETCODE_SUCCESS ;

    for ( p = pKeyInfo ; p->sName != NULL ; p++ ) {
        if ( p != pKeyInfo )  { /* not first iteration */
            vCsSafeStrAppend( pSS, " " ) ;
        }
        if ( ( iType & CS_KT_UNLABELED ) == 0 )  {
            vCsSafeStrAppend( pSS, p->sName ) ;
            vCsSafeStrAppend( pSS, "=" ) ;
        }
        rc = rCsSerializeStructMember( pStruct, p, pSS ) ;
        if ( STATUS( rc ) > STATUS( rFinalRC ) ) {
            rFinalRC = rc ;
        }
    }
    return( rFinalRC ) ;
}

RETCODE 
rCsDeserializeStruct(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pStructInfo,
    PARSED_STRING           *pStructStr,
    LONGWORD                iType
) {
    LONGWORD                i ;
    RETCODE                 rc = CS_RETCODE_SUCCESS ;
    RETCODE                 rFinalRC = CS_RETCODE_SUCCESS ;
    PARSED_STRING           *pArgStr = pvCsAllocateOrDie( sizeof *pArgStr ) ;
    CS_SAFE_STR             *pSS = pCsSafeStrCreate( PARSED_STRING_MAX_LENGTH ) ;
    CS_CONFIG_KEYWORD_INFO  *p = pStructInfo ;

    vCsResetDuplicateKeywordFlags( pStruct, pStructInfo ) ;
    for ( i = 0 ; i < pStructStr->wNumTokens ; i++ ) {
        if ( iType & CS_KT_UNLABELED ) {
            if ( p->sName != NULL ) {
                vCsSafeStrClear( pSS ) ;
                vCsSafeStrAppend( pSS, p->sName ) ;
                vCsSafeStrAppend( pSS, " " ) ;
                vCsSafeStrAppend( pSS, pStructStr->sToken[i] ) ;
                vCsExtendedParse( pArgStr, sCsSafeStrGet( pSS ), " ", "\"" ) ;
                p++ ;
            }    
        }
        else {
            vCsExtendedStringParse( pArgStr, pStructStr->sToken[i], "=" ) ;
        }
        rc = rCsConfigureDataItem( pStruct, pStructInfo, pArgStr ) ;
        if ( STATUS( rc ) > STATUS( rFinalRC ) ) {
            rFinalRC = rc ;
        }
    }
    rc = rCsApplyConfigurationDefaults( pStruct, pStructInfo ) ;
    if ( STATUS( rc ) > STATUS( rFinalRC ) ) {
        rFinalRC = rc ;
    }
    vCsFreeOrNot( pArgStr ) ;
    vCsFreeOrNot( pSS ) ;
    return( rc ) ;
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: vCsResetDuplicateKeywordFlags - reset duplicate configuration keyword flags
***********************************************************************
*-  Description:
*
*       Iterates over a configuration table and resets the "duplicates" flag
*       to CS_KT_MISSING is preparation for rescanning a configuration
*       table.
*   
***********************************************************************
#endif

void
vCsResetDuplicateKeywordFlags(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo
){
    CS_CONFIG_KEYWORD_INFO  *p ;

    for ( p = pKeyInfo ; p->sName != NULL ; p++ ) {
        p->iDuplicates = CS_KT_MISSING ;
        if ( _CS_KT( p->iType ) == CS_KT_STRUCT ) {
            if ( p->Default.vValue != NULL ) {
                vCsResetDuplicateKeywordFlags( pvCsGetStructMemberAddr( pStruct, p ),
                    p->Default.vValue ) ;
            } 
        }
    }
}

RETCODE
rCsDeallocateDataItem(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *p
){
    RETCODE                 rc = CS_RETCODE_SUCCESS ;
    int                     iType ;

    iType = _CS_KT( p->iType ) ;
    switch (iType)  {
        case CS_KT_USER: {
            break ; /* TBD */
        }
        case CS_KT_BOOLEAN:
        case CS_KT_INTEGER:  {
            break ;
        }
        case CS_KT_STRING:  {
            char *s = NULL ;
            rc = rCsGetStructMemberPointerValue( pStruct, p, (void**)&s ) ;
            if ( CS_SUCCESS( rc ) )  {
                vCsFreeOrNot( s ) ;
            }
            break ;
        }
        case CS_KT_STRLIST:
        case CS_KT_STRLIST_VO:
        case CS_KT_STRLIST_U:  {
            CS_STR_LIST *pList = NULL ;
            rc = rCsGetStructMemberPointerValue( pStruct, p, (void**)&pList ) ;
            if ( CS_SUCCESS( rc ) )  {
                vCsDestroyStrList( pList ) ;
            }
            break ;
        }
        case CS_KT_MAPPED :  {
            break ;
        }
        case CS_KT_STRUCT : {
            rc = rCsDeallocateStruct( pvCsGetStructMemberAddr( pStruct, p ), p->Default.vValue ) ;
            break ;
        }
        default:  {
            CS_LPRINTF( "Invalid type specified for keyword %s.\n", p->sName ) ;
            rc = RETURN_CODE( CS_STATUS_FATAL, CS_REASON_UNSUPPORTED_CONFIG ) ;
            break ;
        }
    }
    return( rc ) ;
}

RETCODE
rCsDeallocateStruct(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo
){
    RETCODE                 rc = CS_RETCODE_SUCCESS ;
    RETCODE                 rFinalRC = CS_RETCODE_SUCCESS ;
    CS_CONFIG_KEYWORD_INFO  *p ;

    for ( p = pKeyInfo ; p->sName != NULL ; p++ )  {
        if (p->rHandler != NULL) {
            continue ;
        }
        rc = rCsDeallocateDataItem( pStruct, p ) ;
        if ( STATUS( rc ) > STATUS( rFinalRC ) ) {
            rFinalRC = rc ;
        }
    }
    return( rFinalRC ) ;
}

void
vCsShiftParsedString(
    PARSED_STRING   *pStr
)  {
    int i ;
    for ( i = 0 ; i < pStr->wNumTokens-1 ; i++ )  {
        pStr->sToken[i] = pStr->sToken[i+1] ;
    }
    if ( pStr->wNumTokens > 0 ) {
        pStr->wNumTokens-- ;
    }
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: rCsConfigureDataItem - update data item from text description
***********************************************************************
*-  Description:
*
*       Iterates over a configuration table to find a data item whose
*       name matches the first token in the parsed string.  If a match
*       is found subsequent tokens from the parsed string are used
*       to provide a new value for the data item, which is stored in
*       the structure.
*
***********************************************************************
#endif

RETCODE
rCsConfigureDataItem(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo,
    PARSED_STRING           *pStr
){
    RETCODE                 rc = CS_RETCODE_SUCCESS ;
    RETCODE                 rFinalRC = CS_RETCODE_SUCCESS ;
    CS_CONFIG_KEYWORD_INFO  *p ;
    char                    **sToken = pStr->sToken ;
    LONGWORD                lValue ;
    int                     iType ;
    /*
     * check token count, look up keyword, convert and store value in pSb,
     * mark keyword as found.
     */
    for ( p = pKeyInfo ; p->sName != NULL ; p++ )  {
        if ( bCsStrMatch( sToken[0], p->sName ) )  {
            iType = _CS_KT(p->iType) ;
            if (p->rHandler != NULL) {
                rc = (*(p->rHandler))(pStruct,p,pStr) ;
                if ( STATUS( rc ) > STATUS( rFinalRC ) ) {
                    rFinalRC = rc ;
                }
                continue ;
            }
            if (p->iDuplicates == CS_KT_FOUND)  {
                CS_LPRINTF( "Duplicate keyword ignored: %s\n", sToken[0] ) ;
                continue ;
            }
            switch (iType)  {
                case CS_KT_BOOLEAN:  {
                    BOOLEAN bValue = FALSE ;
                    CHAR    ch = sToken[1][0] ;
                    if (ch == 'Y' || ch == 'y' ||
                        ch == 'T' || ch == 't' ||
                        atoi(sToken[1]) != 0)  {
                        bValue = TRUE ;
                    }
                    rc = rCsSetStructMemberValue( pStruct, p, bValue ) ;
                    p->iDuplicates = CS_KT_FOUND ;
                    break ;
                }
                case CS_KT_INTEGER:  {
                    lValue = strtol(sToken[1],NULL,0) ;
                    rc = rCsSetStructMemberValue( pStruct, p, lValue ) ;
                    p->iDuplicates = CS_KT_FOUND ;
                    break ;
                }
                case CS_KT_STRING:  {
                    char *s = NULL ;
                    rc = rCsGetStructMemberPointerValue( pStruct, p, (void**)&s ) ;
                    if ( CS_SUCCESS( rc ) )  {
                        vCsReallocateString( &s, sToken[1] ) ;
                        rc = rCsSetStructMemberPointerValue( pStruct, p, s ) ;
                        p->iDuplicates = CS_KT_FOUND ;
                    }
                    break ;
                }
                case CS_KT_STRLIST:
                case CS_KT_STRLIST_VO:
                case CS_KT_STRLIST_U:  {
                    CS_STR_LIST *pList = NULL ;
                    rc = rCsGetStructMemberPointerValue( pStruct, p, (void**)&pList ) ;
                    if ( CS_SUCCESS( rc ) )  {
                        if (pStr->wNumTokens != 
                            (iType == CS_KT_STRLIST_VO ? 2 : 3 ))  {
                            CS_LPRINTF( "%s: %d tokens required\n", sToken[0],
                                (iType == CS_KT_STRLIST_VO ? 2 : 3) ) ;
                            continue ;
                        }
                        if (pList == NULL)  {
                            pList = pCsCreateStrList(sToken[0]) ;
                            rc = rCsSetStructMemberPointerValue( pStruct, p, pList ) ;
                            if (p->iType & CS_KT_COUNTED)  {
                                pList->ucValOffset = 1 ;
                            }
                        }
                        if (iType == CS_KT_STRLIST_U)  {
                            if (!bCsAddStrEquiv( pList, sToken[1], sToken[2] ) )  {
                                CS_LPRINTF( "%s: duplicate name %s value %s\n",
                                    sToken[0], sToken[1], sToken[2] ) ;
                                continue ;
                            }
                        }
                        else if (iType == CS_KT_STRLIST_VO)  {
                            vCsAppendStrEquiv( pList, NULL, sToken[1] ) ;
                            break ;
                        }
                        else if (p->iType & CS_KT_APPEND)  {
                            vCsAppendStrEquiv( pList, sToken[1], sToken[2] ) ;
                        }
                        else  {
                            vCsReplaceStrEquiv( pList, sToken[1], sToken[2] ) ;
                        }
                    }
                    break ;
                }
                case CS_KT_MAPPED :  {
                    rc = rCsMapStringToValue( p->pMap, sToken[1], (void*) &lValue ) ;
                    if ( !CS_SUCCESS( rc ) ) {
                        lValue = p->Default.lValue ;
                    }
                    rc = rCsSetStructMemberValue( pStruct, p, lValue ) ;
                    p->iDuplicates = CS_KT_FOUND ;
                    break ;
                }
                case CS_KT_STRUCT : {
                    vCsShiftParsedString( pStr ) ;
                    rc = rCsDeserializeStruct( pvCsGetStructMemberAddr( pStruct, p ), 
                        p->Default.vValue, pStr, p->iType ) ;
                    p->iDuplicates = CS_KT_FOUND ;
                    break ;
                }
                case CS_KT_STRUCTLIST:  {
                    CS_STRUCT_LIST *pList = NULL ;
                    void *pvStruct = NULL ;

                    rc = rCsGetStructMemberPointerValue( pStruct, p, (void**)&pList ) ;
                    if ( CS_SUCCESS( rc ) )  {
                        if ( pList == NULL )  {
                            pList = pCsCreateStructList( pStr->sToken[0], (size_t) p->pMap ) ;
                            rc = rCsSetStructMemberPointerValue( pStruct, p, pList ) ;
                        }
                        pvStruct = pvCsAppendStruct( pList, pStr->sToken[1] ) ;
                        vCsShiftParsedString( pStr ) ;
                        vCsShiftParsedString( pStr ) ;
                        rc = rCsDeserializeStruct( pvStruct, p->Default.vValue, pStr, p->iType ) ;
                    }
                    p->iDuplicates = CS_KT_DUP_OK ;
                    break ;
                }
                default:  {
                    CS_LPRINTF( "Invalid type specified for keyword %s.\n", sToken[0] ) ;
                    rc = RETURN_CODE( CS_STATUS_FATAL, CS_REASON_UNSUPPORTED_CONFIG ) ;
                    break ;
                }
            } /* switch */
            if ( STATUS( rc ) > STATUS( rFinalRC ) ) {
                rFinalRC = rc ;
            }
        } /* for */
    }
    return( rFinalRC ) ;
}


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: rCsApplyConfigureDefaults - apply defaults for missing data items
***********************************************************************
*-  Description:
*
*       Iterates over a configuration table to find a data items which
*       have not been updated during a previous configuration pass.
*       These data items are primed with any default values supplied
*       within the configuration table.
*
***********************************************************************
#endif

RETCODE
rCsApplyConfigurationDefaults(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo
){
    RETCODE                 rc = CS_RETCODE_SUCCESS ;
    RETCODE                 rFinalRC = CS_RETCODE_SUCCESS ;
    CS_CONFIG_KEYWORD_INFO  *p ;
    int                     iType ;
    /*
     * store default value for each keyword not found during pass 1.
     */
    for ( p = pKeyInfo ; p->sName != NULL ; p++ )  {
        if ( p->iDuplicates != CS_KT_MISSING )  {
            continue ;
        }
        iType = _CS_KT( p->iType ) ;
        if ( p->iType & CS_KT_REQUIRED )  {
            CS_LPRINTF( "Required keyword \"%s\" is missing!\n", p->sName ) ;
            rc = RETURN_CODE( CS_STATUS_FATAL, CS_CONFIG_DID_NOT_FIND_KEYWORD ) ;
            if ( STATUS( rc ) > STATUS( rFinalRC ) ) {
                rFinalRC = rc ;
            }
            continue ;
        }
        switch (iType)  {
            case CS_KT_USER : {
                break ;
            }
            case CS_KT_BOOLEAN :
            case CS_KT_INTEGER:
            case CS_KT_MAPPED:  {
                rc = rCsSetStructMemberValue( pStruct, p, p->Default.lValue ) ;
                break ;
            }
            case CS_KT_STRING:  {
                CHAR *s = NULL ;
                rc = rCsGetStructMemberPointerValue( pStruct, p, (void**)&s ) ;
                if ( CS_SUCCESS( rc ) )  {
                    if ( p->Default.sValue == NULL )  {
                        CS_LPRINTF( "String \"%s\" was unspecified and has no default.\n",
                            p->sName ) ;
                    }
                    vCsReallocateString( &s, p->Default.sValue ) ;
                    rc = rCsSetStructMemberPointerValue( pStruct, p, s ) ;
                }
                break ;
            }
            case CS_KT_STRLIST:
            case CS_KT_STRLIST_VO:
            case CS_KT_STRLIST_U:  {
                CS_STR_LIST *pList = NULL ;
                rc = rCsGetStructMemberPointerValue( pStruct, p, (void**)&pList ) ;
                if ( CS_SUCCESS( rc ) )  {
                    p->iDuplicates = CS_KT_DUP_OK ;
                    /*
                     * If the string list was never created, it means we
                     * didn't encounter any matching config keywords for
                     * it.  This might be a configuration error, so generate
                     * an informational message, and create an empty string
                     * list.
                     */
                    if (pList == NULL)  {
                        CS_CLPRINTF( "String list \"%s\" is empty.\n", p->sName ) ;
                        pList = pCsCreateStrList(p->sName) ;
                        rc = rCsSetStructMemberPointerValue( pStruct, p, pList ) ;
                    }
                }
                break ;
            }
            case CS_KT_STRUCT : {
                rc = rCsApplyConfigurationDefaults( pvCsGetStructMemberAddr( pStruct, p ),
                    p->Default.vValue ) ;   
                break ;
            }
            case CS_KT_STRUCTLIST : {
                CS_STRUCT_LIST *pList = NULL ;
                rc = rCsGetStructMemberPointerValue( pStruct, p, (void**)&pList ) ;
                if ( CS_SUCCESS( rc ) )  {
                    if ( pList == NULL )  {
                        CS_CLPRINTF( "Struct list \"%s\" is empty.\n", p->sName ) ;
                        pList = pCsCreateStructList( p->sName, (size_t) p->pMap ) ;
                        rc = rCsSetStructMemberPointerValue( pStruct, p, pList ) ;
                    }
                }
                break ;
            }
            default:  {
                CS_LPRINTF( "Invalid type specified for keyword %s.\n", p->sName ) ;
                rc = RETURN_CODE( CS_STATUS_FATAL, CS_REASON_UNSUPPORTED_CONFIG ) ;
                break ;
            }
        }
        if ( STATUS( rc ) > STATUS( rFinalRC ) ) {
            rFinalRC = rc ;
        }
    }
    return( rFinalRC ) ;
}


#ifdef PRIVATE_PROLOG
***********************************************************************
*-  Name: rCsConfigureStatusBlock - configure status block
***********************************************************************
*-  Description:
*
*       Configures data items in a status block based on the specified
*       configuration table and the configuration data supplied by
*       the specified configuration data providing function, rNextRecord().
*
***********************************************************************
#endif

static RETCODE
rCsConfigureStatusBlock(
    void                    *pSb,
    COMP_ID                 iCompId,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo,
    PARSED_STRING           *pStr,
    RETCODE                 (*rNextRecord)(PARSED_STRING *)
){
    RETCODE                 rc = CS_RETCODE_SUCCESS ;
    RETCODE                 rFinalRC = CS_RETCODE_SUCCESS ;
    CS_CONFIG_KEYWORD_INFO  *p ;
    void                    *pvValue ;
    char                    *s ;
    int                     iType ;

    iCompId++ ;
    /*
     * first pass, read through the config file, check token count, look up
     * keyword, convert and store value in pSb, mark keyword as found.
     */
    while (CS_SUCCESS(rNextRecord(pStr)))  {
        if ( pStr->wNumTokens >= 2 )  {
            rc = rCsConfigureDataItem( pSb, pKeyInfo, pStr ) ;
        }
        else {
            CS_LPRINTF( "Insufficient tokens: %s\n", pStr->sToken[0] ) ;
            rc = RETURN_CODE( CS_STATUS_FATAL, CS_CONFIG_DID_NOT_FIND_KEYWORD ) ;
        }
        if ( STATUS( rc ) > STATUS( rFinalRC ) ) {
            rFinalRC = rc ;
        }
    }
    /*
     * second pass, store default value for each keyword not found during pass 1.
     */
    rc = rCsApplyConfigurationDefaults( pSb, pKeyInfo ) ;
    if ( STATUS( rc ) > STATUS( rFinalRC ) ) {
        rFinalRC = rc ;
    }
    /*
     * third pass, display results.
     */
    for (p=pKeyInfo ; p->sName != NULL ; p++)  {
        s = (p->iDuplicates == CS_KT_FOUND ? "" : " *default*") ;
        pvValue = pvCsStructMemberValue( pSb, p ) ;
        iType = _CS_KT(p->iType) ;
        switch (iType)  {
            case CS_KT_BOOLEAN:  {
                CS_CLPRINTF("%-20s = %8s%s\n",p->sName,
                    (pvValue ? "TRUE" : "FALSE"),s) ;
                break ;
            }
            case CS_KT_INTEGER:  {
                CS_CLPRINTF("%-20s = %8ld%s\n", p->sName, pvValue, s ) ;
                break ;
            }
            case CS_KT_STRING:  {
                char *sValue = pvValue ;
                CS_CLPRINTF("%-20s = \"%s\"%s\n",p->sName,
                    sValue != NULL ? sValue : "*NULL*" ,s) ;
                break ;
            }
            case CS_KT_STRLIST:
            case CS_KT_STRLIST_U:
            case CS_KT_STRLIST_VO:  {
                const CHAR  *sKey ;
                const CHAR  *sValue ;
                CS_STR_LIST *pStrList = NULL ;
                rc = rCsGetStructMemberPointerValue( pSb, p, (void**)&pStrList ) ;
                if ( CS_SUCCESS( rc ) )  {
                    vCsResetStrEquivIteration( pStrList ) ;
                    while ( bCsIterateStrEquiv( pStrList, &sKey, &sValue ) ) {
                        if ( iType == CS_KT_STRLIST_VO ) {
                            CS_CLPRINTF("%-20s = \"%s\"\n", 
                                sCsStrListName( pStrList ), sValue ) ;
                        }
                        else {
                            CS_CLPRINTF("%-20s = %-15s = \"%s\"\n", 
                                sCsStrListName( pStrList ), sKey, sValue ) ;
                        }
                    }
                }
                break ;
            }
            case CS_KT_MAPPED: {
                CS_CLPRINTF("%-20s = %s\n", p->sName, sCsMapValueToString( p->pMap, 
                    lCsStructMemberValue( pSb, p ), NULL ) ) ;
                break ;
            }
            case CS_KT_STRUCTLIST : {
                const CHAR  *sKey ;
                void        *pvStruct ;
                CS_STRUCT_LIST *pStructList = NULL ;
                rc = rCsGetStructMemberPointerValue( pSb, p, (void**)&pStructList ) ;
                if ( CS_SUCCESS( rc ) )  {
                    vCsResetStructListIteration( pStructList ) ;
                    while ( bCsIterateStructList( pStructList, &sKey, &pvStruct ) ) {
                        CS_CLPRINTF("%-20s = \"%s\"\n", 
                            sCsStructListName( pStructList ), sKey, pvStruct ) ;
                    }
                }
                break ;
            }
        }
    }
    return( rFinalRC ) ;
}


#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: rCsConfigureTask - Process task configuration records.
**************************************************************************
*
*-  Description:
*       Given a configuration keyword table, process all configuration
*       records for the current task.
*
*-  Return Values:
*       Task exit is effected if any required memory is not available.
*       Otherwise the RETCODE from the last-failed operation.
*       Failures include:
*           Inability to open or read the config file
*           Improper number of parameters for a keyword
*               CS_STATUS_FATAL,CS_CONFIG_DID_NOT_FIND_KEYWORD
*           Improperly formatted numeric value
*
**************************************************************************
#endif

static RETCODE
rCsNextConfigRecord(
    PARSED_STRING   *pStr
) {
    return( rCsConfigReadParsed( pStr, vCsExtendedStringParse ) ) ;
}

RETCODE
rCsConfigureTask(
    void    *pSb,
    COMP_ID ComponentId,
    CS_CONFIG_KEYWORD_INFO *pKeyInfo
){
    RETCODE     rc ;
    PARSED_STRING *pStr = pvCsAllocateOrDie( sizeof *pStr ) ;

    if (CS_SUCCESS(rc=rCsConfigOpen()))  {
        rc = rCsConfigureStatusBlock(pSb,ComponentId,pKeyInfo,pStr,rCsNextConfigRecord) ;
        vCsConfigClose() ;
    }
    vCsFreeOrNot(pStr) ;
    return(rc) ;
}
