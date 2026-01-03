#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_bytestrings.h - ByteString definitions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for the ByteString type.
*
*+  Revision History:
*       11-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _bytestrings_h
#define _bytestrings_h


typedef struct {
    ULONGWORD   ulCapacity ;
    ULONGWORD   ulLength ;
    ULONGWORD   ulOffset ;
    BOOLEAN     bBigEndian ;
    BOOLEAN     bOverflowOccurred ;
    BOOLEAN     bEnvironmentIsBigEndian ;
    UCHAR       *pucBuffer ;
} ByteString ;

ByteString *pBsCreateByteString( 
    ULONGWORD   ulCapacity
) ;

void vBsAttachToByteArray(
    ByteString  *bs,
    UCHAR       *pucExternalBuffer,
    ULONGWORD   ulCapacity,
    ULONGWORD   ulLength
) ;

void vBsAttachToByteString(
    ByteString  *bs,
    ByteString  *pbsSource,
    ULONGWORD   ulOffset,
    ULONGWORD   ulLength
) ;

void vBsClear(
    ByteString  *bs
) ;

ULONGWORD ulBsLength(
    ByteString  *bs
) ;

void vBsSetLength(
    ByteString  *bs,
    ULONGWORD   ulNewLength
) ;

ULONGWORD ulBsCapacity(
    ByteString  *bs
) ;

ULONGWORD ulBsBytesRemaining(
    ByteString  *bs
) ;

ULONGWORD ulBsSpaceRemaining(
    ByteString  *bs
) ;

void vBsSetBigEndian(
    ByteString  *bs
) ;

void vBsSetLittleEndian(
    ByteString  *bs
) ;

BOOLEAN bBsIsBigEndian(
    ByteString  *bs
) ;

void vBsSetEndianness(
    ByteString  *bs,
    BOOLEAN     bBigEndian
) ;

void vBsReset(
    ByteString  *bs
) ;

ULONGWORD ulBsIndex(
    ByteString  *bs
) ;

void vBsSetIndex(
    ByteString  *bs,
    ULONGWORD   ulIndex
) ;

UCHAR *pucBsIndex(
    ByteString  *bs
) ;

BOOLEAN bBsCheckOverflow(
    ByteString  *bs
) ;

void vBsClone(
    ByteString  *bs,
    ByteString  *pbsSource
) ;

void vBsSubString(
    ByteString  *bs,
    ByteString  *pbsSource
) ;

UCHAR *pucBsGetByteArray(
    ByteString  *bs
) ;

UCHAR ucBsGetByteAt(
    ByteString  *bs,
    ULONGWORD   ulOffset
) ;

void vBsSetByteAt(
    ByteString  *bs,
    ULONGWORD   ulOffset,
    UCHAR       ucByte
) ;

void vBsAppendByte(
    ByteString  *bs,
    UCHAR       ucByte
) ;

void vBsAppendBytes(
    ByteString  *bs,
    UCHAR       *pucBytes,
    ULONGWORD   ulByteCount
) ;

void vBsSetBit(
    ByteString  *bs,
    ULONGWORD   ulBitOffset,
    BOOLEAN     bNewValue
) ;

BOOLEAN bBsGetBit(
    ByteString  *bs,
    ULONGWORD   ulBitOffset
) ;

ULONGWORD ulBsGetBits(
    ByteString  *bs,
    ULONGWORD   ulBitOffset,
    UCHAR       ucLength
) ;

void vBsSetBits(
    ByteString  *bs,
    ULONGWORD   ulBitOffset,
    UCHAR       ucLength,
    ULONGWORD   ulNewValue
) ;

UCHAR ucBsGetNextByte(
    ByteString  *bs
) ;

void vBsGetBytes(
    ByteString  *bs,
    ULONGWORD   ulByteCount,
    UCHAR       *pucDest
) ;

BOOLEAN bBsBytesAvailable(
    ByteString  *bs,
    UCHAR       *pucByte
) ;

void vBsAppendInt16(
    ByteString  *bs,
    UWORD       uwData
) ;

UWORD uwBsGetInt16At(
    ByteString  *bs,
    UCHAR       ucOffset
) ;

UWORD uwBsGetNextInt16(
    ByteString  *bs
) ;

void vBsSetInt16At(
    ByteString  *bs,
    UCHAR       ucOffset,
    UWORD       uwData
) ;

void vBsAppendInt32(
    ByteString  *bs,
    ULONGWORD   ulData
) ;

ULONGWORD ulBsGetNextInt32(
    ByteString  *bs
) ;

void vBsGetStringAt(
    ByteString  *bs,
    UCHAR       ucOffset,
    UCHAR       ucLength,
    CHAR        *pDest
) ;

void vBsGetNextString(
    ByteString  *bs,
    UCHAR       ucLength,
    CHAR        *pDest
) ;

void vBsAppendByteString(
    ByteString  *bs,
    ByteString  *bs2
) ;

void vBsAppendHexString(
    ByteString  *bs,
    CHAR        *sHex
) ;

void vBsCopyTo(
    ByteString  *bs,
    UCHAR       *pucByteArray,
    INT16       iMaxBytes
) ;

void vBsAppendRemaining(
    ByteString  *bs,
    ByteString  *bs2
) ;

void vBsAnnotate(
    ByteString  *bs
) ;


#endif
