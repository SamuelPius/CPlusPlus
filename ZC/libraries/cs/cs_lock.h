/* CS_LOCK.H - Common Service Lock definitions. */

#ifndef CS_LOCK_H_DEFINED
#define CS_LOCK_H_DEFINED

/*
 * CS_LOCKID - macro to call the ulCsReturnLockId function
 *             which returns the Lock ID portion of a lock
 *             status block.
 */
#define CS_LOCKID(_lksb) ( ulCsReturnLockId(_lksb) ) ;

#ifdef VMS
#include    <lckdef.h>      /* LCK$ definitions */

/* 
 * Flags arguments to rCsEnqueLock()
 */
#define     CS_LOCK_NOQUEUE LCK$M_NOQUEUE   /* do not queue lock */
#define     CS_LOCK_CONVERT LCK$M_CONVERT   /* convert lock */
/*
 * Lock modes to rCsEnqueLock().  use an enum 1) because these are not
 * bit fields, and 2) because the compiler will generate a warning if the mode
 * and flags arguments are reversed.
 */
enum _CS_LOCK_MODE {
    CS_LOCK_EXCLUSIVE=LCK$K_EXMODE,         /* exclusive lock */
    CS_LOCK_PROTECTED_READ=LCK$K_PRMODE,    /* protected read lock */
    CS_LOCK_NULL=LCK$K_NLMODE,              /* null lock */
    CS_LOCK_PROTECTED_WRITE=LCK$K_PWMODE,   /* protected write lock */
    CS_LOCK_CONCURRENT_READ=LCK$K_CRMODE,   /* concurrent read lock */
    CS_LOCK_CONCURRENT_WRITE=LCK$K_CWMODE   /* concurrent write lock */
} ;
typedef enum _CS_LOCK_MODE CS_LOCK_MODE ;
/*
 * Lock Status Block definitions
 */
#define LOCK_VALBLK_SIZE 16         /* size of lock value block in chars */

typedef struct {
    unsigned short uwStatus  PACKED ;                   /* lock status */
    unsigned short reserved  PACKED ;                   /* reserved */
    unsigned long ulLockId  PACKED ;                    /* lock ID */
    char    pcLockValue[LOCK_VALBLK_SIZE]  PACKED ;     /* lock value block */
} LOCK_STATUS ;

#endif   /* VMS */

#if defined(ARCS_POSIX_1) || defined(WNT) || defined(NOS)

#if defined(ARCS_POSIX_1)
#include <fcntl.h>
#endif

typedef struct  {
   int LockMode  PACKED ;
#if !defined(WNT)
    int fd  PACKED ;
#if !defined(NOS)
    struct flock LockInfo  PACKED ;
#endif
#else /* WNT */
    void *Handle PACKED ;               // HANDLE really is void *
#endif /* !WNT */
} LOCK_STATUS ;
/* 
 * flags.
 */
#define CS_LOCK_NOQUEUE     1           /* do not queue lock */
#define CS_LOCK_CONVERT     2           /* convert lock */
/*
 * modes.
 */
enum _CS_LOCK_MODE {
    _CS_LOCK_NONE,                      /* no lock (internal CS use) */
    CS_LOCK_EXCLUSIVE,                  /* exclusive lock */
    CS_LOCK_PROTECTED_READ,             /* protected read lock */
    CS_LOCK_NULL,                       /* null lock */
    CS_LOCK_PROTECTED_WRITE,            /* protected write lock */
    CS_LOCK_CONCURRENT_READ,            /* concurrent read lock */
    CS_LOCK_CONCURRENT_WRITE            /* concurrent write lock */
} ;
typedef enum _CS_LOCK_MODE CS_LOCK_MODE ;

#endif  /* defined(ARCS_POSIX_1) */

#endif              /* CS_LOCK_H_DEFINED */
