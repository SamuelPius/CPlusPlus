#ifdef INTERNAL_PROLOG 
***************************************************************************
*-  Name: rCsLowMHControl - message handler low level IO control
***************************************************************************
*   Copyright (c) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*    
*+  Calling Convention:
*       #include "cs.h"
*       #include "csintrnl.h"
*
*       RETCODE rCsLowMHControl (
*           IO_CONTROL *pIoControl,      /* IO IO control block          */
*           UWORD      uwFunctionCode,   /* I  control operation         */
*           ULONGWORD  ulArg,            /* I  event flag                */
*           void       *pvArg            /* IO used by set and get       */
*           ) ;
*
*-  Description:
*       This function is the low level common services control function
*       for message handler I/O.  The low order bit of the function code,
*       if on, denotes a "set" request, and if off, denotes a "get"
*       request.
*
*
*       FUNCTION                ulArg                   pvArg
*
*       CSIOCTL_LENGTH          n/a                     msg. length
*       CSIOCTL_PRIORITY        n/a                     priority
*       CSIOCTL_DEST            n/a                     dest id
*       CSIOCTL_SOURCE          n/a                     source id
*       CSIOCTL_SEQUENCE        n/a                     sequence
*       CSIOCTL_BLOCKING        n/a                     entry - on/off
*                                                       exit - prev state
*       CSIOCTL_TRAN_FILE       n/a                     entry - on/off
*                                                       exit - prev state
*       CSIOCTL_RESET           n/a                     n/a
*       CSIOCTL_MH_SHARED_MEM   n/a                     exit - ptr shr mem
*       CSIOCTL_TIME_STAMP      n/a                     CS_TIME_T *time stamp
*       CSIOCTL_SYSTEM_IPDA     n/a                     system Imp. Data
*       CSIOCTL_PROCESS_IPDA    n/a                     process Imp. Data
*       CSIOCTL_EVENT_NUMBER    n/a                     event number
*       CSIOCTL_RAW_DATA_MODE                           entry - on/off
*                                                       exit - prev state
*       CSIOCTL_FLOW_CONTROL                            entry - on/off
*                                                       exit - prev state
*
*-  Algorithm:
*       FOR any CSIOCTL Flag DO
*           Save current state.
*           IF set request THEN
*               If ON request THEN
*                   Set Flag on.
*               ELSE
*                   Set Flag off.
*               ENDIF.
*           ENDIF.
*           Copy saved state to pvArg.
*       ENDFOR.
*
*       FOR all other CSIOCTL function codes DO
*           If the request is set THEN
*               Set the appropriate MH info from pvArg.
*           ELSE
*               Copy the appropriate MH info to pvArg.
*           ENDIF.
*       ENDFOR.
*
*-  Implicit Inputs:
*       MH_IMPURE_DATA structure
*              
*-  Implicit Outputs:
*       MH_IMPURE_DATA structure
*              
*-  Return Values:
*       CS_STATUS_SUCCESS CS_REASON_UNSPECIFIED
*       Status and reason from rCsSetEvent and rCsClearEvent.
*       Previous state of flag or event.
*              
*-  Messages Generated:
*       None
*              
*+  External Calls Referenced:
*       None
*              
*-  Screens Displayed:
*       None
*              
*-  Database Tables Accessed:
*       None
*              
*-  System Dependencies:
*       None
*              
*-  Notes:
*       None
*
*+  Revision History:
*   
**************************************************************************
#endif

#include "cs.h"
#include "csintrnl.h"
#include "mhintrnl.h"

extern void vMhReceiveAst(void *) ;

/***********************************************************************
 *  Source file name, compile date and time stamp
 ***********************************************************************
 */
MODULE_ID;


/*
 * we can get rid of this macro later.  SDF
 * var must be an lvalue!
 */
#define IOCTL_FLAG(_n, _var)            \
    case CSIOCTL_DEC_FUNC(_n) : {       \
        if (bSet) {                     \
            if (ulArg) {                \
                _var = TRUE ;           \
            }                           \
            else {                      \
                _var = FALSE ;          \
            }                           \
        }                               \
        else  {                         \
            *((BOOLEAN *)pvArg) = _var ; \
        }                               \
        break ;                         \
    }

