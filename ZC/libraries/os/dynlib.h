/**
 * dynlib.h     Encapsulates access to a dynamically linked library.
 *
 *  Created on: 13-Nov-2016
 *      Author: procters
 */

#ifndef DYNLIB_H_
#define DYNLIB_H_

#include <stdbool.h>


/****
  Data structures
 */

// the class
typedef struct _dynlib dynlib_t;


/****
  Interface
 */

// constructor
dynlib_t*
dynlib_new(
    const char* libname,
    bool* loaded
);

// destructor
void
dynlib_destroy(
    dynlib_t** self
);

// access the library filename
const char*
dynlib_file(
    dynlib_t* self
);

// access a symbol within the dynamically linked library
void*
dynlib_symbol(
    dynlib_t* self,
    const char* name
);

#endif // DYNLIB_H_
