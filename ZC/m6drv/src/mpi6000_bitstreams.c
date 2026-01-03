#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_bitstreams.c - BitStream functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*       
*       This file contains functions which implement bit field packing
*   and unpacking on underlying ByteString datatypes.  
*
*+  Revision History:
*       29-May-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"
#include "mpi6000_bytestrings.h"
#include "mpi6000_memory.h"
#include "mpi6000_bitstreams.h"

PRIVATE ULONGWORD
ulGetStructMemberValue(
    void                    *pStruct,
    size_t                  stOffset,
    int                     iSize
) {
    ULONGWORD               ulValue = 0 ;
    void                    *pvValue = ((char *)pStruct)+ stOffset ;

    if ( iSize == sizeof (ULONGWORD))  {
        ulValue = *((LONGWORD *)pvValue) ;
    }
    else if ( iSize == sizeof (UWORD))  {
        ulValue = *((UWORD *)pvValue) ;
    }
    else if ( iSize == sizeof (UCHAR))  {
        ulValue = *((UCHAR *)pvValue) ;
    }
    return( ulValue ) ;
}

PRIVATE RETCODE 
rSetStructMemberValue(
    void                    *pStruct,
    size_t                  stOffset,
    int                     iSize,
    LONGWORD                lValue
) {
    void                    *pvValue = ((char *)pStruct)+ stOffset ;
    RETCODE                 rc = CS_RETCODE_SUCCESS ;

    if ( iSize == sizeof (LONGWORD) )  {
        *((LONGWORD *)pvValue) = lValue ;
    }
    else if ( iSize == sizeof (INT16) )  {
        *((INT16 *)pvValue) = (INT16) lValue ;
        if ( ( lValue > 65535L ) || ( lValue < -32768L ) ) {
            rc = RETURN_CODE( CS_STATUS_ERROR, CS_REASON_UNSPECIFIED ) ;
        }
    }
    else if ( iSize == sizeof (char) )  {
        *((char *)pvValue) = (char) lValue ;
        if ( ( lValue > 255 ) || ( lValue < -128 ) ) {
            rc = RETURN_CODE( CS_STATUS_FATAL, CS_REASON_UNSPECIFIED ) ;
        }
    }
    else  {
        rc = RETURN_CODE( CS_STATUS_FATAL, CS_REASON_UNSPECIFIED ) ;
    }
    return( rc ) ;
}

PRIVATE CHAR *
sBitStreamError(
    UCHAR               ucErrorCode
) {
    CHAR *sName ;
    
    CS_VALUE_MAP_BEGIN( mapBitStreamErrors )
        CS_VALUE_MAP( "BITSTREAM_NO_ERROR",                                 BITSTREAM_NO_ERROR ),
        CS_VALUE_MAP( "BITSTREAM_SOURCE_UNDERFLOW",                         BITSTREAM_SOURCE_UNDERFLOW ),
        CS_VALUE_MAP( "BITSTREAM_DESTINATION_OVERFLOW",                     BITSTREAM_DESTINATION_OVERFLOW ),
        CS_VALUE_MAP( "BITSTREAM_FIELD_RANGE_ERROR",                        BITSTREAM_FIELD_RANGE_ERROR ),
        CS_VALUE_MAP( "BITSTREAM_BYTE_FIELD_MISALIGNED",                    BITSTREAM_BYTE_FIELD_MISALIGNED ),
        CS_VALUE_MAP( "BITSTREAM_BYTE_FIELD_MISSIZED",                      BITSTREAM_BYTE_FIELD_MISSIZED ),
    CS_VALUE_MAP_END

    sName = sMapValueToString( mapBitStreamErrors, (LONGWORD) ucErrorCode ) ;
    if ( sName == NULL ) {
        sName = "Unknown" ;
    }    
    return( sName ) ;    
}

PRIVATE void
vReportBitStreamError(
    UCHAR               ucErrorCode,
    BS_BITSTREAM_INFO   *pBitStreamDescriptor,
    BS_BITSTREAM_INFO   *pFieldDescriptor,
    ByteString          *pbsDataSource
) {
    CS_LPRINTF( "%s error at index %ld during extraction of field \"%s\" in struct %s at stream offset %d for %d bits.\n",
        sBitStreamError( ucErrorCode ), 
        ulBsIndex( pbsDataSource) , pFieldDescriptor->sName, pBitStreamDescriptor->sName, 
        pFieldDescriptor->iStreamOffset, pFieldDescriptor->iWidth ) ;
}

