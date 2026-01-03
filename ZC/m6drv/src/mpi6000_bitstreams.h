#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_bitstreams.h - BitStream definitions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for the ByteString type.
*
*+  Revision History:
*       29-May-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _bitstreams_h
#define _bitstreams_h

#include "mpi6000_bytestrings.h"

#define     BITSTREAM_NO_ERROR                  0
#define     BITSTREAM_SOURCE_UNDERFLOW          1
#define     BITSTREAM_DESTINATION_OVERFLOW      2
#define     BITSTREAM_FIELD_RANGE_ERROR         3
#define     BITSTREAM_BYTE_FIELD_MISALIGNED     4
#define     BITSTREAM_BYTE_FIELD_MISSIZED       5

#define _CS_OFFSETOF(t,m) \
    (((char *)&((((t *)0)->m)))-((char *)(((t *)0))))
 
struct _cs_bitstream_def  {
    char *sName ;                       /* keyword name */
    size_t stOffset ;                   /* offset from XXSB */
    int stSize ;                        /* size */
    int iStreamOffset ;
    int iWidth ;
} ;
typedef struct _cs_bitstream_def BS_BITSTREAM_INFO ;


#define BS_BITSTREAM_TABLE_BEGIN( x, len )  static BS_BITSTREAM_INFO x[] = { { #x, 0, (int) len, 0, 0 },

#define BS_BITFIELD( structType, name, member, bitoffset, bitwidth )  \
    { name, _CS_OFFSETOF(structType,member), sizeof ((structType*)NULL)->member, bitoffset, bitwidth }
    
#define BS_BITSTREAM_TABLE_END       { NULL } } ;


void vUnpackBitStream(
    BS_BITSTREAM_INFO   *pBitStreamDefinition,
    ByteString          *pbsStreamData,
    void                *pvDestStruct
) ;

INT16 iUnpackBitStream(
    BS_BITSTREAM_INFO   *pBitStreamDefinition,
    ByteString          *pbsStreamData,
    void                *pvDestStruct,
    size_t              stDestSize
) ;

void vDisplayBitStream(
    BS_BITSTREAM_INFO   *pBitStreamDefinition,
    ByteString          *pbsStreamData
) ;

void vDisplayStructure(
    BS_BITSTREAM_INFO   *pBitStreamDefinition,
    void                *pvStruct
) ;

void vPackBitStream(
    BS_BITSTREAM_INFO   *pBitStreamDefinition,
    ByteString          *pbsStreamData,
    void                *pvSourceStruct
) ;

INT16 iPackBitStream(
    BS_BITSTREAM_INFO   *pBitStreamDefinition,
    ByteString          *pbsStreamData,
    void                *pvSourceStruct,
    size_t              stSourceSize
) ;

#endif
