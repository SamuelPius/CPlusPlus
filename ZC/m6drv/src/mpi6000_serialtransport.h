#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_transport.h - MPI6000 serial transport layer definitions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains the prototype for the serial transport constructor.
*
*+  Revision History:
*       02-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

ITransport *
pCreateSerialTransport(
    void                 *pvClientSB,
    vDataProcessingFunc  pvfSendBytes,
    vDataProcessingFunc  pvfProcessMessage,
    vAuditIoFunc         pvfAuditIo,
    vDataProcessingFunc  pvfOutOfBandHandler
) ;