PRIVATE ULONGWORD
ulUnpackBitField(
    BS_BITSTREAM_INFO   *p,
    ByteString          *pbsBitStream
) {
    ULONGWORD           ulReturnedValue ;
    INT16               iBitOffset = (INT16) ( ( ulBsIndex( pbsBitStream ) * 8 ) + p->iStreamOffset ) ;
    BOOLEAN             bIsBigEndian = bBsIsBigEndian( pbsBitStream ) ;
    
//    CS_LPRINTF( "Unpacking bit field %s at stream offset %d for %d bits, ByteString index is %d.\n",
//        p->sName, p->iStreamOffset, p->iWidth, ulBsIndex( pbsBitStream ) ) ;
    if ( p->iWidth < 0 ) {
        vBsSetBigEndian( pbsBitStream ) ;
        ulReturnedValue = ulBsGetBits( pbsBitStream, iBitOffset, (UCHAR) ( -p->iWidth ) ) ;
    }
    else {
        vBsSetLittleEndian( pbsBitStream ) ;
        ulReturnedValue = ulBsGetBits( pbsBitStream, iBitOffset, (UCHAR) p->iWidth ) ;
    }
    vBsSetEndianness( pbsBitStream, bIsBigEndian ) ;
    return( ulReturnedValue ) ;
}


void
vUnpackBitStream(
    BS_BITSTREAM_INFO   *pBitStreamDefinition,
    ByteString          *pbsStreamData,
    void                *pvDestStruct
) {
    BS_BITSTREAM_INFO   *p = pBitStreamDefinition ;
    RETCODE             rc ;
    ULONGWORD           ulStreamLength = p->stSize ;
    
//    CS_LPRINTF( "Unpacking bit stream %s, length = %d.\n", p->sName, p->stSize ) ;
    bBsCheckOverflow( pbsStreamData ) ;                                     /* reset overflow flag */
    for ( p = &pBitStreamDefinition[1] ; p->sName != NULL ; p++ ) {
        ULONGWORD ulValue = ulUnpackBitField( p, pbsStreamData ) ;
        if ( !bBsCheckOverflow( pbsStreamData ) ) {
            rc = rSetStructMemberValue( pvDestStruct, p->stOffset, p->stSize, ulValue ) ;
            if ( !CS_SUCCESS( rc ) ) {
                vReportBitStreamError( BITSTREAM_FIELD_RANGE_ERROR, pBitStreamDefinition, p, pbsStreamData ) ;            
            }
        }
        else {
            vReportBitStreamError( BITSTREAM_SOURCE_UNDERFLOW, pBitStreamDefinition, p, pbsStreamData ) ;
            return ;
        }
    }
    vBsSetIndex( pbsStreamData, (ULONGWORD) ( ulBsIndex( pbsStreamData ) + ulStreamLength ) ) ;
}

PRIVATE UCHAR
ucAbs(
    int num
) {
    if ( num < 0 ) {
        num = -num ;
    }
    return( (UCHAR) num ) ;
}

