#ifdef EXTERNAL_PROLOG
***************************************************************************
*-  Name:  uwCsCRC16 - Compute CRC-16 checksum Common Service Routine. 
***************************************************************************
*   Copyright (C) 1991, 1992 Science Applications International Corporation
*   All Rights Reserved.
*
*+  Calling Convention:
*       UWORD
*       uwCsCRC16(
*           UCHAR    *pucbuffer,        /* I  buffer to checksum */
*           LONGWORD lLength,           /* IO length in bytes */
*           UWORD    uwAcc              /* IO checksum accumulator */
*       ) ;
*
*-  Description:
*       This routine computes a CRC-16 checksum value on the contents
*       passed in the input buffer.  The routine loops through the 
*       entire buffer, for the specified length to compute the CRC value.
*
*-  Algorithm:
*       
*   ( Note : references to the crc table is based on a computed index of
*            a bitwise AND of the accumulator and 15. )
*            
*   LOOP through the input buffer
*     
*       SET the accumulator to a bitwise OR of the accumlator and the
*           current character position of the buffer.
*     
*       SET the accumulator to a bitwise OR of the 4-bit right-shifted 
*           accumlator and the computed crc table value.
*     
*       SET the accumulator to a bitwise OR of the 4-bit right-shifted 
*           accumlator and the computed crc table value.
*     
*   ENDLOOP
*   
*   RETURN accumulator.
*
*-  Implicit Inputs:
*       CRC Table
*
*-  Implicit Outputs:
*       None
*
*-  Return Values:
*       16-bit CRC Value
*
*-  Messages Generated:
*       None
*
*+  External Calls Referenced:
*       None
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
*
*+  Revision History:
***************************************************************************
#endif

#include "cs.h"

static COMP_ID CompId = CS ;

/* CRC16.C - Compute CRC-16 checksum. */

UWORD 
uwCsCRC16(
    UCHAR       *pucbuffer,         /* I  buffer to checksum */
    LONGWORD    lLength,            /* I  length in bytes */
    UWORD       uwAcc               /* IO checksum accumulator */
) {

    CS_DEF_FUNCNAME("uwCsCRC16") ;

#define CCITT_POLY

#ifdef CCITT_POLY                       /* X^16 + X^12 + X^5 + 1 */
    static int crc_table[] = {
        0000000, 0010201, 0020402, 0030603,
        0041004, 0051205, 0061406, 0071607,
        0102010, 0112211, 0122412, 0132613,
        0143014, 0153215, 0163416, 0173617
    } ;
#else                                   /* X^16 + X^15 + X^2 + 1 */
    static int crc_table[] = {
        0000000, 0146001, 0154001, 0012000,
        0170001, 0036000, 0024000, 0162001,
        0120001, 0066000, 0074000, 0132001,
        0050000, 0116001, 0104001, 0042000
    } ;
#endif

    CS_ENTER( sFuncName ) ;

    while ( lLength-- > 0 ) {                   /* while more bytes */
    
        uwAcc = uwAcc^( *pucbuffer++ ) ;        /* xor with Accumulator */
        uwAcc = ( uwAcc>>4 )^crc_table[uwAcc&15] ;  /* do poly */
        uwAcc = ( uwAcc>>4 )^crc_table[uwAcc&15] ;  /* and again */
        
    } /* end while */

    CS_EXIT( sFuncName, CS_STATUS_SUCCESS ) ;

    return( uwAcc ) ;                   /* yield 16-bit checksum */
    
}  /* end CsCRC16 */
