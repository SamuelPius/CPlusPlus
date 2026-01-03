#ifdef LIKE_PROLOGS
prolog
#endif

#include "cs.h"
#include "csintrnl.h"
#include <string.h>

RETCODE
rCsWaitEventsMask(
    ULONGWORD   ulEventMask
){
    __CS_EVENT_T EventWaitMask[__CS_NEVA] ; /* mask of events to wait on */

    memset(EventWaitMask,0,sizeof EventWaitMask) ;
    EventWaitMask[0] = ulEventMask ;
    return(rCsDoWaitX(CS_MIN_EVENT_NUMBER,EventWaitMask)) ;    
}

RETCODE
rCsWaitEventsMaskP(
    __CS_EVENT_T *pEventMask
){
#if defined(VMS)

    return(SERVSTAT_TO_RETCODE(sys$wflor(CS_MIN_EVENT_NUMBER,*pEventMask))) ;

#else

    vCsUnixWaitEvents(pEventMask) ;
    return(CS_RETCODE_SUCCESS) ;

#endif

}

