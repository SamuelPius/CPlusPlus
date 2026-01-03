/* CSEVTHAN.C - CS event handling routines. */

#include "cs.h"
#include "csintrnl.h"
#include <string.h>

extern CS_CVT *pCsCvt ;

#define NUM_EVENTS (CS_MAX_EVENT_NUMBER-CS_MIN_EVENT_NUMBER+1)
#define EI(x) ((x)-CS_MIN_EVENT_NUMBER)

void
vCsEventReset(
    void
){
    memset(pCsCvt->EventWaitMask,0,sizeof pCsCvt->EventWaitMask) ;
}

RETCODE
rCsEventInit(
    void
){
    if (pCsCvt->pEventBindings == NULL)  {
        pCsCvt->pEventBindings = CS_CALLOC((sizeof *pCsCvt->pEventBindings)*
            NUM_EVENTS) ;
        if (pCsCvt->pEventBindings == NULL)  {
            return(RETURN_CODE(CS_STATUS_ERROR,CS_REASON_INSUF_MEMORY)) ;
        }
        vCsEventReset() ;
    }
    return(CS_RETCODE_SUCCESS) ;
}

void
vCsEventEnableWait(
    UWORD   uwEvent
){
    __CS_EVENT_SET(pCsCvt->EventWaitMask,uwEvent) ;
}

void
vCsEventDisableWait(
    UWORD   uwEvent
){
    __CS_EVENT_CLR(pCsCvt->EventWaitMask,uwEvent) ;
}

void
vCsEventWaitRoutine(
    UWORD   uwEvent,
    RETCODE (*rRoutine)(void *),
    void    *pvParam
){
    pCsCvt->pEventBindings[EI(uwEvent)].rRoutine = rRoutine ;
    pCsCvt->pEventBindings[EI(uwEvent)].pvParam = pvParam ;
    vCsEventEnableWait(uwEvent) ;
}

RETCODE
rCsEventWaitAndDispatch(
    void
){
    int     i ;
    CS_EVENT_ROUTINE_BINDING *pEvent ;
    RETCODE rc = CS_RETCODE_SUCCESS ;

    while (CS_SUCCESS(rc))  {
        rc = rCsWaitEventsMaskP(pCsCvt->EventWaitMask) ;
        if (!CS_SUCCESS(rc))  {
            break ;
        }
        pEvent = pCsCvt->pEventBindings ;
        for (i=CS_MIN_EVENT_NUMBER ; i<=CS_MAX_EVENT_NUMBER ; i++,pEvent++)  {
            if (__CS_EVENT_ISSET(pCsCvt->EventWaitMask,i) &&
                (pEvent->rRoutine != NULL))  {
                rc = rCsClearEvent((UWORD)i) ; /* check out the event */
                if (REASON(rc) == CS_REASON_EVENT_WAS_SET)  {
                    rc = (*(pEvent->rRoutine))(pEvent->pvParam) ;
                }
                if (!CS_SUCCESS(rc))  {
                    break ;
                }
            }
        }
    }
    return(rc) ;
}
