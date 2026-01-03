#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_udptransport.h - MPI6000 UDP transport layer definitions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*+  Revision History:
*       02-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

ITransport *
pCreateUdpTransport(
    void                *pvClientSB,
    vDataProcessingFunc pvfSendBytes,
    vDataProcessingFunc pvfProcessMessage,
    vAuditIoFunc        pvfAuditIo,
    vDataProcessingFunc pvfOutOfBandHandler
) ;

