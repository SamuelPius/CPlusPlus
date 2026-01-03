#ifdef FILE_PROLOG
**************************************************************************
*-  File: cspersist.c - Data persisting and restoring functions
**************************************************************************
*   Copyright (c) 1991 - 2002 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains functions to persist and restore user data items.
*
*+  Contents:
*
*       EXTERNAL rCsPersistData - Persist data to a disk file
*       EXTERNAL rCsRestoreData - Restore data from a disk file
*
*+  Revision History:
*       18-Sep-2002     M. Monaco       - Original code
*       29-Oct-2002     M. Monaco       - add temporary file renaming
*                                         algorithm to increase robustness.
*
***********************************************************************
#endif

#include "cs.h"
#include "cscfgpar.h"

/*
 * The data persisting and restoring functions use a 2 file, old/new
 * scheme to reduce the chance of the data file being corrupted if 
 * an unexpected system failure occurs during a write.  The following
 * definitions specify the file name suffixes.
 */
#define _PFIO_NEW_SUFFIX "_new"

static CHAR sDefaultOutputDelimiter[] = { " " } ;
static CHAR sDefaultInputDelimiters[] = { " \t\n" } ;
static CHAR sDefaultStringQuote[] = { "\"" } ;

static CHAR *sOutputDelimiter = sDefaultOutputDelimiter ;
static CHAR *sInputDelimiters = sDefaultInputDelimiters ;
static CHAR *sStringQuote = sDefaultStringQuote ;

void
vCsSetDataDelimiters(
    CHAR *sInDelimiters,
    CHAR *sOutDelimiter,
    CHAR *sStringDelimiter
) {
    sInputDelimiters = sInDelimiters ;
    sOutputDelimiter = sOutDelimiter ;
    sStringQuote = sStringDelimiter ;
}    

void
vCsSetDefaultDataDelimiters(
    void
) {
    vCsSetDataDelimiters( sDefaultInputDelimiters, 
        sDefaultOutputDelimiter, sDefaultStringQuote ) ;
}


#ifdef PRIVATE_PROLOG
***********************************************************************
*-  Name: vCsFreeStringLists - free all string list data items
***********************************************************************
*-  Description:
*
*       Searchs the data elements referenced by a configuration table
*       and deallocates any memory allocated for string lists
*       in preparation for these data items to be reallocated
*       from persistent storage (from a file).
*
***********************************************************************
#endif

static RETCODE
rCsFreeStringLists(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo
){
    CS_CONFIG_KEYWORD_INFO  *p ;
    RETCODE                 rc = CS_RETCODE_SUCCESS ;
    RETCODE                 rFinalRC = CS_RETCODE_SUCCESS ;
    /*
     * Traverse the entire table, deallocating all string list types.
     */
    for ( p = pKeyInfo ; p->sName != NULL ; p++ )  {
        switch ( _CS_KT( p->iType ) )  {
            case CS_KT_STRLIST :
            case CS_KT_STRLIST_VO :
            case CS_KT_STRLIST_U :  {
                CS_STR_LIST *pList = NULL ;
                rc  = rCsGetStructMemberPointerValue( pStruct, p, (void**) &pList ) ;
                if ( STATUS( rc ) > STATUS( rFinalRC ) ) {
                    rFinalRC = rc ;
                }
                if ( CS_SUCCESS( rc ) )  {
                    if ( pList != NULL ) {
                        vCsDestroyStrList( pList ) ;
                        rc = rCsSetStructMemberPointerValue( pStruct, p, NULL ) ;
                        if ( STATUS( rc ) > STATUS( rFinalRC ) ) {
                            rFinalRC = rc ;
                        }
                    }
                }
                break ;
            }
        }
    }
    return( rFinalRC ) ;
}


#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rCsUpdateStructFromStrList - Update structure from string list
**************************************************************************
*-  Description:
*
*       Using the specified configuration table as a guide and the contents
*       of the specified string list as the source of data, this function
*       parses and stores the values represented in the string list into
*       the specified structure.
*
**************************************************************************
#endif
 
