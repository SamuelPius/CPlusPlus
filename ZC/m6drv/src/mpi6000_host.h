#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_host.h - MPI6000 driver host interface
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains prototypes for all external functions used
*   by the MPI6000 communication code.
*
*+  Revision History:
*       12-Oct-2004     M. Monaco       - Original code.
*
**************************************************************************
#endif

#ifndef mpi6000_host
#define mpi6000_host

void vSendMpi6000Bytes(
    void            *pvSB,
    void            *pvBuffer,
    UWORD           uwLength
) ;

void vSendConsoleBytes(
    void            *pvSB,
    CSOBJECT        csoConsole,
    void            *pvBuffer,
    UWORD           uwLength
) ;

void vSendClientBytes(
    void            *pvSB,
    void            *pvBuffer,
    UWORD           uwLength
) ;

void vSendDiagPortBytes(
    void            *pvSB,
    void            *pvBuffer,
    UWORD           uwLength
) ;

void vSendMaintPortBytes(
    void            *pvSB,
    void            *pvBuffer,
    UWORD           uwLength
) ;

void vSetMaintenancePortFlowControl(
    void            *pvSB,
    BOOLEAN         bFlowControlEnabled
) ;

ULONGWORD ulGetHostTime(
    void
) ;

void vRequestShutdown(
    void            *pvSB
) ;

#endif