INT16
iUnpackBitStream(
    BS_BITSTREAM_INFO   *pBitStreamDefinition,
    ByteString          *pbsStreamData,
    void                *pvDestStruct,
    size_t              stDestSize
) {
    BS_BITSTREAM_INFO   *p = pBitStreamDefinition ;
    RETCODE             rc ;
    ULONGWORD           ulStreamLength = p->stSize ;
    
    bBsCheckOverflow( pbsStreamData ) ;                                                             /* reset overflow flag */
    for ( p = &pBitStreamDefinition[1] ; p->sName != NULL ; p++ ) {                                 /* Foreach bit field */
        if ( ucAbs( p->iWidth ) <= 32 ) {                                                           /* Width > 32 ==> byte array */
            ULONGWORD ulValue = ulUnpackBitField( p, pbsStreamData ) ;                              /* Get bit field from source */
            if ( !bBsCheckOverflow( pbsStreamData ) ) {                                             /* Check for underflow on source */
                if ( ( p->stOffset + p->stSize ) <= stDestSize ) {                                  /* Check for overflow on destination */
                    rc = rSetStructMemberValue( pvDestStruct, p->stOffset, p->stSize, ulValue ) ;   /* Assign bit field to struct member */
                    if ( !CS_SUCCESS( rc ) ) {                                                      /* Make sure bit field fits in member */
                        vReportBitStreamError( BITSTREAM_FIELD_RANGE_ERROR, pBitStreamDefinition,   /* Display error details to user */
                            p, pbsStreamData ) ;
                        return( BITSTREAM_FIELD_RANGE_ERROR ) ;                                     /* return bit field assignment error status */
                    }
                }
                else {
                    vReportBitStreamError( BITSTREAM_DESTINATION_OVERFLOW, pBitStreamDefinition,    /* Display error details to user */
                        p, pbsStreamData ) ;
                    return( BITSTREAM_DESTINATION_OVERFLOW ) ;
                }
            }
            else {                                                                                  /* Report underflow error */          
                vReportBitStreamError( BITSTREAM_SOURCE_UNDERFLOW, pBitStreamDefinition,            /* Display error details to user */
                    p, pbsStreamData ) ;
                return( BITSTREAM_SOURCE_UNDERFLOW ) ;                                              /* return source underflow error status */
            }
        }
        else {
            if ( ( p->iWidth > 0 ) && ( ( p->iWidth % 8 ) == 0 ) ) {                                /* Make sure width positive and a multiple of 8 */
                if ( ( p->iStreamOffset % 8 ) == 0 ) {                                              /* The stream offset of this field must be byte aligned */
                    UCHAR i ;
                    UCHAR ucBytes = (UCHAR) ( ucAbs( p->iWidth ) / 8 ) ;                            /* Calculate number of bytes to move */
                    UCHAR ucStartByte = (UCHAR) ( ( p->iStreamOffset / 8 ) +                        /* Source start byte */
                        ulBsIndex( pbsStreamData ) ) ;                                              /* + current offset in ByteString */
                    UCHAR *pDest = (UCHAR*) pvDestStruct ;                                          /* Destination starting address */
                    pDest += p->stOffset ;                                                          /* Destination member address */
                    for ( i = 0 ; i < ucBytes ; i++ ) {                                             /* Move bytes... */
                        if ( ( p->stOffset + i ) < stDestSize ) {                                   /* Check for overflow on destination */
                            *pDest++ = ucBsGetByteAt( pbsStreamData, ( ucStartByte + i ) ) ;        /* Assign destination byte */
                            if ( bBsCheckOverflow( pbsStreamData ) ) {                              /* Check for underflow on source */
                                vReportBitStreamError( BITSTREAM_SOURCE_UNDERFLOW,                  /* Display error details to user */
                                    pBitStreamDefinition, p, pbsStreamData ) ;
                                return( BITSTREAM_SOURCE_UNDERFLOW ) ;                              /* Return underflow error */
                            }
                        }
                        else {
                            vReportBitStreamError( BITSTREAM_DESTINATION_OVERFLOW,                  /* Display error details to user */
                                pBitStreamDefinition, p, pbsStreamData ) ;
                            return ( BITSTREAM_DESTINATION_OVERFLOW ) ;
                        }
                    }
                }
                else {
                    vReportBitStreamError( BITSTREAM_BYTE_FIELD_MISALIGNED,                         /* Display error details to user */
                        pBitStreamDefinition, p, pbsStreamData ) ;
                    return( BITSTREAM_BYTE_FIELD_MISALIGNED ) ;
                }
            }
            else {
                vReportBitStreamError( BITSTREAM_BYTE_FIELD_MISALIGNED,                             /* Display error details to user */
                    pBitStreamDefinition, p, pbsStreamData ) ;
                return( BITSTREAM_BYTE_FIELD_MISALIGNED ) ;
            }
        }
    }
    vBsSetIndex( pbsStreamData, (ULONGWORD) ( ulBsIndex( pbsStreamData ) + ulStreamLength ) ) ;     /* Move ByteString index past this BitStream */
    return( BITSTREAM_NO_ERROR ) ;
}

