#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_DownloadableController.h - MPI6000 Downloadable Controller Group definitions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for symbols exported by the
*   mpi6000_downloadablecontroller.c module.
*
*+  Revision History:
*       27-Aug-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_downloadablecontroller
#define _mpi6000_downloadablecontroller

/*
 * Prerequisites
 */
#include "mpi6000_msgs.h"

typedef enum _DownloadableControllerCommand {
    DCC_GetApplicationStatus                            = 0x0000
} DownloadableControllerCommand ;


typedef enum _DownloadableControllerResponse {
    DCR_SynchronousCommandComplete                      = 0x8800
} DownloadableControllerResponse ;


/**************************************************************************************************
 *
 * Application Status Response
 *
 **************************************************************************************************/

typedef struct _GetApplicationStatusResponse {
    UWORD       uwModuleNumber ;
    UWORD       uwErrorNumber ;
} GetApplicationStatusResponse ;

CS_BITSTREAM_INFO *pGetApplicationStatusResponse( void ) ;

/*
 * Exported prototypes
 */

CHAR * sDownloadableControllerCommand(
    TemporaryMemory                 *pMemory,
    DownloadableControllerCommand   eDCC
) ;

CHAR *sDownloadableControllerResponse(
    TemporaryMemory                 *pMemory,
    DownloadableControllerResponse  eDCR
) ;

UWORD uwDownloadableControllerGroupInitializer(
    CommandGroupInterface   *pCGI
) ;

#endif
