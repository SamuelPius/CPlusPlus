/* MHNOTIFY.H - Message handler notification definitions. */

#ifndef _MHNOTIFY_H_DEFINED
#define _MHNOTIFY_H_DEFINED

#include    "cs_types.h"                    /* CS type definitions */
#include    "csqueue.h"                     /* CS queueing definitions */

#if defined(ARCS_POSIX_1)
#include  <signal.h>
#include  <unistd.h>
#define   MH_NOTIFY_SIGNAL SIGUSR1
#endif

#if !defined(PACKED)
#define PACKED
#endif

typedef struct  {

#if defined(NOS)
    void        (*vNotifyRoutine)(void *)  PACKED ; /* -> notification routine */
    void        *pvNotifyParameter  PACKED ;    /* and it's parameter */
    ULONGWORD   ulTaskId  PACKED ;              /*  and task id */
#endif

#if defined(ARCS_POSIX_1)
    pid_t       ProcessId  PACKED ;
#define MHN_SIZE (sizeof (pid_t))
#endif /* ARCS_POSIX_1 */

#if defined(VMS)
    ULONGWORD   ulProcessId  PACKED ;           /* process ID */
    ULONGWORD   ulMbxUnit  PACKED ;             /* notification mbx unit # */
#define MHN_SIZE (2*(sizeof (ULONGWORD)))
#endif

#if defined(WNT)
    ULONGWORD   ulProcessId  PACKED ;           /* Process ID */
#define MHN_SIZE (sizeof (ULONGWORD))
#endif  /* WNT */

#if defined(QUEUE_ADDRESS_MODULUS) && !defined(VMS)
#if MHN_SIZE % QUEUE_ADDRESS_MODULUS
    UCHAR       pucPad[MHN_SIZE%QUEUE_ADDRESS_MODULUS]  PACKED ;
#endif
#endif

#undef MHN_SIZE

} MH_NOTIFY_INFO ;

RETCODE rMhInitNotify(MH_NOTIFY_INFO *,void (*)(void *),void *) ;
RETCODE rMhNotifyTask(MH_NOTIFY_INFO *) ;

#endif  /* _MHNOTIFY_H_DEFINED */
