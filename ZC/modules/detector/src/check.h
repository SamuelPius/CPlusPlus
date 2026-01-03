/**
 * check.h      A scanner field check.
 *
 *  Created on: 10-Oct-2017
 *      Author: procters
 */

#ifndef CHECK_H_
#define CHECK_H_

#include "zcphase2.h"

#include "params.h"
#include "scanner.h"


/****
  Data structures
 */

typedef struct _check check_t;


/****
  Interface
 */

// constructor
check_t*
check_new(
    int id,
    scanner_t* scanner,
    fields_t fields,
    fieldset_t reference,
    params_t* params
);

// destructor
void
check_destroy(
    check_t** p_self
);

// update the check in response to a target scanner field event
void
check_update(
    check_t* self,
    fieldevent_t* event,
    zloop_t* reactor
);

// evalute the check in response to a reference scanner field event
void
check_evaluate(
    check_t* self,
    fieldevent_t* event,
    zloop_t* reactor
);

#endif // CHECK_H_