void
vDisplayBitStreamByteField(
    BS_BITSTREAM_INFO   *p,
    ByteString          *pbsStreamData
) {
    CHAR sBuffer[ 257 ] ;
    UCHAR i ;
    CHAR *pChar = sBuffer ;
    UCHAR ucBytes = (UCHAR) ( ucAbs( p->iWidth ) / 8 ) ;
    UCHAR ucStartByte = (UCHAR) ( ulBsIndex( pbsStreamData ) + ( p->iStreamOffset / 8 ) ) ; 
    for ( i = 0 ; i < ucBytes ; i++ ) {
        *pChar++ = ucBsGetByteAt( pbsStreamData, ( ucStartByte + i ) ) ; 
    }
    *pChar = 0 ;
    CS_LPRINTF( "    %-32s : %s\n", p->sName, sBuffer ) ;
}

void
vDisplayBitStream(
    BS_BITSTREAM_INFO   *pBitStreamDefinition,
    ByteString          *pbsStreamData
) {
    BS_BITSTREAM_INFO   *p ;
    ULONGWORD ulCurrentIndex = ulBsIndex( pbsStreamData ) ;
    for ( p = &pBitStreamDefinition[1] ; p->sName != NULL ; p++ ) {
        if ( ucAbs( p->iWidth ) <= 32 ) {
            CS_LPRINTF( "    %-32s : %lu\n", p->sName, ulUnpackBitField( p, pbsStreamData ) ) ;
        }
        else {
            vDisplayBitStreamByteField( p, pbsStreamData ) ;
        }
    }
    vBsSetIndex( pbsStreamData, ulCurrentIndex ) ;
}

/* this existing CSAPI function is not public, maybe it should be */
void vCSAPIHexToLog(
    UCHAR   *pucData,
    size_t  stLen
) ;


void
vDisplayStructureByteField(
    BS_BITSTREAM_INFO   *p,
    void                *pvStruct
) {
    CHAR sBuffer[ 257 ] ;
    UCHAR i ;
    UCHAR ucBytes = (UCHAR) ( ucAbs( p->iWidth ) / 8 ) ;
    CHAR *pChar = (CHAR*) pvStruct ;
    pChar += p->stOffset ; 
    for ( i = 0 ; i < ucBytes ; i++ ) {
        sBuffer[ i ] = *pChar++  ;
    }
    sBuffer[ ucBytes ] = 0 ;
    if ( p->iWidth > 0 ) {
        CS_LPRINTF( "    %-32s :\n", p->sName ) ;
        vCSAPIHexToLog( (UCHAR*) sBuffer, (size_t) ucBytes ) ;
    }
    else {
        CS_LPRINTF( "    %-32s : %s\n", p->sName, sBuffer ) ;
    }
}

void
vDisplayStructure(
    BS_BITSTREAM_INFO   *pBitStreamDefinition,
    void                *pvStruct
) {
    BS_BITSTREAM_INFO   *p ;
    
    for ( p = &pBitStreamDefinition[1] ; p->sName != NULL ; p++ ) {
        if ( ucAbs( p->iWidth ) <= 32 ) {
            ULONGWORD ulValue = ulGetStructMemberValue( pvStruct, p->stOffset, p->stSize ) ;
            CS_LPRINTF( "    %-32s : %lu\n", p->sName, ulValue ) ;
        }
        else {
            vDisplayStructureByteField( p, pvStruct ) ;
        }
    }
}

void
vPackBitStream(
    BS_BITSTREAM_INFO   *pBitStreamDefinition,
    ByteString          *pbsStreamData,
    void                *pvSourceStruct
) {
    BS_BITSTREAM_INFO   *p ;
    BOOLEAN             bIsBigEndian = bBsIsBigEndian( pbsStreamData ) ;
    vBsSetLength( pbsStreamData, (ULONGWORD) ( ulBsIndex( pbsStreamData ) + pBitStreamDefinition->stSize ) ) ;
    for ( p = &pBitStreamDefinition[1] ; p->sName != NULL ; p++ ) {
        ULONGWORD ulValue = ulGetStructMemberValue( pvSourceStruct, p->stOffset, p->stSize ) ;
        ULONGWORD ulBitOffset = (ULONGWORD) ( ( ulBsIndex( pbsStreamData ) * 8 ) + p->iStreamOffset ) ;
        if ( p->iWidth < 0 ) {
            vBsSetBigEndian( pbsStreamData ) ;
            vBsSetBits( pbsStreamData, ulBitOffset, (UCHAR)( -p->iWidth ), ulValue ) ;
        }
        else {
            vBsSetLittleEndian( pbsStreamData ) ;
            vBsSetBits( pbsStreamData, ulBitOffset, (UCHAR) p->iWidth, ulValue ) ;
        }
    }
    vBsSetEndianness( pbsStreamData, bIsBigEndian ) ;
}

