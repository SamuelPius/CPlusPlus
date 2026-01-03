#ifdef FILE_PROLOG
**************************************************************************
*-  File: csmapval.c - string to value mapping functions
**************************************************************************
*   Copyright (c) 1991 - 2003 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains functions to map integer values to strings and
*       vice versa.
*
*+  Contents:
*
*
*+  Revision History:
*       28-Dec-2002     M. Monaco       - Original code.
*
***********************************************************************
#endif

#include "cs.h"
#include "csstreqv.h"


#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: rCsMapStringToValue - return equivalent string for value
***********************************************************************
*-  Description:
*
*       Searches the specified string to value mapping table for the
*       value corresponding to the specified string.  If found, that
*       value is returned.  If not found, but the specified string
*       begins with a decimal digit, the string is converted to a
*       number and returned.
*
***********************************************************************
#endif

RETCODE
rCsMapStringToValue(
    CS_VALUE_MAP            *pValueMap,
    CHAR                    *sEquiv,
    LONGWORD                *plValue
) {
    CS_VALUE_MAP            *pMap ;
    CHAR                    c ;

    for ( pMap = pValueMap ; pMap->sValue != NULL ; pMap++ ) {
        if ( bCsStrMatch( pMap->sValue, sEquiv ) ) {
            *plValue = pMap->lValue ;
            return( RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED ) ) ;
        }
    }
    c = *sEquiv ;
    if ( ( c >= '0' ) && ( c <= '9' ) ) {
        *plValue = strtol( sEquiv, NULL, 0 ) ;
        return( RETURN_CODE( CS_STATUS_SUCCESS, CS_CONFIG_DID_NOT_FIND_KEYWORD ) ) ;
    }
    return( RETURN_CODE( CS_STATUS_ERROR, CS_CONFIG_DID_NOT_FIND_KEYWORD ) ) ;
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: rCsMapValueToString - return equivalent value for string
***********************************************************************
*-  Description:
*
*       Searches the specified string to value mapping table for the
*       string corresponding to the specified value.  If found, that
*       string is returned.  If not found the value is converted to
*       an ASCII decimal string and that string is returned.
*
***********************************************************************
#endif

RETCODE
rCsMapValueToString(
    CS_VALUE_MAP            *pValueMap,
    LONGWORD                lValue,
    CHAR                    **psEquiv
) {
    CS_VALUE_MAP            *pMap ;
    static CHAR             sDefault[20] ;

    for ( pMap = pValueMap ; pMap->sValue != NULL ; pMap++ ) {
        if ( pMap->lValue == lValue ) {
            *psEquiv = pMap->sValue ;
            return( RETURN_CODE( CS_STATUS_SUCCESS, CS_REASON_UNSPECIFIED ) ) ;
        }
    }
    sprintf( sDefault, "%ld", lValue ) ;
    *psEquiv = sDefault ;
    return( RETURN_CODE( CS_STATUS_ERROR, CS_CONFIG_DID_NOT_FIND_KEYWORD ) ) ;
}

#ifdef EXTERNAL_PROLOG
***********************************************************************
*-  Name: sCsMapValueToString - return equivalent value for string
***********************************************************************
*-  Description:
*
*       Provides an alternate signature for the rCsMapValueToString()
*       function.
*
***********************************************************************
#endif

CHAR *
sCsMapValueToString(
    CS_VALUE_MAP            *pValueMap,
    LONGWORD                lValue,
    RETCODE                 *pRetCode
) {
    RETCODE                 rc ;
    CHAR                    *s ;

    rc = rCsMapValueToString( pValueMap, lValue, &s ) ;
    if ( pRetCode != NULL ) {
        *pRetCode = rc ;
    }
    return( s ) ;
}

