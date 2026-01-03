#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_DigitalIo.h - MPI6000 external definitions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for symbols exported by the
*   mpi6000_digitalio.c module.
*
*+  Revision History:
*       26-May-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_digitalio
#define _mpi6000_digitalio

#include "mpi6000_msgs.h"

typedef enum {
    DIC_SetRfControl                                    = 0x0006,
    DIC_GetRfControl                                    = 0x0007,
    DIC_SetExternalInterruptControl                     = 0x056D,
    DIC_GetExternalInterruptControl                     = 0x05AD,
} DigitalIoCommand ;

typedef enum {
    DIR_LightCurtainResponse                            = 0x8003
} DigitalIoResponse ;

CHAR *sDigitalIoCommand(
    TemporaryMemory *pMemory,
    DigitalIoCommand eDIC
) ;

UWORD uwDigitalIoGroupHandler(
    void                    *pvCGI,
    CommandMessageHeader    *pHdr,
    ByteString              *pbsData
) ;

CHAR *sDigitalIoResponse(
    TemporaryMemory *pMemory,
    DigitalIoResponse eDIR
) ;

/**************************************************************************************************
 *
 * Set RF Control Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucRfControl ;
} SetRfControlCommand ;

/**************************************************************************************************
 *
 * Get RF Control Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucRfControl ;
} GetRfControlResponse ;

/**************************************************************************************************
 *
 * Set External Interrupt Control Command
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwLeadTime ;
    UWORD       uwLagTime ;
    UCHAR       ucPolarity ;
    UCHAR       ucEventMode ;
} SetExternalInterruptControlCommand ;


#endif
