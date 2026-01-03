/**
 * framebuffer.h        Reads data into a buffer and partitions it
 *                      into messages.
 *
 *  Created on: 11-Jan-2107
 *      Author: procters
 */

#ifndef FRAMEBUFFER_H_
#define FRAMEBUFFER_H_

#include <sys/types.h>

#include "datasource.h"
#include "msghandler.h"


/****
  Data structures
 */

// the class
typedef struct _framebuffer framebuffer_t;


/****
  Interface
 */

// constructor
framebuffer_t*
framebuffer_new(
    msghandler_t* handler
);

// destructor
void
framebuffer_destroy(
    framebuffer_t** p_self
);

// set start- and end-of-transmission delimiters
void
framebuffer_set_delimiters(
    framebuffer_t* self,
    char stx,
    char etx
);

// process some data from a source
ssize_t
framebuffer_process(
    framebuffer_t* self,
    datasource_t* src,
    void* arg
);

#endif // FRAMEBUFFER_H_
