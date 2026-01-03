/* CSLOWIO.H - Common Services low level I/O definitions. */

#if !defined(_CSLOWIO_H_DEFINED)
#define      _CSLOWIO_H_DEFINED

#define N_IO_STATUS     4                      /* # of words in IOSB */

struct terminator_table  {
    UWORD   uwLength  PACKED ;                 /* length of table */
#ifdef VMS
    UWORD   uwVmsNotUsed  PACKED ;             /* rest of quad word (NU) */
#endif  /* VMS */
    UCHAR   *pucTermMasks  PACKED ;            /* -> terminator mask bytes */
} ;
typedef struct terminator_table TERM_TABLE ;

#ifdef VMS
#define DEF_TERMTABLE(_l,_t)  { _l,0,_t }
#else
#define DEF_TERMTABLE(_l,_t)  { _l,_t }
#endif

typedef struct  {
    ULONGWORD   ulBaudRate ;            /* true baud rate in bps */
    UCHAR       ucDataBits ;            /* # of data bits 5/6/7/8 */
    UCHAR       ucStopBits ;            /* # of stop bits 1/2 */
    UCHAR       ucParity ;              /* parity - as below */

#define CSDEV_PARITY_NONE   0
#define CSDEV_PARITY_ODD    1
#define CSDEV_PARITY_EVEN   2
#if 0
#define CSDEV_PARITY_MARK   3
#define CSDEV_PARITY_SPACE  4
#endif

    UCHAR       ucFlowControl ;         /* flow control - as below */

#define CSDEV_FLOW_NONE     0
#define CSDEV_FLOW_XONXOFF  1
#define CSDEV_FLOW_RTSCTS   2

} CSDEV_COMM_ATTRS ;

#endif  /* !defined(_CSLOWIO_H_DEFINED) */
