/**
 * scanner.h    Scanner configuration.
 *
 *  Created on: 04-Oct-2016
 *      Author: procters
 */

#ifndef SCANNER_H_
#define SCANNER_H_

#include "zcphase2.h"

#include "lane.h"
#include "params.h"


/****
  Data structures
 */

// the class
typedef struct _scanner scanner_t;


/****
  Interface
 */

// constructor
scanner_t*
scanner_new(
    device_id_t id,
    params_t* params
);

// destructor
void
scanner_destroy(
    scanner_t** p_self
);

// access the scanner ID
device_id_t
scanner_id(
    scanner_t* self
);

// access the scanner name
const char*
scanner_name(
    scanner_t* self
);

// set the pipe to the application
void
scanner_set_pipe(
    scanner_t* self,
    zsock_t* pipe
);

// link a lane to the scanner
void
scanner_add_lane(
    scanner_t* self,
    lane_t* lane
);

// add a field check to the scanner
void
scanner_add_check(
    scanner_t* self,
    int id,
    fields_t fields,
    scanner_t* checker,
    fields_t check_fields
);

// set a check state on the scanner
void
scanner_set_check(
    scanner_t* self,
    int id,
    int state
);

// process a field state change
bool
scanner_process_state(
    scanner_t* self,
    fields_t state,
    zloop_t* reactor
);

// print scanner name and state
char*
scanner_print(
    scanner_t* self
);

#endif // SCANNER_H_