RETCODE
rCsUpdateStructFromStrList(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo,
    CS_STR_LIST             *pStrList
) {
    RETCODE                 rStatus = CS_RETCODE_SUCCESS ;
    PARSED_STRING           *pParStr = pvCsAllocateOrDie( sizeof *pParStr ) ;
    const CHAR              *sKey ;
    const CHAR              *sValue ;

    vCsResetDuplicateKeywordFlags( pStruct, pKeyInfo ) ;
    rStatus = rCsFreeStringLists( pStruct, pKeyInfo ) ;
    if ( CS_SUCCESS( rStatus ) ) {
        vCsResetStrEquivIteration( pStrList ) ;
        while ( bCsIterateStrEquiv( pStrList, &sKey, &sValue ) ) {
            vCsExtendedParse( pParStr, sValue, sInputDelimiters, sStringQuote ) ;
            rStatus = rCsConfigureDataItem( pStruct, pKeyInfo, pParStr ) ;
            if ( !CS_SUCCESS( rStatus ) ) {
                break ;
            }
        }
        if ( CS_SUCCESS( rStatus ) ) {
            rStatus = rCsApplyConfigurationDefaults( pStruct, pKeyInfo ) ;
        }
    }
    vCsFreeOrNot( pParStr ) ;
    return( rStatus ) ;
}   

    
#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rCsUpdateStrListFromStruct - Update string list from structure
**************************************************************************
*-  Description:
*
*       Using the specified configuration table as a guide and the contents
*       of the structire as the source of data, this function creates a
*       text representation for each of the data items in the configuration
*       table and places it into the specified string list, overwriting
*       any existing representations for the same data items.  Other
*       data in the string list is not changed.
*
**************************************************************************
#endif

