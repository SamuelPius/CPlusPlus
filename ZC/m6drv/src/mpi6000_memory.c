#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_memory.c - MPI6000 memory management functions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file implements a collection of functions for allocating
*   temporary memory which is automatically deallocated.
*
*+  Revision History:
*       13-Dec-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "mpi6000_memory.h"

TemporaryMemory *
pInitializeTemporaryMemory( 
    UWORD uwSize
) {
    TemporaryMemory *p = pvCsAllocateOrDie( sizeof *p ) ;
    p->pcMemory = (char*) pvCsAllocateOrDie( (size_t) uwSize ) ;
    p->uwSize = uwSize ;
    p->uwHead = 0 ;
    return( p ) ;
}

char *
pcAllocateTemporaryMemory(
    TemporaryMemory *pMemory,
    UWORD uwSize
) {
    char *pcTempMem ;
//    CS_LPRINTF( "Memory Allocation: Head = %u, Size = %u. ", pMemory->uwHead, pMemory->uwSize ) ;
    if ( uwSize <= pMemory->uwSize ) {
        if ( ( pMemory->uwHead + uwSize ) > pMemory->uwSize ) {
            pMemory->uwHead = 0 ;
        }
        pcTempMem = &pMemory->pcMemory[ pMemory->uwHead ] ;
        pMemory->uwHead = (UWORD) ( pMemory->uwHead + uwSize ) ;
        return( pcTempMem ) ;        
    }
    CS_LPRINTF( "Temporary memory allocation request larger than buffer size.\n" ) ;
    return( NULL ) ;
}

CHAR *
sMapValueToString(
    CS_VALUE_MAP            *pValueMap,
    LONGWORD                lValue
) {
    CS_VALUE_MAP            *pMap ;

    for ( pMap = pValueMap ; pMap->sValue != NULL ; pMap++ ) {
        if ( pMap->lValue == lValue ) {
            return( pMap->sValue ) ;
        }
    }
    return( NULL ) ;
}


void
vInt32ToHex(
    char *pBuf,
    ULONGWORD ulValue
) {
    UCHAR i ;
    ULONGWORD ulMask = 0xF0000000 ;
    UWORD uwShift = 28 ;

    for ( i = 0 ; i < 8 ; i++ ) {
        char cDigit = (char) ( ( ulValue & ulMask ) >> uwShift ) ;
        if ( cDigit > 9 ) {
            pBuf[i] = (char) ( cDigit + 'A' ) ;
        }
        else {
            pBuf[i] = (char) ( cDigit + '0' ) ;
        }
        ulMask = (ULONGWORD) ( ulMask >> 4 ) ;
        uwShift = (UWORD) ( uwShift - 4 ) ;
    }
}


CHAR *
sFormatMappedValue(
    CS_VALUE_MAP            *pValueMap,
    LONGWORD                lValue,
    TemporaryMemory         *pMemory
) {
    static CHAR sEmptyString[ 1 ] = { 0 } ;
    CHAR *sNumericDisplay ;
    CHAR *sMappedName = sMapValueToString( pValueMap, lValue ) ;
    if ( sMappedName != NULL ) {
        return( sMappedName ) ;
    }
    sNumericDisplay = pcAllocateTemporaryMemory( pMemory, 32 /* more than enough, but a factor of 2 */ ) ;
    if ( sNumericDisplay != NULL ) {
        sprintf( sNumericDisplay, "0x%08lx", lValue ) ;
        return( sNumericDisplay ) ;
    }
    return( sEmptyString ) ;
}
