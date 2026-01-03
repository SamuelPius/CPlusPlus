#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_TagConfiguration.h - MPI6000 external definitions
**************************************************************************
*   Copyright (c) 2005 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains definitions for symbols exported by the
*   mpi6000_tagconfiguration.c module.
*
*+  Revision History:
*       26-Apr-2005     M. Monaco       - original code.
*
**************************************************************************
#endif

#ifndef _mpi6000_tagconfiguration
#define _mpi6000_tagconfiguration

#include "mpi6000_msgs.h"

typedef enum {
    TCC_SetTdmParameters                                = 0x0000,
    TCC_GetTdmParameters                                = 0x0001,
    TCC_SetAsynchronousResponseAppendData               = 0x0002,
    TCC_GetAsynchronousResponseAppendData               = 0x0003,
  
    TCC_SetTestTagControl                               = 0x0004,
    TCC_GetTestTagControl                               = 0x0005,
    TCC_SetTagCommandMode                               = 0x0006,
    TCC_GetTagCommandMode                               = 0x0007,
    TCC_SetTransactionConfiguration                     = 0x0008,
    TCC_GetTransactionConfiguration                     = 0x0009,
    TCC_SetTransactionStateMachine                      = 0x000A,
    TCC_GetTransactionStateMachine                      = 0x000B,
    TCC_SetTxBuffer                                     = 0x000C,
    TCC_GetTxBuffer                                     = 0x000D,
    TCC_SetEnDecCommandMode                             = 0x000E,
    TCC_GetEnDecCommandMode                             = 0x000F,
    TCC_GetTagInterfaceStatus                           = 0x0010,
    
    TCC_SetDutyCycle                                    = 0x0018,
    TCC_GetDutyCycle                                    = 0x0019,
    
    TCC_RunCheckTag                                     = 0x0025,
    
    TCC_SetIagLocalWindowTimeout                        = 0x0026,
    TCC_GetIagLocalWindowTimeout                        = 0x0027,

    TCC_SetAntennaMux                                   = 0x0026,
    TCC_GetAntennaMux                                   = 0x0027,
    
    TCC_SetIagSlot                                      = 0x0030,
    TCC_GetIagSlot                                      = 0x0031,

    TCC_SetMasterSlaveMode                              = 0x0045,
    TCC_GetMasterSlaveMode                              = 0x0046,

    TCC_SetProtocolSlot                                 = 0x004B,
    TCC_GetProtocolSlot                                 = 0x004C
} TagTransactionConfigurationCommand ;

typedef enum {
    TCR_SynchronousCommandComplete                      = 0x8800,
    TCR_AsynchronousCommandComplete                     = 0x4800,
    TCR_AsynchronousCommandInProgress                   = 0x4801
} TagTransactionConfigurationResponse ;


/**************************************************************************************************
 *
 * Set TDM Parameters
 *
 **************************************************************************************************/

typedef struct {
    BOOLEAN     bTdmSlave ;
    BOOLEAN     bTdmMaster ;
    BOOLEAN     bGpsSlaveEnable ;
    BOOLEAN     bGpsMasterEnable ;
    UWORD       uwSynchronizationPeriod ;
    UWORD       uwTransactionDuration ;
    UWORD       uwTransactionDelay ;
    UCHAR       ucSlaveSelectCount ;
} SetTdmParametersCommand ;

BS_BITSTREAM_INFO *pSetTdmParametersCommand( void ) ;

/**************************************************************************************************
 *
 * Get TDM Parameters Response
 *
 **************************************************************************************************/

typedef struct {
    BOOLEAN     bTdmSlave ;
    BOOLEAN     bTdmMaster ;
    BOOLEAN     bGpsSlaveEnable ;
    BOOLEAN     bGpsMasterEnable ;
    UWORD       uwSynchronizationPeriod ;
    UWORD       uwTransactionDuration ;
    UWORD       uwTransactionDelay ;
    UCHAR       ucSlaveSelectCount ;
} GetTdmParametersResponse ;

BS_BITSTREAM_INFO *pGetTdmParametersResponse( void ) ;

/**************************************************************************************************
 *
 * Set Asynchronous Response Append Data
 *
 **************************************************************************************************/

typedef struct {
    BOOLEAN     bAppendDataControl ;
} SetAsynchronousResponseAppendData ;

BS_BITSTREAM_INFO *pSetAsynchronousResponseAppendData( void ) ;

/**************************************************************************************************
 *
 * Get Asynchronous Response Append Data
 *
 **************************************************************************************************/

typedef struct {
    BOOLEAN     bAppendDataControl ;
} GetAsynchronousResponseAppendData ;

