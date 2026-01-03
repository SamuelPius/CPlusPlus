#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_memory.h - MPI6000 memory management definitions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains the definitions of functions exported by the
*   temporary memory management package.
*
*+  Revision History:
*       13-Dec-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_memory
#define _mpi6000_memory

#include "csapi.h"

typedef struct _tempMem {
    UWORD uwSize ;
    UWORD uwHead ;
    char *pcMemory ;
} TemporaryMemory ;

TemporaryMemory * pInitializeTemporaryMemory( 
    UWORD uwSize
) ;

char *pcAllocateTemporaryMemory(
    TemporaryMemory *pMemory,
    UWORD uwSize
) ;

CHAR *sMapValueToString(
    CS_VALUE_MAP            *pValueMap,
    LONGWORD                lValue
) ;

CHAR *sFormatMappedValue(
    CS_VALUE_MAP            *pValueMap,
    LONGWORD                lValue,
    TemporaryMemory         *pMemory
) ;

#endif
