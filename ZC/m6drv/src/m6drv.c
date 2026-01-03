#ifdef FILE_PROLOG
**************************************************************************
*-  File: mpi6000_main.c - MPI6000 Test program
**************************************************************************
*   Copyright (c) 2004 TransCore.  All rights reserved.
*
*-  Description:
*
*       This file contains a stub main() to test the MPI6000 driver.
*
*+  Revision History:
*       19-Nov-2004     M. Monaco       - Original code.
*
**************************************************************************
#endif

#include "csapi.h"

RETCODE rMpi6000Driver( void ) ;

int
main(
    int argc,
    char *argv[]
){
    argc = argc, argv = argv ;
    return( CS_EXST( rMpi6000Driver() ) ) ;
}
