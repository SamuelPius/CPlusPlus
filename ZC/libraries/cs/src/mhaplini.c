#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  rMhApplInit  --  Message Handler Application Initialization
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       #include    "cs.h"
*       #include    "mhintrnl.h"
*       #include    "mhnotify.h"
*+
*       RETCODE
*       rMhApplInit(
*           MHIO_IMPURE_DATA  *pMhGlobal            /* I  -> Mh impure data */
*       ) ;
*
*-  Description:
*       Performs basic initialization for the Message Handler client task.
*
*-  Algorithm:
*       Set rSts to CS_STATUS_SUCCESS:CS_REASON_UNSPECIFIED.
*       Set the following to refer to their associated global locations:
*               MhNtfcnInfo     pMhTaskDistList     ucMhAstReadFlag
*       CALL rCsGetEventNumber WITH uwNtfcnEvent in pMhGlobal.
*       Set rSts to the value returned from rCsGetEventNumber.
*       IF rSts is CS_STATUS_SUCCESS THEN
*           CALL MACRO MH_TASK_DIST WITH pMhTaskDistList from global memory
*               to get a pointer to the distribution list for this task.
*           CALL rMhInitNotify WITH pNtfcnInfo, vMhGetMsgAst and pointer to
*               the MH Impure Data area.
*           Set uwMhAstReadFlag in global memory to FALSE to it to indicate
*               not to read an incoming message.
*       ENDIF.
*       RETURN rSts.
*
*-  Implicit Inputs:
*       MH Impure Data  - the I/O impure data area for the Message Handler
*                           providing global data storage.
*
*-  Implicit Outputs:
*       MH Impure Data  - the I/O impure data area for the Message Handler
*                           providing global data storage.  The following
*                           global values are modified.
*                               MhNtfcnInfo:  filled in with incoming
*                                   notification event ID number and task
*                                   ID number for this task.
*                               pMhTaskDistList:  provides the address of
*                                   the first byte of task list associated
*                                   with this task.
*                               uwMhAstReadFlag:  set to false to indicate
*                                   the Message Handler, initially, does
*                                   NOT require the AST routine to read
*                                   incoming messages.

*-  Return Values:
*       CS_STATUS_SUCCESS:CS_REASON_UNSPECIFIED
*       CS_STATUS_SUCCESS:MH_INIT_PROCESS
*       return values from rCsGetEventNumber
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       rCsGetEventNumber
*       rCsMapMem
*       sCsGetTaskId -- via MH_TASK_DIST macro reference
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
*       o  The assumption is that the ARCS startup procedure will wait for
*               the process setting up MH shared memory to complete.
*               Then, this function assumes unavailable shared memory to
*               indicate this process is the above process.
*
*+  Revision History:
*
***************************************************************************
#endif /* end if of #ifdef EXTERNAL_PROLOG */

#define     MH_APPL_INIT
#include    "cs.h"
#include    "csintrnl.h"
#include    "mhintrnl.h"
#include    "mhnotify.h"
#include    <string.h>
#if defined(VMS)
/*
 * can you believe it, this is where sleep() is defined on VMS.
 */
#include    <signal.h>
#endif


/*
 *  Source file name, compile date & time stamp.
 */
MODULE_ID ;
#define CompId  MH

FILE *GpMhMonitor ;
DESTID GMyDestId ;
TASK_NTFCN_BLOCK *GpMyTNB ;
DIST_LIST *GpMhTapDistList = NULL ;
static char GsMonFile[128] ;

void vMhReceiveAst(void *) ;
extern CS_CVT *pCsCvt ;

void
vMhMonitorOpen(
    void
){
    int     i ;

    for (i=0 ; i<50 ; i++)  {
        GpMhMonitor = fopen(GsMonFile,"w") ;
        if (GpMhMonitor != NULL)  {
            break ;
        }
#if defined(WNT)
        Sleep(100) ;
#else
        sleep(1) ;
#endif
    }
    if (GpMhMonitor != NULL)  {
        fprintf(GpMhMonitor,"%s T %u %s\n",
          sMhMonitorTime(),GpMyTNB->DestId,
            GpMyTNB->sDestName) ;
    }
    else  {
        CS_CLPRINTF("MH monitor open failed.") ;
    }
}

