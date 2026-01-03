#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_faults.c - Generic hardware device fault processing functions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains functions which implement a generic multiple
*   hardware component fault reporting and tracking system.
*
*+  Revision History:
*       1-May-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#include "csapi.h"

#include "mpi6000_lists.h"
#include "mpi6000_faults.h"
#include "mpi6000_interface.h"

FaultManager *
pCreateFaultManager(
    UCHAR               ucMaxComponents,
    vHardwareEventFunc  pvfEventHandler,
    void                *pvHandlerContext
) {
    FaultManager *pMgr = (FaultManager *) pvCsAllocateOrDie( sizeof *pMgr ) ;
    pMgr->pHardwareComponents = pCreateObjectList( (INDEX_T) ucMaxComponents ) ;
    pMgr->pvfEventHandler = pvfEventHandler ;
    pMgr->pvContext = pvHandlerContext ;
    pMgr->bSuspendEventReports = FALSE ;
    return( pMgr ) ;
}

HardwareComponent *
pAddHardwareComponent(
    FaultManager        *pFaultManager,
    CHAR                *sName,
    UCHAR               ucReportedReason,
    UCHAR               ucSeverity
) {
    HardwareComponent *p = (HardwareComponent*) pvCsAllocateOrDie( sizeof *p ) ;
    p->sName = sName ;
    p->bOk = TRUE ;
    p->ulState = 0 ;
    p->ucSeverity = ucSeverity ;
    p->sFaultDescription = "" ;
    p->ucReportedReason = ucReportedReason ;
    p->ulReportTime = 0 ;
    if ( !bAddObjectToList( pFaultManager->pHardwareComponents, p ) ) {
        CS_LPRINTF( "Hardware Components list overflow.\n" ) ;
        vCsFreeOrNot( p ) ;
        return( NULL ) ;
    }
    p->pMgr = pFaultManager ;
    return( p ) ;
}

PRIVATE HardwareComponent *
pFindHardwareComponent(
    ObjectList          *pHardwareComponents,
    CHAR                *sComponentName
) {
    HardwareComponent   *p ;
    vResetListIterator( pHardwareComponents ) ;
    while ( bIterateList( pHardwareComponents, (void**) &p ) ) {
        if ( bCsStrMatch( p->sName, sComponentName ) ) {
            return( p ) ;
        }
    }
    CS_LPRINTF( "Hardware component %s not found.\n", sComponentName ) ;
    return( NULL ) ;
}

PRIVATE void
vRaiseEvent(
    HardwareComponent   *pComponent,
    HardwareEvent       eEvent
){
    FaultManager *pMgr = pComponent->pMgr ;
    pMgr->pvfEventHandler( pMgr->pvContext, eEvent, pComponent ) ;
}


BOOLEAN
bAllFaultsClear(
    FaultManager        *pFaultManager
) {
    HardwareComponent   *p ;
    vResetListIterator( pFaultManager->pHardwareComponents ) ;
    while ( bIterateList( pFaultManager->pHardwareComponents, (void**) &p ) ) {
        if ( !p->bOk ) {
            return( FALSE ) ;
        }
    }
    return( TRUE ) ;
}

void
vClearFault(
    HardwareComponent   *pComponent
) {
    if ( !pComponent->bOk ) {
        pComponent->bOk = TRUE ;
        pComponent->ulReportTime = ulGetCurrentTime() ;
        vRaiseEvent( pComponent, FaultCleared ) ;
        if ( bAllFaultsClear( pComponent->pMgr ) ) {
            vRaiseEvent( pComponent, LastFaultCleared ) ;
        }
    }
}

BOOLEAN
bClearFault(
    FaultManager        *pFaultManager,
    CHAR                *sComponentName
) {
    HardwareComponent   *p ;
    if ( ( p = pFindHardwareComponent( pFaultManager->pHardwareComponents, sComponentName ) ) != NULL ) {
        vClearFault( p ) ;
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

void 
vDeclareFault( 
    HardwareComponent   *pComponent
) {
    if ( pComponent->bOk ) {
        BOOLEAN bAllFaultsWereClear = bAllFaultsClear( pComponent->pMgr ) ;
        pComponent->bOk = FALSE ;
        pComponent->ulReportTime = ulGetCurrentTime() ;
        vRaiseEvent( pComponent, FaultDeclared ) ;
        if ( bAllFaultsWereClear ) {
            vRaiseEvent( pComponent, FirstFaultDeclared ) ;
        }
    }
}

BOOLEAN
bDeclareFault(
    FaultManager        *pFaultManager,
    CHAR                *sComponentName
) {
    HardwareComponent   *p ;
    if ( ( p = pFindHardwareComponent( pFaultManager->pHardwareComponents, sComponentName ) ) != NULL ) {
        vDeclareFault( p ) ;
        return( TRUE ) ;
    }
    return( FALSE ) ;
}

void
vSetFaultState(
    HardwareComponent   *pComponent,
    BOOLEAN             bFaultState
) {
    if ( bFaultState ) {
        vDeclareFault( pComponent ) ;
    }
    else {
        vClearFault( pComponent ) ;
    }    
}

BOOLEAN
bGetFaultState(
    HardwareComponent   *pComponent
) {
    return( pComponent->bOk ) ;
}

void
vClearAllFaults(
    FaultManager        *pFaultManager
) {
    HardwareComponent   *p ;
    pFaultManager->bSuspendEventReports = TRUE ;
    vResetListIterator( pFaultManager->pHardwareComponents ) ;
    while ( bIterateList( pFaultManager->pHardwareComponents, (void**) &p ) ) {
        vClearFault( p ) ;
    }
    pFaultManager->bSuspendEventReports = FALSE ;
}

void
vDisplayFaults(
    FaultManager        *pFaultManager
) {
    HardwareComponent   *p ;
    if ( !pFaultManager->bSuspendEventReports ) {
        CS_LPRINTF( "Hardware component state:\n" ) ;
        vResetListIterator( pFaultManager->pHardwareComponents ) ;
        while ( bIterateList( pFaultManager->pHardwareComponents, (void**) &p ) ) {
            CHAR *sState = "OK" ;
            if ( !p->bOk ) {
                sState = "Failed" ;
            }
            CS_LPRINTF( "  %-24s %3d %-8s %lu\n", p->sName, p->ucSeverity, sState, p->ulReportTime ) ;
        }
    }
}

HardwareComponent *
pHighestSeverityFault(
    FaultManager        *pFaultManager
) {
    HardwareComponent   *p ;
    HardwareComponent   *pMostSevere = NULL ;
    UCHAR ucHighestSeverity = 0 ;
    
    vResetListIterator( pFaultManager->pHardwareComponents ) ;
    while ( bIterateList( pFaultManager->pHardwareComponents, (void**) &p ) ) {
        if ( !p->bOk ) {
            if ( p->ucSeverity > ucHighestSeverity ) {
                pMostSevere = p ;
                ucHighestSeverity = pMostSevere->ucSeverity ;
            }
        }
    }
    return pMostSevere ;
}