RETCODE
rCsLowMHControl (
    IO_CONTROL *pIoControl,             /* IO IO control block          */
    UWORD      uwFunctionCode,          /* I  control operation         */
    ULONGWORD  ulArg,                   /* I  event flag                */
    void       *pvArg                   /* IO used                      */   
){
    TASK_NTFCN_BLOCK *pTNB ;            /* -> TNB */
    DIST_LIST *pDistList ;              /* -> distribution list */
    BOOLEAN bSet ;
    MHIO_IMPURE_DATA *pImpureData ;
    RETCODE rRetCode = RETURN_CODE( CS_STATUS_SUCCESS,
                                    CS_REASON_UNSPECIFIED) ;

    /*********************************************************************
     * get the function action
     *********************************************************************
     */
    bSet = uwFunctionCode & 1 ;

    /*********************************************************************
     * set pointer to our data area
     *********************************************************************
     */
    pImpureData = pIoControl->pvProcessSpecificImpureData ;

    /*********************************************************************
     * process the requested function code
     *********************************************************************
     */
    switch (CSIOCTL_DEC_FUNC(uwFunctionCode)) {

        IOCTL_CASE( CSIOCTL_GUARANTEED,   /* invoke Tfm              */
                    UCHAR,
                    pImpureData->CurrentStatus.ucTFMType,
                    ulArg);

        IOCTL_FLAG( CSIOCTL_BLOCKING,   /* blocking                     */
                    pImpureData->FlagBlock) ;
 
        IOCTL_CASE( CSIOCTL_EVENT_NUMBER, /* event number               */
                    UWORD,
                    pImpureData->uwNtfcnEvent,
                    ulArg) ;

        IOCTL_FLAG( CSIOCTL_RAW_DATA_MODE,
            pImpureData->RawDataMode) ; 

        IOCTL_FLAG( CSIOCTL_FLOW_CONTROL,
            pImpureData->NonGuarFlow) ; 

        IOCTL_CASE( CSIOCTL_TRANSFER_COUNT, /* length                   */
                    UWORD,
                    pImpureData->CurrentStatus.uwMsgSize,
                    ulArg) ;
#if 0
/*
 * this is the correct code. there was a bug here where the type specified
 * was COUNT instead of PRIORITY.  unfortunately the sizes are different, and
 * if we change this now we'll not be storing the upper byte of the UWORD
 * which is the underlying type of COUNT.
 */
        IOCTL_CASE( CSIOCTL_PRIORITY,   /* priority                     */
                    PRIORITY,
                    pImpureData->CurrentStatus.Priority,
                    ulArg) ;
#endif
        case CSIOCTL_DEC_FUNC(CSIOCTL_PRIORITY):  {
            if (bSet)  {
                pImpureData->CurrentStatus.Priority = (PRIORITY)ulArg ;
            }
            else  {
                *((COUNT *)pvArg) = pImpureData->CurrentStatus.Priority ;
            }
            break ;
        }

        case CSIOCTL_DEC_FUNC(CSIOCTL_FILTER) : {   /* priority filter */
            if (bSet) {
                bSet = (ulArg < pImpureData->PriorityFilter) ;
                pImpureData->PriorityFilter =
                    (PRIORITY)ulArg ;   /* set new filter */
                if (bSet)  {            /* if filter was altered */
#if defined(VMS)
                    rRetCode = SERVSTAT_TO_RETCODE(
                        sys$dclast(vMhReceiveAst,pImpureData,0) ) ;
#else
                    vMhReceiveAst(pImpureData) ;
#endif
                }
            }
            else  {
                *((COUNT *)pvArg) = pImpureData->PriorityFilter ;
            }
            break ;
        }

        IOCTL_CASE( CSIOCTL_DEST,       /* dest                         */
                    DESTID,
                    pImpureData->CurrentStatus.DestId,
                    ulArg) ;

        IOCTL_CASE( CSIOCTL_SOURCE,     /* source                       */
                    DESTID,
                    pImpureData->CurrentStatus.SrcId,
                    ulArg) ;

        IOCTL_CASE( CSIOCTL_SEQUENCE,   /* sequence                     */
                    ULONGWORD,
                    pImpureData->CurrentStatus.ulSequence,
                    ulArg) ;

        IOCTL_CASE( CSIOCTL_TF_POSITION,   /* TF position of message  */
                    TF_POSITION,
                    pImpureData->MsgPosition,
                    ulArg) ;

        IOCTL_CASE( CSIOCTL_TF_FENCE_SEQ,   /* TF fence seq # */
                    ULONGWORD,
                    pImpureData->ulFence,
                    ulArg) ;

        case CSIOCTL_DEC_FUNC(CSIOCTL_SEND_FAIL):  {
            if (bSet)  {
                pImpureData->pFailDest = pvArg ;
                pImpureData->uwMaxFailDest = (UWORD)ulArg ;
            }
            else  {
                *((UWORD *)pvArg) = pImpureData->uwNumFailDest ;
            }
            break ;
        }

        case CSIOCTL_DEC_FUNC(CSIOCTL_TIME_STAMP):  {
            if (bSet)  {
                pImpureData->CurrentStatus.TimeStamp =
                    *((CS_TIME_T *)pvArg) ;
            }
            else  {
                *((CS_TIME_T *)pvArg) = pImpureData->CurrentStatus.TimeStamp ;
            }
            break ;
        }

        case CSIOCTL_DEC_FUNC(CSIOCTL_STATUS): {
            if (!bSet) {
                *((RETCODE *)pvArg) =
                    pImpureData->rLastReadStatus ;                        
            }
            break ;
        }

        case CSIOCTL_DEC_FUNC(CSIOCTL_MH_SHARED_MEM): {
            if (!bSet) {
               *((MH_SM_MAP **)pvArg) =
                            pImpureData->pMhSharedMem ; 
            }
            break ;
        }

        case CSIOCTL_DEC_FUNC(CSIOCTL_LINK_STATUS): {
            if (!bSet) {                        /* if this is a GET function */
                rRetCode = MH_DEST_LIST((DESTID)ulArg,pDistList) ;
                if (!CS_SUCCESS(rRetCode))  {
                    return(rRetCode) ;          /* if bad DEST ID */
                }
                if (pDistList->NtfcnQIndexes != 1)  {   /* not single dest. */
                    return(RETURN_CODE(CS_STATUS_ERROR,
                        CS_REASON_UNSPECIFIED)) ;   /* then error */
                }
                MH_GET_TNB(pDistList,1,pTNB) ;      /* get TNB pointer */
                *((BOOLEAN *)pvArg) =
                    (BOOLEAN)pTNB->uwStatus&MH_LINKSTAT_MASK ;
            }
            break ;
        }

        case CSIOCTL_DEC_FUNC(CSIOCTL_TASK_STATUS): {
            MH_GET_TNB(pImpureData->pMhTaskDistList,1,pTNB) ;
            if (!bSet) {                        /* if this is a GET function */
                *((UWORD *)pvArg) = pTNB->uwStatus ;    /* store status */
            }
            else  {                             /* a SET function */
                /*
                 * make sure a task cannot clobber the MH monitoring
                 * bits.
                 */
                pTNB->uwStatus = (pTNB->uwStatus & MH_MONITOR_MASK) |
                    ((UWORD)ulArg & (~MH_MONITOR_MASK)) ;
            }
            break ;
        }

        case CSIOCTL_DEC_FUNC(CSIOCTL_SYSTEM_IPDA): {
            if (!bSet) {
                *((void **)pvArg) = 
                    pIoControl->pvSystemSpecificImpureData ;
            }

            break ;
        }

        case CSIOCTL_DEC_FUNC(CSIOCTL_PROCESS_IPDA): {
            if (!bSet) {
                *((void **)pvArg) = 
                    pIoControl->pvProcessSpecificImpureData ;
            }

            break ;
        }

        case CSIOCTL_DEC_FUNC(CSIOCTL_RESET) : {
            pImpureData->CurrentStatus = pImpureData->DefaultStatus ;
            break ;
        }

        default:
            break ;                


    }

    return rRetCode ;

}