void
vMhMonitorReopen(
    void
){
    if (GpMhMonitor != NULL)  {
        fclose(GpMhMonitor) ;
    }
    vMhMonitorOpen() ;
}

char *
sMhMonitorTime(
    void
){
    static char TimeBuf[128] ;

#define _MH_TIME_FMT "%02d:%02d:%02d.%03d"

#if defined(WNT)
    SYSTEMTIME TimeNow ;

    GetLocalTime(&TimeNow) ;
    sprintf(TimeBuf,_MH_TIME_FMT,
        TimeNow.wHour,TimeNow.wMinute,TimeNow.wSecond,TimeNow.wMilliseconds) ;
#endif

#if defined(__QNX4__)

    struct tm tm ;
    struct timespec TimeNow ;
    clock_gettime(CLOCK_REALTIME,&TimeNow) ;
    tm = *localtime(&TimeNow.tv_sec) ;
    sprintf(TimeBuf,_MH_TIME_FMT,
        tm.tm_hour,tm.tm_min,tm.tm_sec,TimeNow.tv_nsec/1000000L) ;

#endif

    if (GpMyTNB->uwStatus & MH_MONITOR_REOPEN)  {
        GpMyTNB->uwStatus &= ~MH_MONITOR_REOPEN ;   /* clear the flag */
        /*
         * MonitorReopen is recursive on this routine, but it doesn't hurt
         * because we've already cleared the flag.
         */
        vMhMonitorReopen() ;
        if (GpMhMonitor == NULL)  {
            CS_LPRINTF("MH monitor reopen of %s failed\n",GsMonFile) ;
            exit(20) ;
        }
    }
    return(TimeBuf) ;
}

static RETCODE
rMhAcquireTaskLock(
    MHIO_IMPURE_DATA    *pMhGlobal,
    char *sTaskName,
    TASK_NTFCN_BLOCK    **ppTNB
){
    RETCODE rc ;
    char sTaskResource[128] ;
    LOCK_STATUS LockStatus ;            /* lock status block */
    DIST_LIST   *pMhTaskDistList = pMhGlobal->pMhTaskDistList ;

    if (CS_SUCCESS(rc=rMhGetDistInternal(
        pMhGlobal,
        sTaskName,
        &pMhTaskDistList
        )) ) {
        pMhGlobal->pMhTaskDistList = pMhTaskDistList ;
        if (!CS_SUCCESS(rc=MH_GET_TNB(pMhTaskDistList,1,(*ppTNB)))) {
            return rc ;
        }
    }
    else  {
        CS_LPRINTF("Unknown task (%s) in MH shared memory (%s)\n",
            sTaskName,pCsCvt->sMhSharedMemoryName) ;
        return(rc) ;
    }
    /*
     * if task is not multi-use, then attempt to acquire the appropriate
     * active task resource lock.
     */
    if (((*ppTNB)->uwStatus & MH_TNB_MULTI_USE) == 0)  {
        sprintf(sTaskResource,"AAT_%s_%s",      /* build the */
            pCsCvt->sMhSharedMemoryName,        /*  Arcs Active Task */
            sTaskName
        ) ;
        sCsStrToUpper(sTaskResource) ;          /* upcase it */
        rc = rCsEnqueLock(
            sTaskResource,                      /* resource name */
            &LockStatus,                        /* lock status block */
            CS_LOCK_EXCLUSIVE,                  /* lock mode */
            CS_LOCK_NOQUEUE,                    /* want it right now */
            1,                                  /* blocking request */
            0                                   /* event flag */
        ) ;
    }
    return(rc) ;
}

static RETCODE
rMhOpenTask(
    MHIO_IMPURE_DATA    *pMhGlobal,
    TASK_NTFCN_BLOCK    **ppTNB
){
    RETCODE rc ;
    char sTaskName[32] ;
    char *s ;
    int i ;

    strcpy(sTaskName,sCsGetTaskId()) ;      /* local copy of task name */
    if ((s=strchr(sTaskName,'*')) == NULL)  {   /* no wildcard in task name */
        rc = rMhAcquireTaskLock(pMhGlobal,sTaskName,ppTNB) ;
    }
    else  {
        /*
         * loop until we succeed, or run out of suffixes, or run out of
         * matching task names.
         */
        for (i=0 ; i < 10000 ; i++)  {
            sprintf(s,"%d",i) ;     /* insert new suffix */
            rc = rMhAcquireTaskLock(pMhGlobal,sTaskName,ppTNB) ;
            if (CS_SUCCESS(rc))  {          /* we made it ! */
                strcpy(sCsGetTaskId(),sTaskName) ;  /* update name */
                break ;
            }
            else if (REASON(rc) == MH_INVALID_DESTID)  {    /* no task! */
                break ;
            }
        }
    }
    return(rc) ;
}

