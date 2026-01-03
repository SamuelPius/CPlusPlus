/* CS_IO.H - I/O definitions. */

/*
 * user-available values for the I/O type field in the flags argument of
 * CsIoOpen.
 */
#define CSIO_FILE   0                   /* file */
#define CSIO_MH     1                   /* message handler */
#define CSIO_DEVICE 2                   /* device */
#define CSIO_NET    3                   /* network */
#define CSIO_DIR    4                   /* Directory */
#define CSIO_PIPE   5                   /* pipe */
#define CSIO_AMQ    6                   /* amtech queueing system */
#define CSIO_IOTYPE_MASK        0x0007  /* mask for I/O type */
#define CSIO_IOTYPE_SHIFT       0       /* and shift count */
#define CSIO_SHARE  0x8000              /* enable file sharing */
#define CSIO_RAW    0x4000              /* raw I/O mode */
#define CSIO_ASYOPEN  0x2000            /* asynchronous open */
/*
 * CSIO_NET default used to be packet mode, but should have been raw mode.
 * to allow CsIoOpen(file,Write,0) to default to raw mode for legacy apps,
 * we check if CSIO_PACKET and CSIO_RAW are both zero, if so, set CSIO_RAW.
 * if CSIO_PACKET is set, then CSIO_RAW is cleared.
 */
#define CSIO_PACKET 0x1000              /* packet mode */
/*
 * macro(s) for accessing various fields in the open flags.
 */
#define OPEN_FLAGS_IOTYPE(_x)           \
            (((_x)>>CSIO_IOTYPE_SHIFT)&CSIO_IOTYPE_MASK)
/*
 * enum which mimics the above - to preserve code written before flags
 * argument on CsIoOpen was implemented.
 */
typedef enum {
        IO_MH=CSIO_MH,                  /* message handler              */
        IO_DEVICE=CSIO_DEVICE,          /* device                       */
        IO_FILE=CSIO_FILE,              /* standard file                */
        IO_NET=CSIO_NET,                /* network routines */
        IO_DIR=CSIO_DIR,                /* Directory */
        IO_PIPE=CSIO_PIPE,              /* pipe */
        IO_AMQ=CSIO_AMQ                 /* Amtech queueing system */
} IO_TYPE;
/*
 * the defines below reflect the manifest constants following them.  they
 * should be changed together.  the defines are used in the low-level I/O
 * handlers to pull the fields out of OPEN_MODE.
 */
#define ___CSIO_OPEN_MODE(x)  (x&0xff)
#define ___CSIO_OPEN_MODE_BINTEXT(x)  ((x)&0xff00)

enum  {
    Read=0x0001,
    Write=0x0002,
    Append=0x0003,
    ReadWrite=0x0004,
    WriteRead=0x0005,
    WriteExclusive=0x0006,
    Text=0x0100,
    Binary=0x200
} ;


typedef int OPEN_MODE ;

#ifdef DOCUMENTATION_OF_DEFAULT
#define DefaultBinary   0x0000          /* default mode is binary */
#endif

/*************************************************************************
 * reserved ARCS file numbers
 *************************************************************************
 */
#define IO_ARCS_CONSOLE 0               /* ARCS file num for console    */
#define IO_ARCS_LOG     1               /* ARCS file num for the log    */
#define IO_ARCS_CONFIG  2               /* ARCS file num for config file*/
#define STDMHIN         3               /* STDIN for MH */
#define STDMHOUT        4               /* STDOUT for MH */
#define STDMH           STDMHIN         /* upward compatibility */
#define IO_ARCS_LOW     3               /* lowest availble ARCS file num*/
