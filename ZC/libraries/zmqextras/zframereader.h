/**
 * zframereader.h       CZMQ frame reader.
 *
 *  Created on: 23-Dec-2020
 *      Author: procters
 */

#ifndef ZFRAMEREADER_H_
#define ZFRAMEREADER_H_

#include <czmq.h>

#include "framebuffer.h"


/****
  Data structures
 */

// the class
typedef struct _zframereader zframereader_t;


/****
  Interface
 */

// constructor
zframereader_t*
zframereader_new(
    framebuffer_t* sink
);

// destructor
void
zframereader_destroy(
    zframereader_t** p_self
);

// consume a frame of data
void
zframereader_consume(
    zframereader_t* self,
    zframe_t* data,
    void* arg
);

#endif // ZFRAMEREADER_H_
