#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_ITransport.h - MPI6000 message transport layer definitions
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*       
*       This file contains the definition of the ITransport interface.
*
*+  Revision History:
*       20-Nov-2004     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _Itransport_h
#define _Itransport_h

#include "csapi.h"
#include "mpi6000_bytestrings.h"

/*
 * Functions with this signature are used for all transport data processing.
 */
typedef void (*vDataProcessingFunc)(
    void                *pvContext,
    ByteString          *pbsData
) ;

typedef void (*vAuditIoFunc)(
    void                *pvContext,
    UCHAR               ucSourceId,
    ByteString          *pbsData
) ;

/*
 * Transport package implementations return a pointer to this structure.
 */
typedef struct _ITransport {
    vDataProcessingFunc pvfProcessBytes ;       /* function that client should call to process incoming raw data */
    vDataProcessingFunc pvfSendMessage ;        /* function that client should call to send a message */
    vDataProcessingFunc pvfSendBytes ;          /* function that client should call to send raw bytes */
    void                *pvInternals ;          /* context pointer that client should use with above functions */
} ITransport ;

/*
 * ITransport implementations must implement this function to create and initialize
 * internal data structures and return a pointer to the ITransport object.
 */
ITransport *
pCreateTransport(
    void                *pvClientSB,            /* client context pointer */
    vDataProcessingFunc pvfSendBytes,           /* function that ITransport should call to write raw bytes */
    vDataProcessingFunc pvfProcessMessage,      /* function that ITransport should call to process a completed message */
    vAuditIoFunc        pvfAuditIo,             /* function that ITransport should call to audit I/O activity */
    vDataProcessingFunc pvfOutOfBandHandler     /* function that ITransport should call to process out-of-band messages */
) ;

#endif