BS_BITSTREAM_INFO *pGetAsynchronousResponseAppendData( void ) ;

/**************************************************************************************************
 *
 * Set Transaction Configuration
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucConfigurationId ;
    UCHAR       ucProtocolId ;
    ULONGWORD   ulPreprocessingTime ;
    ULONGWORD   ulDownlinkSlotTime ;
    ULONGWORD   ulUplinkSlotTime ;
    ULONGWORD   ulPostprocessingTime ;
    BOOLEAN     bDownlinkRfEnable ;
    BOOLEAN     bUplinkRfEnable ;
    UCHAR       ucConfigurationReference ;
    UCHAR       ucProtocolReference ;
} SetTransConfigCommand ;

BS_BITSTREAM_INFO *pSetTransactionConfigurationCommand( void ) ;

/**************************************************************************************************
 *
 * Get Transaction Configuration Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucConfigurationId ;
    UCHAR       ucProtocolId ;
} GetTransactionConfigurationCommand ;

BS_BITSTREAM_INFO *pGetTransactionConfigurationCommand( void ) ;

/**************************************************************************************************
 *
 * Get Transaction Configuration Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucConfigurationId ;
    UCHAR       ucProtocolId ;
    ULONGWORD   ulPreprocessingTime ;
    ULONGWORD   ulDownlinkSlotTime ;
    ULONGWORD   ulUplinkSlotTime ;
    ULONGWORD   ulPostprocessingTime ;
    BOOLEAN     bDownlinkRfEnable ;
    BOOLEAN     bUplinkRfEnable ;
    UCHAR       ucConfigurationReference ;
    UCHAR       ucProtocolReference ;
} GetTransactionConfigurationResponse ;

BS_BITSTREAM_INFO *pGetTransactionConfigurationResponse( void ) ;

/**************************************************************************************************
 *
 * Set Transaction State Machine
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSlotNumber ;
    UCHAR       ucConfigurationId ;
    UCHAR       ucProtocolId ;
    BOOLEAN     bRfEnable ;
    BOOLEAN     bTestTagEnable ;
    UCHAR       ucAntennaNumber ;
    UCHAR       ucTxBufferNumber ;
} SetTransactionStateMachine ;

BS_BITSTREAM_INFO *pSetTransactionStateMachine( void ) ;

/**************************************************************************************************
 *
 * Get Transaction State Machine
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSlotNumber ;
    UCHAR       ucConfigurationId ;
    UCHAR       ucProtocolId ;
    BOOLEAN     bRfEnable ;
    BOOLEAN     bTestTagEnable ;
    UCHAR       ucAntennaNumber ;
    UCHAR       ucTxBufferNumber ;
} GetTransactionStateMachine ;

BS_BITSTREAM_INFO *pGetTransactionStateMachine( void ) ;

/**************************************************************************************************
 *
 * Set En/Dec Command Mode
 *
 **************************************************************************************************/

typedef struct {
    BOOLEAN     bSingleStepEnable ;
    BOOLEAN     bTdmEnable ;
    BOOLEAN     bStepLockEnable ;
} SetEnDecCommandMode ;

BS_BITSTREAM_INFO *pSetEnDecCommandMode( void ) ;

/**************************************************************************************************
 *
 * Get En/Dec Command Mode
 *
 **************************************************************************************************/

typedef struct {
    BOOLEAN     bSingleStepEnable ;
    BOOLEAN     bTdmEnable ;
    BOOLEAN     bStepLockEnable ;
} GetEnDecCommandMode ;

BS_BITSTREAM_INFO *pGetEnDecCommandMode( void ) ;

/**************************************************************************************************
 *
 * Get Tag Interface Status
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwModuleNumber ;
    UWORD       uwErrorNumber ;
} GetTagInterfaceStatusResponse ;

BS_BITSTREAM_INFO *pGetTagInterfaceStatusResponse( void ) ;

/**************************************************************************************************
 *
 * Set Duty Cycle
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucQualifier ;
    UCHAR       ucRxLength ;
    UCHAR       ucDutyCycle ;
} SetDutyCycleCommand ;

BS_BITSTREAM_INFO *pSetDutyCycleCommand( void ) ;

/**************************************************************************************************
 *
 * Tag Configuration
 *
 **************************************************************************************************/

typedef struct {
    ULONGWORD   ulPreprocessingTime ;
    ULONGWORD   ulDownlinkSlotTime ;
    ULONGWORD   ulUplinkSlotTime ;
    ULONGWORD   ulPostprocessingTime ;
    UCHAR       ucDownlinkRfEnable ;
    UCHAR       ucUplinkRfEnable ;
    UCHAR       ucConfigurationReference ;
    UCHAR       ucProtocolReference ;
} TagConfiguration ;

