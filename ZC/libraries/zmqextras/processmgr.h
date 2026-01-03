/**
 * processmgr.h         Manager for child processes.
 *
 *  Created on: 08-Mar-2017
 *      Author: procters
 */

#ifndef PROCESSMGR_H_
#define PROCESSMGR_H_

#include "zcphase2.h"

#include "process.h"


/****
  Data structures
 */

// the class
typedef struct _processmgr processmgr_t;


/****
  Interface
 */

// create the processmgr
processmgr_t*
processmgr_new(
    int timeout
);

// destructor
void
processmgr_destroy(
    processmgr_t** p_self
);

// create a child process
process_t*
processmgr_create(
    processmgr_t* self,
    const char* executable
);

// create a child process with arguments
process_t*
processmgr_createx(
    processmgr_t* self,
    const char* executable,
    zlistx_t* args,
    const char* libpath
);

// terminate a child process
void
processmgr_terminate(
    processmgr_t* self,
    process_t** process
);

#endif // PROCESSMGR_H_
