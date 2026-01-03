#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_stacks.h - Generic Stack function definitions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains the definitions of functions exported by the
*   object stack package.
*
*+  Revision History:
*       12-Aug-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_stacks
#define _mpi6000_stacks


typedef struct {
    UCHAR       ucCapacity ;
    UCHAR       ucCount ;
    void        *pvObjectList[ 1 ] ;
} ObjectStack ;


ObjectStack *pCreateObjectStack(
    UCHAR       ucCapacity
) ;

BOOLEAN bStackEmpty(
    ObjectStack *pStack
) ;

BOOLEAN bStackFull(
    ObjectStack *pStack
) ;

UCHAR ucObjectStackCount(
    ObjectStack *pStack
) ;

void *pvTopOfStack(
    ObjectStack *pStack
) ;

BOOLEAN bPopObject(
    ObjectStack *pStack,
    void        **ppvObject
) ;

void *pvPopObject(
    ObjectStack *pStack
) ;

BOOLEAN bPushObject(
    ObjectStack *pStack,
    void        *pvObject
) ;

#endif