/**************************************************************************************************
 *
 * State Machine Slot Configuration
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucConfigurationId ;
    UCHAR       ucProtocolId ;
    UCHAR       ucRfEnable ;
    UCHAR       ucTestTagEnable ;
    UCHAR       ucAntennaNumber ;
    UCHAR       ucTxBufferNumber ;
} StateMachineConfiguration ;

/**************************************************************************************************
 *
 * Tag Transaction Configuration
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucTdmSlave ;
    UCHAR       ucTdmMaster ;
    UCHAR       ucGpsEnable ;
    UCHAR       ucActualTdmSlave ;
    UCHAR       ucActualTdmMaster ;
    UWORD       uwSynchronizationPeriod ;
    UWORD       uwTransactionDuration ;
    UWORD       uwTransactionDelay ;
    UCHAR       ucAppendDataControl ;
    TagConfiguration TagCfgs[ 16 ] ;
    StateMachineConfiguration Slots[ 8 ] ;    
    UCHAR       ucSingleStepEnable ;
    UCHAR       ucTdmEnable ;
    UCHAR       ucStepLockEnable ;    
} TagTransactionConfiguration ;


/**************************************************************************************************
 *
 * Run Check Tag Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
} RunCheckTagCommand ;

/**************************************************************************************************
 *
 * Set IAG Local Window Timeout Command
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwTimeoutWindow ;
} SetIagLocalWindowTimeoutCommand ;

/**************************************************************************************************
 *
 * Get IAG Local Window Timeout Response
 *
 **************************************************************************************************/

typedef struct {
    UWORD       uwTimeoutWindow ;
} GetIagLocalWindowTimeoutResponse ;

/**************************************************************************************************
 *
 * Set IAG Slot Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSlot ;
} SetIagSlotCommand ;

/**************************************************************************************************
 *
 * Get IAG Slot Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucSlot ;
} GetIagSlotResponse ;

/**************************************************************************************************
 *
 * Set Master/Slave Mode Command
 *
 **************************************************************************************************/

typedef struct {
    BOOLEAN     bSlave ;
    BOOLEAN     bMaster ;
    BOOLEAN     bGpsSecondary ;
    BOOLEAN     bGpsPrimary ;
    UCHAR       ucSlaveSelectCount ;
} SetMasterSlaveModeCommand ;

BS_BITSTREAM_INFO *pSetMasterSlaveModeCommand( void ) ;

/**************************************************************************************************
 *
 * Get Master/Slave Mode Response
 *
 **************************************************************************************************/

typedef struct {
    BOOLEAN     bSlave ;
    BOOLEAN     bMaster ;
    BOOLEAN     bGpsSecondary ;
    BOOLEAN     bGpsPrimary ;
    UCHAR       ucSlaveSelectCount ;
} GetMasterSlaveModeResponse ;

BS_BITSTREAM_INFO *pGetMasterSlaveModeResponse( void ) ;

/**************************************************************************************************
 *
 * Set Protocol Slot Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucSlot ;
} SetProtocolSlotCommand ;

/**************************************************************************************************
 *
 * Get Protocol Slot Command
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
} GetProtocolSlotCommand ;

/**************************************************************************************************
 *
 * Get Protocol Slot Response
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucProtocol ;
    UCHAR       ucSlot ;
} GetProtocolSlotResponse ;

/**************************************************************************************************
 *
 * Set Antenna Mux
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucNumberOfAntennas ;
} SetAntennaMuxCommand ;

/**************************************************************************************************
 *
 * Get Antenna Mux
 *
 **************************************************************************************************/

typedef struct {
    UCHAR       ucNumberOfAntennas ;
} GetAntennaMuxCommand ;



void vSendSetDutyCycleCommand(
    CommandInterface    *pCI,
    UCHAR               ucProtocol,
    UCHAR               ucQualifier,
    UCHAR               ucRxLength,
    UCHAR               ucDutyCycle
) ;

CHAR * sTagTransactionConfigurationCommand(
    CommandInterface    *pCI,
    TagTransactionConfigurationCommand eTCC
) ;

CHAR *sTagTransactionConfigurationResponse(
    TemporaryMemory *pMemory,
    TagTransactionConfigurationResponse eTCR
) ;

UWORD uwTagTransactionConfigurationGroupHandler(
    void                    *pvCGI,
    CommandMessageHeader    *pHdr,
    ByteString              *pbsData
) ;

#endif