RETCODE
rCsUpdateStrListFromStruct(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo,
    CS_STR_LIST             *pStrList
) {
    CS_CONFIG_KEYWORD_INFO  *p ;
    int                     iType ;
    CS_SAFE_STR             *pSS = pCsSafeStrCreate( PARSED_STRING_MAX_LENGTH ) ;
    RETCODE                 rc = CS_RETCODE_SUCCESS ;

    for ( p = pKeyInfo ; p->sName != NULL ; p++ )  {
        iType = _CS_KT( p->iType ) ;
        vCsSafeStrClear( pSS ) ;
        switch ( iType )  {
            case CS_KT_BOOLEAN  :  {
                vCsSafeStrAppend( pSS, p->sName ) ;
                vCsSafeStrAppend( pSS, sOutputDelimiter ) ;
                if ( pvCsStructMemberValue( pStruct, p ) != 0 ) {
                    vCsSafeStrAppend( pSS, "TRUE" ) ;
                }
                else {
                    vCsSafeStrAppend( pSS, "FALSE" ) ;
                }
                vCsReplaceStrEquiv( pStrList, p->sName, sCsSafeStrGet( pSS ) ) ;
                break ;
            }
            case CS_KT_INTEGER :  {
                CHAR sTempVal[20] ;
                sprintf( sTempVal, "%ld", (LONGWORD) pvCsStructMemberValue( pStruct, p ) ) ;
                vCsSafeStrAppend( pSS, p->sName ) ;
                vCsSafeStrAppend( pSS, sOutputDelimiter ) ;
                vCsSafeStrAppend( pSS, sTempVal ) ;
                vCsReplaceStrEquiv( pStrList, p->sName, sCsSafeStrGet( pSS ) ) ;
                break ;
            }
            case CS_KT_STRING :  {
                CHAR *s ;
                rc = rCsGetStructMemberPointerValue( pStruct, p, (void**) &s ) ;
                if ( CS_SUCCESS( rc ) )  {
                    vCsSafeStrAppend( pSS, p->sName ) ;
                    vCsSafeStrAppend( pSS, sOutputDelimiter ) ;
                    vCsSafeStrAppend( pSS, sStringQuote ) ;
                    if ( s != NULL ) {
                        vCsSafeStrAppendQuoted( pSS, s, strlen( s ) ) ;
                    }
                    vCsSafeStrAppend( pSS, sStringQuote ) ;
                    vCsReplaceStrEquiv( pStrList, p->sName, sCsSafeStrGet( pSS ) ) ;
                }
                break ;
            }
            case CS_KT_STRLIST :
            case CS_KT_STRLIST_U :
            case CS_KT_STRLIST_VO :  {
                CS_STR_LIST *pList ;
                rc = rCsGetStructMemberPointerValue( pStruct, p, (void**) &pList ) ;
                if ( CS_SUCCESS( rc ) )  {
                    const CHAR  *sKey ;
                    const CHAR  *sVal ;
                    CHAR *sKeyName = sCsStrListName( pList ) ;
                    while ( bCsDeleteStrEquiv( pStrList, sKeyName ) ) {} ;
                    vCsResetStrEquivIteration( pList ) ;
                    while ( bCsIterateStrEquiv( pList, &sKey, &sVal ) ) {
                        vCsSafeStrClear( pSS ) ;
                        vCsSafeStrAppend( pSS, sKeyName ) ;
                        vCsSafeStrAppend( pSS, sOutputDelimiter ) ;
                        vCsSafeStrAppend( pSS, sStringQuote ) ;
                        if ( iType == CS_KT_STRLIST_VO ) {
                            vCsSafeStrAppendQuoted( pSS, sVal, strlen( sVal ) ) ;
                        }
                        else {
                            vCsSafeStrAppendQuoted( pSS, sKey, strlen( sKey ) ) ;
                            vCsSafeStrAppend( pSS, sStringQuote ) ;
                            vCsSafeStrAppend( pSS, sOutputDelimiter ) ;
                            vCsSafeStrAppend( pSS, sStringQuote ) ;
                            vCsSafeStrAppendQuoted( pSS, sVal, strlen( sVal ) ) ;
                        }
                        vCsSafeStrAppend( pSS, sStringQuote ) ;
                        vCsAppendStrEquiv( pStrList, sKeyName, sCsSafeStrGet( pSS ) ) ;
                        if ( bCsSafeStrTruncated( pSS ) )  {
                            rc = RETURN_CODE( CS_STATUS_FATAL, CS_REASON_INSUF_MEMORY ) ;
                            break ;
                        }    
                    }
                }
                break ;
            }
            case CS_KT_MAPPED : {
                vCsSafeStrAppend( pSS, p->sName ) ;
                vCsSafeStrAppend( pSS, sOutputDelimiter ) ;
                vCsSafeStrAppend( pSS, 
                    sCsMapValueToString( p->pMap, 
                        (LONGWORD) pvCsStructMemberValue( pStruct, p ), NULL ) ) ;
                vCsReplaceStrEquiv( pStrList, p->sName, sCsSafeStrGet( pSS ) ) ;                
                break ;
            }
            case CS_KT_STRUCT : {
                vCsSafeStrAppend( pSS, p->sName ) ;
                vCsSafeStrAppend( pSS, sOutputDelimiter ) ;
                rc = rCsSerializeStruct( pvCsGetStructMemberAddr( pStruct, p ), 
                    p->Default.vValue, pSS, p->iType ) ;
                vCsReplaceStrEquiv( pStrList, p->sName, sCsSafeStrGet( pSS ) ) ;
                break ;
            }
        }
        if ( CS_SUCCESS( rc ) ) {
            if ( bCsSafeStrTruncated( pSS ) )  {
                rc = RETURN_CODE( CS_STATUS_FATAL, CS_REASON_INSUF_MEMORY ) ;
            }
        }
        if ( !CS_SUCCESS( rc ) )  {
            break ;
        }
    }
    vCsFreeOrNot( pSS ) ;
    return( rc ) ;
}


#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rCsRestoreCfgStrList - Read string list from text file
**************************************************************************
*-  Description:
*
*       Reads a text file containing representations for data items and
*       places them into a string list in preparation for a call to
*       rCsUpdateStructFromStrList().
*
**************************************************************************
#endif

