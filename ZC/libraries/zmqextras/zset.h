/**
 * zset.h      Repurpose zhashx_t as an integer-valued set container.
 *
 *  Created on: 22-May-2022
 *      Author: procters
 */

#ifndef ZSET_H_
#define ZSET_H_

#include <czmq.h>


/****
  Data structures
 */

// the class
typedef struct _zset zset_t;


/****
  Interface
 */

// constructor
zset_t*
zset_new(
    void
);

// destructor
void
zset_destroy(
    zset_t** p_self
);

// get the size of the set
size_t
zset_size(
    zset_t* self
);

// add a value to the set
int
zset_add(
    zset_t* self,
    unsigned long value
);

// check if the set contains a specified value
bool
zset_contains(
    zset_t* self,
    unsigned long value
);

// pack the set data into a frame
zframe_t*
zset_pack(
    zset_t* self
);

// unpack set data from a frame
zset_t*
zset_unpack(
    zframe_t* frame
);

#endif // ZSET_H_
