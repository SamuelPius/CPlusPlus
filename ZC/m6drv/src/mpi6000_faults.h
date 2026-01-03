#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_faults.h - Generic hardware device fault processing definitions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for symbols exported by the
*   mpi6000_faults.c module.
*
*+  Revision History:
*       1-May-2005      M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_faults
#define _mpi6000_faults

#include "mpi6000_lists.h"

typedef enum {
    FaultDeclared,
    FaultCleared,
    FirstFaultDeclared,
    LastFaultCleared
} HardwareEvent ;

typedef struct _hardwareComponent {
    CHAR                *sName ;
    BOOLEAN             bOk ;
    UCHAR               ucReportedReason ;
    ULONGWORD           ulState ;
    CHAR                *sFaultDescription ;
    UCHAR               ucSeverity ;
    ULONGWORD           ulReportTime ;
    void                *pMgr ;
} HardwareComponent ;

/*
 * Functions with this signature are used to report hardware events.
 */
typedef void (*vHardwareEventFunc)(
    void                *pvContext,
    HardwareEvent       eHardwareEvent,
    HardwareComponent   *pChangedComponent
) ;

typedef struct _FaultManager {
    ObjectList          *pHardwareComponents ;
    vHardwareEventFunc  pvfEventHandler ;
    void                *pvContext ;
    BOOLEAN             bSuspendEventReports ;
} FaultManager ;


/*
 * Exported Prototypes
 */
 
FaultManager *pCreateFaultManager(
    UCHAR               ucMaxComponents,
    vHardwareEventFunc  pvfEventHandler,
    void                *pvHandlerContext
) ;

HardwareComponent *pAddHardwareComponent(
    FaultManager        *pFaultManager,
    CHAR                *sName,
    UCHAR               ucReportedReason,
    UCHAR               ucSeverity
) ;

BOOLEAN bAllFaultsClear(
    FaultManager        *pFaultManager
) ;

void vClearFault(
    HardwareComponent   *pComponent
) ;

BOOLEAN bClearFault(
    FaultManager        *pFaultManager,
    CHAR                *sComponentName
) ;

void vDeclareFault( 
    HardwareComponent   *pComponent
) ;

BOOLEAN bDeclareFault(
    FaultManager        *pFaultManager,
    CHAR                *sComponentName
) ;

BOOLEAN bGetFaultState(
    HardwareComponent   *pComponent
) ;

void vSetFaultState(
    HardwareComponent   *pComponent,
    BOOLEAN             bFaultState
) ;

void vClearAllFaults(
    FaultManager        *pFaultManager
) ;

void vDisplayFaults(
    FaultManager        *pFaultManager
) ;

HardwareComponent *pHighestSeverityFault(
    FaultManager        *pFaultManager
) ;

#endif
