#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_bytestrings.c - MPI6000 ByteString functions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file implements a counted packet interface to an underlying
*       byte array.
*
*+  Revision History:
*       12-Oct-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"
#include "mpi6000_bytestrings.h"

BOOLEAN
bBsEnvironmentIsBigEndian(
    void
) {
    UWORD uwValue = 1 ;
    UCHAR ucValues[ 2 ] ;
    memcpy( ucValues, &uwValue, sizeof ucValues ) ;
    if ( ucValues[ 1 ] == 1 ) {
        return( TRUE ) ;
    }
    else {
        return( FALSE ) ;
    }
}

PRIVATE void 
vBsInitialize(
    ByteString  *bs,
    ULONGWORD    ulCapacity
) {
    bs->ulCapacity = ulCapacity ;
    bs->ulLength = 0 ;
    bs->ulOffset = 0 ;
    bs->bBigEndian = FALSE ;
    bs->bOverflowOccurred = FALSE ;
    bs->bEnvironmentIsBigEndian = bBsEnvironmentIsBigEndian() ;
    bs->pucBuffer = (UCHAR*) pvCsAllocateOrDie( ulCapacity ) ;
}

ByteString *
pBsCreateByteString( 
    ULONGWORD   ulCapacity
) {
    ByteString *bs = (ByteString*) pvCsAllocateOrDie( sizeof *bs ) ;
    vBsInitialize( bs, ulCapacity ) ;      
    return( bs ) ;   
}

void
vBsAttachToByteArray(
    ByteString  *bs,
    UCHAR       *pucExternalBuffer,
    ULONGWORD   ulCapacity,
    ULONGWORD   ulLength
) {
    bs->pucBuffer = pucExternalBuffer ;
    bs->ulCapacity = ulCapacity ;
    bs->ulLength = ulLength ;
    bs->ulOffset = 0 ;
    bs->bOverflowOccurred = FALSE ;
    bs->bEnvironmentIsBigEndian = bBsEnvironmentIsBigEndian() ;
    bs->bBigEndian = bs->bEnvironmentIsBigEndian ;
}

void
vBsAttachToByteString(
    ByteString  *bs,
    ByteString  *pbsSource,
    ULONGWORD   ulOffset,
    ULONGWORD   ulLength
) {
    if ( (ULONGWORD) ( ulOffset + ulLength ) > pbsSource->ulLength ) {
        bs->pucBuffer = pbsSource->pucBuffer ;
        bs->ulCapacity = 0 ;
        bs->ulLength = 0 ;
    }
    else {
        bs->pucBuffer = pbsSource->pucBuffer + ulOffset ;
        bs->ulCapacity = (ULONGWORD) ( pbsSource->ulCapacity - ulOffset ) ;
        bs->ulLength = ulLength ;
    }
    bs->bOverflowOccurred = FALSE ;
    bs->ulOffset = 0 ;
    bs->bBigEndian = pbsSource->bBigEndian ;
    bs->bEnvironmentIsBigEndian = bBsEnvironmentIsBigEndian() ;
}

void
vBsClone(
    ByteString  *bs,
    ByteString  *pbsSource
) {
    *bs = *pbsSource ;    
}

void
vBsSubString(
    ByteString  *bs,
    ByteString  *pbsSource
) {
    vBsAttachToByteString( bs, pbsSource, ulBsIndex( pbsSource ), 
        (ULONGWORD) ( ulBsLength( pbsSource ) - ulBsIndex( pbsSource ) ) ) ;
}