INT16
iPackBitStream(
    BS_BITSTREAM_INFO   *pBitStreamDefinition,
    ByteString          *pbsStreamData,
    void                *pvSourceStruct,
    size_t              stSourceSize
) {
    BS_BITSTREAM_INFO   *p ;
    BOOLEAN             bIsBigEndian = bBsIsBigEndian( pbsStreamData ) ;
    vBsSetLength( pbsStreamData, (ULONGWORD) ( ulBsIndex( pbsStreamData ) + pBitStreamDefinition->stSize ) ) ;
    for ( p = &pBitStreamDefinition[1] ; p->sName != NULL ; p++ ) {
        if ( ucAbs( p->iWidth ) <= 32 ) {
            ULONGWORD ulValue = ulGetStructMemberValue( pvSourceStruct, p->stOffset, p->stSize ) ;
            ULONGWORD ulBitOffset = (ULONGWORD) ( ( ulBsIndex( pbsStreamData ) * 8 ) + p->iStreamOffset ) ;
            if ( p->iWidth < 0 ) {
                vBsSetBigEndian( pbsStreamData ) ;
                vBsSetBits( pbsStreamData, ulBitOffset, (UCHAR) (-p->iWidth), ulValue ) ;
            }
            else {
                vBsSetLittleEndian( pbsStreamData ) ;
                vBsSetBits( pbsStreamData, ulBitOffset, (UCHAR) p->iWidth, ulValue ) ;
            }
        }
        else {
            if ( ( p->iWidth > 0 ) && ( ( p->iWidth % 8 ) == 0 ) ) {                                /* Make sure width positive and a multiple of 8 */
                if ( ( p->iStreamOffset % 8 ) == 0 ) {                                              /* The stream offset of this field must be byte aligned */
                    UCHAR i ;
                    UCHAR ucBytes = (UCHAR) ( ucAbs( p->iWidth ) / 8 ) ;                            /* Calculate number of bytes to move */
                    UCHAR ucStartByte = (UCHAR) ( ( p->iStreamOffset / 8 ) +                        /* Source start byte */
                        ulBsIndex( pbsStreamData ) ) ;                                              /* + current offset in ByteString */
                    UCHAR *pSource = (UCHAR*) pvSourceStruct ;                                      /* Destination starting address */
                    pSource += p->stOffset ;                                                        /* Destination member address */
                    for ( i = 0 ; i < ucBytes ; i++ ) {                                             /* Move bytes... */
                        if ( ( p->stOffset + i ) < stSourceSize ) {                                 /* Check for overflow on destination */
                            vBsSetByteAt( pbsStreamData, (ULONGWORD) ( ucStartByte + i ), *pSource++ ) ;
                            if ( bBsCheckOverflow( pbsStreamData ) ) {                              /* Check for underflow on source */
                                vReportBitStreamError( BITSTREAM_DESTINATION_OVERFLOW,              /* Display error details to user */
                                    pBitStreamDefinition, p, pbsStreamData ) ;
                                return ( BITSTREAM_DESTINATION_OVERFLOW ) ;
                            }
                        }
                        else {
                            vReportBitStreamError( BITSTREAM_SOURCE_UNDERFLOW,                      /* Display error details to user */
                                pBitStreamDefinition, p, pbsStreamData ) ;
                            return ( BITSTREAM_SOURCE_UNDERFLOW ) ;
                        }
                    }
                }
                else {
                    vReportBitStreamError( BITSTREAM_BYTE_FIELD_MISALIGNED,                         /* Display error details to user */
                        pBitStreamDefinition, p, pbsStreamData ) ;
                    return( BITSTREAM_BYTE_FIELD_MISALIGNED ) ;
                }
            }
            else {
                vReportBitStreamError( BITSTREAM_BYTE_FIELD_MISALIGNED,                             /* Display error details to user */
                    pBitStreamDefinition, p, pbsStreamData ) ;
                return( BITSTREAM_BYTE_FIELD_MISALIGNED ) ;
            }
        }
    }
    vBsSetEndianness( pbsStreamData, bIsBigEndian ) ;
    return( BITSTREAM_NO_ERROR ) ;
}

