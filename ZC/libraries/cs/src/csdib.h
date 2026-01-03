/* CSDIB.H - Device Information Block definitions */

/*
 * DIB - Device Information Block.
 *
 * Records information required to preform I/O functions to devices.
 */

struct device_information_block {
    IOPB    IOPB  PACKED ;                              /* I/O Parameter Block */
    UWORD   uwChannel  PACKED ;                         /* channel number */
#ifdef VMS
    UWORD   uwFlags  PACKED ;               /* flags */
#define IO_LAT_DEVICE   0x0001          /* device is a LAT. */
#define IO_TTY_DEVICE   0x0002                  /* device is a terminal */
#define IO_MBX_DEVICE   0x0004                  /* device is a mailbox */
#endif  /* VMS */
    void *pvParam ;                     /* low-level driver param */
} ;
typedef struct device_information_block DIB ;
