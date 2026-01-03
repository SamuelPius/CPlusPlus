/**
 * ztable.h    Repurpose zhashx_t as an integer-keyed lookup table.
 *
 *  Created on: 18-Apr-2017
 *      Author: procters
 */

#ifndef ZTABLE_H_
#define ZTABLE_H_

#include <czmq.h>


/****
  Data structures
 */

// the class
typedef zhashx_t ztable_t;


/****
  Interface
 */

// constructor
ztable_t*
ztable_new(
    void
);

// destructor
void
ztable_destroy(
    ztable_t** p_self
);

// add a key-value mapping
int
ztable_add(
    ztable_t* self,
    unsigned long key,
    void* value
);


// update a key-value mapping
void
ztable_update(
    ztable_t* self,
    unsigned long key,
    void* value
);

// delete a key-value mapping
void
ztable_delete(
    ztable_t* self,
    unsigned long key
);

// find a value
void*
ztable_find(
    ztable_t* self,
    unsigned long key
);


// get the current value of the cursor
unsigned long
ztable_cursor(
    ztable_t* self
);

#endif // ZTABLE_H_