static CS_STR_LIST *
pCsRestoreCfgStrList(
    CHAR                    *sFileName
){
    CS_STR_LIST             *pList ;
    CS_FILE                 f ;
    RETCODE                 rStatus ;
    size_t                  stIoLength ;
    CHAR                    *sLine = NULL ;
    PARSED_STRING           *pParStr = NULL ;
    
    rStatus = rCsIoOpen( sFileName, Read|Text, CSIO_FILE, &f ) ;
    if ( !CS_SUCCESS( rStatus ) ) {
        return( NULL ) ;
    }
    pList = pCsCreateStrList( sFileName ) ;
    if ( pList == NULL ) {
        rCsIoClose( f ) ;
        return( NULL ) ;
    }
    sLine = (CHAR *) pvCsAllocateOrDie( PARSED_STRING_MAX_LENGTH ) ;
    pParStr = (PARSED_STRING *) pvCsAllocateOrDie( sizeof *pParStr ) ;
    while ( CS_SUCCESS( rStatus ) ) {
        rStatus = rCsIoRead( sLine, 1, PARSED_STRING_MAX_LENGTH-1, &stIoLength, f ) ;
        if ( ( stIoLength > 0 ) && ( sLine[stIoLength-1] == '\n' ) ) {
            sLine[stIoLength-1] = '\0' ;
        }
        if ( CS_SUCCESS( rStatus ) ) {
            vCsExtendedStringParse( pParStr, sLine, sInputDelimiters ) ;
            vCsAppendStrEquiv( pList, pParStr->sToken[0], sLine ) ;
        }
        else {
            if ( REASON( rStatus ) != CS_REASON_EOF ) {
                vCsDestroyStrList( pList ) ;
                pList = NULL ;
            }
        }
    }
    rCsIoClose( f ) ;
    vCsFreeOrNot( sLine ) ;
    vCsFreeOrNot( pParStr ) ;
    return( pList ) ;
}


#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: bCsFileExists - Determine if file exists
**************************************************************************
*-  Description:
*
*       Returns TRUE if the specified file can be opened for read access.
*
**************************************************************************
#endif

BOOLEAN
bCsFileExists(
    CHAR                    *sFileName
) {
    CS_FILE                 f ;
    RETCODE                 rStatus ;

    rStatus = rCsIoOpen( sFileName, Read, CSIO_FILE, &f ) ;
    if ( !CS_SUCCESS( rStatus ) ) {
        return( FALSE ) ;
    }
    rCsIoClose( f ) ;
    return( TRUE ) ;
}


#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: rCsRestoreCfgStrListWithBackup - Read string list from text file
*         with Backup
**************************************************************************
*-  Description:
*
*       Checks for the existence of the specified input file and if it
*       is not present checks for the existence of another file with the
*       same name and a ".new" suffix.  If this file is present, it is
*       renamed to the original name and rCsRestoreCfgStrList is called
*       to read the file.
*
**************************************************************************
#endif

static CS_STR_LIST *
pCsRestoreCfgStrListWithBackup(
    CHAR                    *sFileName
){
    CS_STR_LIST             *pList ;
    CHAR                    *sNewFileName ;

    if ( !bCsFileExists( sFileName ) ) {
        sNewFileName = pvCsAllocateOrDie( strlen( sFileName ) +
            sizeof _PFIO_NEW_SUFFIX ) ;
        strcpy( sNewFileName, sFileName ) ;
        strcat( sNewFileName, _PFIO_NEW_SUFFIX ) ;
        if ( bCsFileExists( sNewFileName ) ) {
            rCsIoRename( sNewFileName, sFileName ) ;
        }
        vCsFreeOrNot( sNewFileName ) ;
    }
    pList = pCsRestoreCfgStrList( sFileName ) ;
    return( pList ) ;
}


#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rCsPersistCfgStrList - Write string list to text file
**************************************************************************
*-  Description:
*
*       Writes a textual representation of the specified string list to
*       a text file with the specified name.
*
**************************************************************************
#endif

static RETCODE
rCsPersistCfgStrList(
    CHAR                    *sFileName,
    CS_STR_LIST             *pList
) {
    RETCODE                 rStatus ;
    CS_FILE                 f ;
    const                   CHAR  *sKey ;
    CHAR                    *sValue ;
    size_t                  stIoLength ;

    rStatus = rCsIoOpen( sFileName, Write|Text, CSIO_FILE, &f ) ;
    if ( !CS_SUCCESS( rStatus ) ) {
        return( rStatus ) ;
    }
    vCsResetStrEquivIteration( pList ) ;
    while ( bCsIterateStrEquiv( pList, &sKey, (const CHAR **)&sValue ) ) {
        rStatus = rCsIoWrite( sValue, 1, strlen( sValue ), &stIoLength, f ) ;
        if ( !CS_SUCCESS( rStatus ) ) {
            break ;
        }
        rStatus = rCsIoWrite( "\n", 1, strlen( "\n" ), &stIoLength, f ) ;
        if ( !CS_SUCCESS( rStatus ) ) {
            break ;
        }
    }
    rCsIoClose( f ) ;
    return( rStatus ) ;
}