RETCODE
rMhApplInit(
    MHIO_IMPURE_DATA    *pMhGlobal
)  {
    TASK_NTFCN_BLOCK    *pTNB ;
    RETCODE rc ;

    rc = rCsGetEventNumber( &pMhGlobal->uwNtfcnEvent ) ;

    if (CS_SUCCESS(rc))  {
        rc = rMhOpenTask(pMhGlobal,&pTNB) ;
    }

    if ( CS_SUCCESS(rc) )  {
        GMyDestId = pTNB->DestId ;
        GpMyTNB = pTNB ;                /* remember my TNB */
        rMhGetDistInternal(pMhGlobal,"__mhtap",&GpMhTapDistList) ;
        /*
         * worry about MH monitoring.
         */
        if (pTNB->uwStatus & MH_MONITOR_MASK)  {
            char *s = getenv("mh_queuemon") ;

            if (s != NULL)  {
                strcpy(GsMonFile,s) ;
                strcat(GsMonFile,pCsCvt->sTaskId) ;
                strcat(GsMonFile,".mh") ;
                vMhMonitorOpen() ;
            }
            if (GpMhMonitor == NULL)  {
                CS_LPRINTF("MH monitoring not enabled.\n") ;
            }
        }

        pMhGlobal->MhAstReadFlag = FALSE ; /* clear "ast does read" flag */

        rc = rMhInitNotify((MH_NOTIFY_INFO *)&pTNB->MhNtfcnInfo,
            vMhReceiveAst,pMhGlobal) ;
    } /* end if of if ( CS_SUCCESS(rc = rCsGetEventNumber( ... )) ) */

    if (!CS_SUCCESS(rc))  {
        if (REASON(rc) == CS_REASON_NOT_QUEUED)  {
            CS_LPRINTF("Task already active.\n") ;
        }
        else  {
            CS_LPRINTF("MH initialization failure: reason %u\n",
                REASON(rc)) ;
        }
    }
    return(rc) ;

} /* end of rMhApplInit () */


#ifdef PRIVATE_PROLOG
**************************************************************************
*-  Name:  vMhRecieveAst  --  Receive Message AST Routine
**************************************************************************
*
*-  Description:
*
*   Algorithm:
*
*-  Return Values:
*       None.
*
**************************************************************************
#endif

void
vMhReceiveAst(
    void *pvAstParameter
)  {
    MHIO_IMPURE_DATA    *pMhGlobal ;

    pMhGlobal = pvAstParameter ;            /* get pointer to impure area */
/*
 *  This is the "real" read message routine.
 */
    pMhGlobal->ucMsgPending = CS_FLAG_CLEAR ;

    if ( pMhGlobal->MhAstReadFlag )  {
#if defined(MH_SM_LOCK)
        rMhLockMhSharedMemory() ;   /* lock shared memory */
#endif
        if ( REASON(pMhGlobal->rLastReadStatus = rMhGetMsg( pMhGlobal )) !=
            MH_QUEUED_ENTRY_NOT_RETURNED )  {
            pMhGlobal->MhAstReadFlag    = CS_FLAG_CLEAR ;
            pMhGlobal->ucMsgPending     = CS_FLAG_SET ;
            rCsSetEvent( pMhGlobal->uwNtfcnEvent ) ;    /* set the flag */
        } /* end if of if ( CS_SUCCESS( = rMhGetMsg( pMhGlobal )) ) */
#if defined(MH_SM_LOCK)
        rMhUnlockMhSharedMemory() ; /* unlock shared memory */
#endif

    } /* end if of if ( pMhGlobal->MhAstReadFlag ) */

    if (pMhGlobal->FlagBlock)  {            /* if blocking I/O */
        rCsSetEvent( pMhGlobal->uwNtfcnEvent ) ;    /* set the flag */
    }

} /* end of vMhGetMsgAst () */
