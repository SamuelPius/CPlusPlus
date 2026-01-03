/**
 * checker.h    Tag number CRC checker.
 *
 *  Created on: 28-Apr-2021
 *      Author: procters
 */

#ifndef CHECKER_H_
#define CHECKER_H_

#include "zcphase2.h"


/****
  Data structures
 */

// the class
typedef struct _checker checker_t;


/****
  Interface
 */

// constructor
checker_t*
checker_new(
    void
);

// destructor
void
checker_destroy(
    checker_t** p_self
);

// check a tag number for validity
bool
checker_check(
    checker_t* self,
    tagid_t tag
);

// check a tag number for validity and attempt to fix if invalid
bool
checker_check_and_fix(
    checker_t* self,
    tagid_t* tag
);

#endif // CHECKER_H_
