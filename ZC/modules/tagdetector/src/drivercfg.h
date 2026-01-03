/**
 * drivercfg.h  Reader driver configuration.
 *
 *  Created on: 15-Jul-2019
 *      Author: procters
 */

#ifndef DRIVERCFG_H_
#define DRIVERCFG_H_

#include "zcphase2.h"

#include "sockaddr.h"


/****
  Data structures
 */

// the class
typedef struct _drivercfg drivercfg_t;


/****
  Interface
 */

// constructor
drivercfg_t*
drivercfg_new(
    const char* task,
    const char* params,
    int mode
);

// destructor
void
drivercfg_destroy(
    drivercfg_t** p_self
);

// access the reader driver task name
const char*
drivercfg_task(
    drivercfg_t* self
);

// access the reader driver socket address
sockaddr_t*
drivercfg_addr(
    drivercfg_t* self
);

// access the reader mode
int
drivercfg_mode(
    drivercfg_t* self
);

#endif // DRIVERCFG_H_
