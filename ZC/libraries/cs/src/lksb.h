/* LKSB.H - Lock Status Block definitions. */

#define LOCK_VALBLK_SIZE 16         /* size of lock value block in chars */

typedef struct {
    unsigned short uwStatus  PACKED ;                   /* lock status */
    unsigned short reserved  PACKED ;                   /* reserved */
    unsigned long ulLockId  PACKED ;                    /* lock ID */
    char    pcLockValue[LOCK_VALBLK_SIZE]  PACKED ;     /* lock value block */
} LOCK_STATUS ;