#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name: rCsPersistCfgStrListWithBackup - Write string list to text file
**************************************************************************
*-  Description:
*
*       Calls rCsPersistCfgStrList to write the configuration string list
*       to a file with the specified name with ".new" appended.  When
*       the write is complete, any existing copy of the specified file
*       is renamed to the same name with ".old" appended.  The newly
*       created file with the ".new" suffix is renamed to the original
*       specified file name.
*
**************************************************************************
#endif

static RETCODE
rCsPersistCfgStrListWithBackup(
    CHAR                    *sFileName,
    CS_STR_LIST             *pList
) {
    RETCODE                 rStatus ;
    CHAR                    *sNewFileName ;

    sNewFileName = (CHAR *) pvCsAllocateOrDie( strlen( sFileName ) + 
        sizeof _PFIO_NEW_SUFFIX ) ;
    strcpy( sNewFileName, sFileName ) ;
    strcat( sNewFileName, _PFIO_NEW_SUFFIX ) ;

    rStatus = rCsPersistCfgStrList( sNewFileName, pList ) ;
    if ( CS_SUCCESS( rStatus ) ) {
        rCsIoRemove( sFileName ) ;
        rCsIoRename( sNewFileName, sFileName ) ;
    }
    vCsFreeOrNot( sNewFileName ) ;
    return( rStatus ) ;
}


#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: rCsPersistData - Persist data to a disk file
**************************************************************************
*-  Description:
*
*       Using the specified configuration table as a guide and the contents
*       of the status block as the source of data, this function creates a
*       text representation for each of the data items in the configuration
*       table and places it into a text file with the specified name.
*
**************************************************************************
#endif

RETCODE
rCsPersistData(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo,
    CHAR                    *sFileName
) {
    CS_STR_LIST             *pStrList ;
    RETCODE                 rStatus ;

    pStrList = pCsRestoreCfgStrListWithBackup( sFileName ) ;
    if ( pStrList == NULL ) {
        pStrList = pCsCreateStrList( sFileName ) ;
    }
    rStatus = rCsUpdateStrListFromStruct( pStruct, pKeyInfo, pStrList ) ;
    if ( CS_SUCCESS( rStatus ) )  {
        rStatus = rCsPersistCfgStrListWithBackup( sFileName, pStrList ) ;
    }
    vCsDestroyStrList( pStrList ) ;
    return( rStatus ) ;
}

    
#ifdef EXTERNAL_PROLOG
**************************************************************************
*-  Name: rCsRestoreData - Restore data from a disk file
**************************************************************************
*
*-  Description:
*
*       Using the specified configuration table as a guide and the contents
*       of the specified text file as the source of data, this function
*       updates the data items in the status block.
*
**************************************************************************
#endif

RETCODE
rCsRestoreData(
    void                    *pStruct,
    CS_CONFIG_KEYWORD_INFO  *pKeyInfo,
    CHAR                    *sFileName
) {
    CS_STR_LIST             *pStrList ;
    RETCODE                 rStatus ;
    RETCODE                 rFileStatus = CS_RETCODE_SUCCESS ;

    pStrList =  pCsRestoreCfgStrListWithBackup( sFileName ) ;
    if ( pStrList == NULL ) {
        rFileStatus = RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_FILE_NOT_FOUND ) ;
        pStrList = pCsCreateStrList( sFileName ) ;
    }
    rStatus = rCsUpdateStructFromStrList( pStruct, pKeyInfo, pStrList ) ;
    vCsDestroyStrList( pStrList ) ;
    if ( CS_SUCCESS( rStatus ) ) {
        rStatus = rFileStatus ;
    }
    return( rStatus ) ;
}
