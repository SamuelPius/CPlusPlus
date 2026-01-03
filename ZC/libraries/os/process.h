/**
 * process.h    A child process.
 *
 *  Created on: 25-Jan-2017
 *      Author: procters
 */

#ifndef PROCESS_H_
#define PROCESS_H_


/****
  Data structures
 */

// the class
typedef struct _process process_t;


/****
  Interface
 */

// create the process
process_t*
process_new(
    const char* file,
    const char** args,
    const char* libpath,
    int timeout
);

// destructor
void
process_destroy(
    process_t** p_self
);

// access the process ID
int
process_id(
    process_t* self
);

// check if the process is still running
bool
process_running(
    process_t* self
);

// wait for termination
int
process_wait(
    process_t* self
);

#endif // PROCESS_H_
