/* ARCSTXID.H - ARCS TXID definitions. */

#if !defined(_ARCSTXID_H_DEFINED)
#define      _ARCSTXID_H_DEFINED

#if defined(DOCUMENTATION)
******************************************************************************
*
*   This file contains all of the TXID values known to ARCS.  For each TXID,
*   the file name and typedef name should be included in a /* .. */ comment
*   block.  Keep the values in ascending TXID value order.  Check the format
*   of existing table entries when adding a new one - observe the conventions
*   used.  If you are unsure, ASK SOMEONE.
*
*   Once a definition has been added, it can never be changed without review
*   by the architecture group.
*
******************************************************************************
#endif

/* BEGIN TXID DEFINITIONS */

#define __ARCS_TXID_DEV_DRIVER  0x1000  /* devdrv.h:DEVDRV_TX */

#define __ARCS_TXID_CSIO_DEBUG  0x8700  /* csnewdeb.h:ARCS_CSIO_DEBUG_TX */
#define __ARCS_TXID_CSIO_DEBUG_REPLY 0x8701

/* END TXID DEFINITIONS */

#endif