BOOLEAN
bBsCheckOverflow(
    ByteString *bs
) {
    if ( bs->bOverflowOccurred ) {
        bs->bOverflowOccurred= FALSE ;
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

UCHAR *
pucBsGetByteArray(
    ByteString *bs
) {
    return( bs->pucBuffer ) ;
}

UCHAR *
pucBsIndex(
    ByteString *bs
) {
    return( &bs->pucBuffer[ bs->ulOffset ] ) ;
}

void
vBsDestroyByteString(
    ByteString *bs
) {
    vCsFreeOrNot( bs->pucBuffer ) ;
    vCsFreeOrNot( bs ) ;
}

PRIVATE void
vBsAccessViolation(
    ByteString  *bs,
    ULONGWORD   ulOffset
) {
    CS_LPRINTF( "Attempt to access data beyond end of ByteString, offset = %lu.\n", ulOffset ) ;
    bs->bOverflowOccurred = TRUE ;
}

void
vBsClear(
    ByteString *bs
) {
    bs->ulLength = 0 ;
    bs->ulOffset = 0 ;
    bs->bOverflowOccurred = FALSE ;
}

void
vBsReset(
    ByteString *bs
) {
    bs->ulOffset = 0 ;
}

ULONGWORD
ulBsIndex(
    ByteString *bs
) {
    return( bs->ulOffset ) ;
}

void
vBsSetIndex(
    ByteString  *bs,
    ULONGWORD   ulIndex
) {
    if ( ulIndex <= bs->ulLength ) {
        bs->ulOffset = ulIndex ;
    }
    else {
        bs->ulOffset = bs->ulLength ;
    } 
}

ULONGWORD
ulBsLength(
    ByteString *bs
) {
    return( (UCHAR) bs->ulLength ) ;
}

ULONGWORD
ulBsBytesRemaining(
    ByteString *bs
) {
    if ( bs->ulLength >= bs->ulOffset ) {
        return( (ULONGWORD) ( bs->ulLength - bs->ulOffset ) ) ;
    }
    return( 0 ) ;
}

ULONGWORD
ulBsSpaceRemaining(
    ByteString *bs
) {
    if ( bs->ulCapacity >= bs->ulLength ) {
        return( (ULONGWORD) ( bs->ulCapacity - bs->ulLength ) ) ;
    }
    return( 0 ) ;
}

void
vBsSetLength(
    ByteString  *bs,
    ULONGWORD   ulNewLength
) {
    if ( ulNewLength > bs->ulCapacity ) {
        ulNewLength = bs->ulCapacity ;
        vBsAccessViolation( bs, ulNewLength ) ;
    }
    if ( ulNewLength > bs->ulLength ) {
        ULONGWORD i ;
        for ( i = bs->ulLength ; i < ulNewLength ; i++ ) {
            bs->pucBuffer[ i ] = 0 ;
        }
        bs->ulLength = ulNewLength ;
    }
    else {
        bs->ulLength = ulNewLength ;
        if ( bs->ulOffset > bs->ulLength ) {
            bs->ulOffset = bs->ulLength ;
        }
    }
}
     
ULONGWORD
ulBsCapacity(
    ByteString *bs
) {
    return( bs->ulCapacity ) ;
}

void
vBsSetBigEndian(
    ByteString *bs
) {
    bs->bBigEndian = TRUE ;
}

void
vBsSetLittleEndian(
    ByteString  *bs
) {
    bs->bBigEndian = FALSE ;
}

BOOLEAN
bBsIsBigEndian(
    ByteString  *bs
) {
    return( bs->bBigEndian ) ;
}

void 
vBsSetEndianness(
    ByteString  *bs,
    BOOLEAN     bBigEndian
) {
    bs->bBigEndian = bBigEndian ;
}

UCHAR
ucBsGetByteAt(
    ByteString  *bs,
    ULONGWORD   ucOffset
) {
    if ( ucOffset < bs->ulLength ) {
        return( bs->pucBuffer[ ucOffset ] ) ;
    }
    vBsAccessViolation( bs, ucOffset ) ;
    return( 0 ) ;
}

UCHAR
ucBsGetNextByte(
    ByteString  *bs
) {
    if ( bs->ulOffset < bs->ulLength ) {
        return( bs->pucBuffer[ bs->ulOffset++ ] ) ;
    }
    vBsAccessViolation( bs, bs->ulOffset ) ;
    return( 0 ) ;
}

void
vBsGetBytes(
    ByteString  *bs,
    ULONGWORD   ulByteCount,
    UCHAR       *pucDest
) {
    ULONGWORD i ;
    for ( i = 0 ; i < ulByteCount ; i++ ) {
        *pucDest = ucBsGetNextByte( bs ) ;
        pucDest++ ;
    }
}

BOOLEAN
bBsBytesAvailable(
    ByteString *bs,
    UCHAR *pucByte
) {
    if ( bs->ulOffset < bs->ulLength ) {
        *pucByte = bs->pucBuffer[ bs->ulOffset++ ] ;
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

void
vBsSetByteAt(
    ByteString  *bs,
    ULONGWORD   ulOffset,
    UCHAR       ucByte
) {
    if ( ulOffset < bs->ulLength ) {
        bs->pucBuffer[ ulOffset ] = ucByte ;
        return ;
    }
    vBsAccessViolation( bs, ulOffset ) ;    
}

void
vBsAppendByte(
    ByteString *bs,
    UCHAR ucByte
) {
    if ( bs->ulLength < bs->ulCapacity ) {
        bs->pucBuffer[ bs->ulLength++ ] = ucByte ;
        return ;
    }
    vBsAccessViolation( bs, bs->ulLength ) ;
}

void
vBsAppendBytes(
    ByteString  *bs,
    UCHAR       *pucBytes,
    ULONGWORD   ulByteCount
) {
    ULONGWORD i ;
    for ( i = 0 ; i < ulByteCount ; i++ ) {
        vBsAppendByte( bs, *pucBytes++ ) ;
    }
}

void
vBsSetBit(
    ByteString  *bs,
    ULONGWORD   ulBitOffset,
    BOOLEAN     bNewValue
) {
    UCHAR ucNewValue ;
    ULONGWORD ulByteOffset = ( ulBitOffset / 8 ) ;
    UCHAR ucMask = (UCHAR) ( 1 << ulBitOffset % 8 ) ;
    UCHAR ucOldValue = ucBsGetByteAt( bs, ulByteOffset ) ;
    if ( bNewValue == TRUE ) {
        ucNewValue = (UCHAR)( ucOldValue | ucMask ) ;
    }
    else {
        ucNewValue = (UCHAR) ( ucOldValue & ~ucMask ) ; 
    }
    vBsSetByteAt( bs, ulByteOffset, ucNewValue ) ;
}

BOOLEAN
bBsGetBit(
    ByteString  *bs,
    ULONGWORD   ulBitOffset
) {
    ULONGWORD ulByteOffset = (ULONGWORD) ( ulBitOffset / 8 ) ;
    UCHAR ucMask = (UCHAR) ( 1 << ulBitOffset % 8 ) ;
    if ( ( ucBsGetByteAt( bs, ulByteOffset ) & ucMask ) != 0 ) {
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

PRIVATE INT16
iConvertBitNumber(
    INT16       iFieldOffset,
    INT16       iFieldWidth,
    INT16       iBitNumber
) {
    INT16 iBitOffset = iFieldOffset + iFieldWidth - iBitNumber - 1 ;
    INT16 iByteOffset = iBitOffset / 8 ;
    INT16 iLeBitNumber = 7 - ( iBitOffset % 8 ) ;
    INT16 iLeBitOffset = ( iByteOffset * 8 ) + iLeBitNumber ;
    return( iLeBitOffset ) ;
}

ULONGWORD
ulBsGetBits(
    ByteString  *bs,
    ULONGWORD   ulBitOffset,
    UCHAR       ucLength
) {
    ULONGWORD   ulValue = 0 ;
    UCHAR       i ;

    for ( i = 0 ; i < ucLength ; i++ ) {
        ULONGWORD ulOffset ;
        if ( bBsIsBigEndian( bs ) ) {
            ulOffset = iConvertBitNumber( (INT16) ulBitOffset, (INT16) ucLength, i ) ;
        }
        else {
            ulOffset = ulBitOffset + i ;
        }
        if ( bBsGetBit( bs, ulOffset ) ) {
            ulValue = ulValue | ( 1 << i ) ;    
        }
    }
    return( ulValue ) ;
}

void
vBsSetBits(
    ByteString  *bs,
    ULONGWORD   ulBitOffset,
    UCHAR       ucLength,
    ULONGWORD   ulNewValue
) {
    UCHAR i ;
    for ( i = 0 ; i < ucLength ; i++ ) {
        ULONGWORD ulOffset ;
        if ( bBsIsBigEndian( bs ) ) {
            ulOffset = iConvertBitNumber( (INT16) ulBitOffset, (INT16) ucLength, i ) ;
        }
        else {
            ulOffset = ulBitOffset + i ;
        }
        if ( ( ulNewValue & ( 1 << i ) ) != 0 ) {
            vBsSetBit( bs, ulOffset, TRUE ) ;
        }
        else {
            vBsSetBit( bs, ulOffset, FALSE ) ;
        }
    }
}


void
vBsAppendInt16(
    ByteString *bs,
    UWORD uwData
) {
    if ( bs->bBigEndian ) {
        vBsAppendByte( bs, (UCHAR) ( uwData >> 8 ) ) ;
        vBsAppendByte( bs, (UCHAR) ( uwData & 0xFF ) ) ;
    }
    else {
        vBsAppendByte( bs, (UCHAR) ( uwData & 0xFF ) ) ;
        vBsAppendByte( bs, (UCHAR) ( uwData >> 8 ) ) ;
    }
}

UWORD
uwBsGetInt16At(
    ByteString *bs,
    UCHAR ucOffset
) {
    if ( ucOffset < bs->ulLength - 1 ) {
        UWORD uwResult ;
        if ( bs->bBigEndian ) {
            uwResult = (UWORD) ( ( ucBsGetByteAt( bs, ucOffset ) << 8  ) ) ;
            uwResult = (UWORD) ( uwResult | ucBsGetByteAt( bs, ucOffset + 1 ) ) ;
        }
        else {
            uwResult = (UWORD) ( ucBsGetByteAt( bs, ucOffset ) ) ;
            uwResult = (UWORD) ( uwResult | ( ucBsGetByteAt( bs, ucOffset + 1 ) << 8 ) ) ;
        }
        return( uwResult ) ;
    }
    vBsAccessViolation( bs, ucOffset ) ;
    return( 0 ) ;
}

void
vBsSetInt16At(
    ByteString *bs,
    UCHAR ucOffset,
    UWORD uwData
) {
    if ( ucOffset < bs->ulLength - 1 ) {
        if ( bs->bBigEndian ) {
            vBsSetByteAt( bs, ucOffset, (UCHAR) ( ( uwData >> 8 ) & 0xFF ) ) ;
            vBsSetByteAt( bs, ( ucOffset + 1 ), (UCHAR) ( uwData & 0xFF ) ) ;
        }
        else {
            vBsSetByteAt( bs, ucOffset, (UCHAR) ( uwData & 0xFF ) ) ;
            vBsSetByteAt( bs, ucOffset + 1, (UCHAR) ( ( uwData >> 8 ) & 0xFF ) ) ;
        }
        return ;
    }
    vBsAccessViolation( bs, ucOffset ) ;
    return ;
}
    
UWORD
uwBsGetNextInt16(
    ByteString *bs
) {
    UWORD uwResult ;
    if ( bs->bBigEndian ) {
        uwResult = (UWORD) ( ( ucBsGetNextByte( bs ) << 8  ) ) ;
        uwResult = (UWORD) ( uwResult | ucBsGetNextByte( bs ) ) ;
    }
    else {
        uwResult = (UWORD) ( ucBsGetNextByte( bs ) ) ;
        uwResult = (UWORD) ( uwResult | ( ucBsGetNextByte( bs ) << 8 ) ) ;
    }
    return( uwResult ) ;
}

void
vBsAppendInt32(
    ByteString *bs,
    ULONGWORD ulData
) {
    if ( bs->bBigEndian ) {
        vBsAppendByte( bs, (UCHAR) ( ( ulData >> 24 ) & 0xFF ) ) ;
        vBsAppendByte( bs, (UCHAR) ( ( ulData >> 16 ) & 0xFF ) ) ;
        vBsAppendByte( bs, (UCHAR) ( ( ulData >> 8  ) & 0xFF ) ) ;
        vBsAppendByte( bs, (UCHAR) (   ulData         & 0xFF ) ) ;
    }
    else {
        vBsAppendByte( bs, (UCHAR) (   ulData         & 0xFF ) ) ;
        vBsAppendByte( bs, (UCHAR) ( ( ulData >> 8  ) & 0xFF ) ) ;
        vBsAppendByte( bs, (UCHAR) ( ( ulData >> 16 ) & 0xFF ) ) ;
        vBsAppendByte( bs, (UCHAR) ( ( ulData >> 24 ) & 0xFF ) ) ;
    }
}

ULONGWORD
ulBsGetNextInt32(
    ByteString *bs
) {
    ULONGWORD ulResult ;
    if ( bs->bBigEndian ) {
        ulResult = ucBsGetNextByte( bs ) ;
        ulResult = ( ( ulResult << 8 ) | ucBsGetNextByte( bs ) ) ;
        ulResult = ( ( ulResult << 8 ) | ucBsGetNextByte( bs ) ) ;
        ulResult = ( ( ulResult << 8 ) | ucBsGetNextByte( bs ) ) ;
    }
    else {
        ULONGWORD ulTemp ;
        ulResult = ucBsGetNextByte( bs ) ;
        ulTemp = ucBsGetNextByte( bs ) ;
        ulResult = ( ulResult | ( ulTemp <<  8 ) ) ;
        ulTemp = ucBsGetNextByte( bs ) ;
        ulResult = ( ulResult | ( ulTemp << 16 ) ) ;
        ulTemp = ucBsGetNextByte( bs ) ;
        ulResult = ( ulResult | ( ulTemp << 24 ) ) ;
    }
    return( ulResult ) ;
}

void
vBsGetStringAt(
    ByteString *bs,
    UCHAR ucOffset,
    UCHAR ucLength,
    CHAR *pDest
) {
    UCHAR i ;
    for ( i = 0 ; i < ucLength ; i++ ) {
        pDest[ i ] = ucBsGetByteAt( bs, i + ucOffset ) ;
    }
    pDest[ ucLength ] = 0 ;
}

void
vBsGetNextString(
    ByteString *bs,
    UCHAR ucLength,
    CHAR *pDest
) {
    UCHAR i ;
    for ( i = 0 ; i < ucLength ; i++ ) {
        pDest[ i ] = ucBsGetNextByte( bs ) ;
    }
    pDest[ ucLength ] = 0 ;
}

void
vBsAppendByteString(
    ByteString *bs,
    ByteString *bs2
) {
    UCHAR i ;
    if ( ( bs->ulLength + bs2->ulLength ) < bs->ulCapacity ) {
        for ( i = 0 ; i < bs2->ulLength ; i++ ) {
            bs->pucBuffer[ bs->ulLength++ ] = bs2->pucBuffer[ i ] ;
        }
        return ;
    }
    vBsAccessViolation( bs, (UCHAR) bs->ulCapacity ) ;
}

void
vBsAppendRemaining(
    ByteString *bs,
    ByteString *bs2
) {
    UCHAR ucCount ;
    UCHAR i ;
    if ( bs2->ulOffset < bs2->ulLength ) {
        ucCount = (UCHAR) ( bs2->ulLength - bs2->ulOffset ) ;
        for ( i = 0 ; i < ucCount ; i++ ) {
            vBsAppendByte( bs, ucBsGetNextByte( bs2 ) ) ;
        }
    }
}

UCHAR
ucHexValue(
    CHAR c
) {
    if ( ( c >= '0' ) && ( c <= '9' ) ) {
        return( (UCHAR) ( c - '0' ) ) ;
    }
    else if ( ( c >= 'A' ) && ( c <= 'F' ) ) {
        return( (UCHAR) ( c - 'A' + 10 ) ) ;
    }
    else if ( ( c >= 'a' ) && ( c <= 'f' ) ) {
        return( (UCHAR) ( c - 'a' + 10 ) ) ;
    }
    return( 0 ) ;    
}

void
vBsAppendHexString(
    ByteString  *bs,
    CHAR        *sHex
) {
    CHAR        c ;
    CHAR        *p = sHex ;
    UCHAR       ucTemp = 0 ;
    BOOLEAN     bFirstNybble = TRUE ;
    
    while ( ( c = *p++ ) != 0 ) {
        if ( bFirstNybble ) {
            bFirstNybble = FALSE ;    
            ucTemp = ucHexValue( c ) ;
        }
        else {
            bFirstNybble = TRUE ;
            ucTemp = (UCHAR) ( ( ucTemp << 4 ) + ucHexValue( c ) ) ;
            vBsAppendByte( bs, ucTemp ) ;
        }
    }
}

void
vBsCopyTo(
    ByteString *bs,
    UCHAR *pucByteArray,
    INT16 iMaxBytes
) {
    ULONGWORD i ;
    UCHAR *p = &bs->pucBuffer[ bs->ulOffset ] ;
    for ( i = bs->ulOffset ; i < bs->ulLength ; i++ ) {
        if ( --iMaxBytes < 0 ) return ;     // TODO: Some kind of error indication?
        *pucByteArray++ = *p++ ;
    }
}


/* this existing CSAPI function is not public, maybe it should be */
void vCSAPIHexToLog(
    UCHAR   *pucData,
    size_t  stLen
) ;

void
vBsAnnotate(
    ByteString *bs
) {
    vCSAPIHexToLog( bs->pucBuffer, (size_t) bs->ulLength ) ;
}
