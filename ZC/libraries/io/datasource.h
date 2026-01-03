/**
 * datasource.h         Generic data source - encapsulates a reader
 *                      function and a context object.
 *
 *  Created on: 18-May-2017
 *      Author: procters
 */

#ifndef DATASOURCE_H_
#define DATASOURCE_H_

#include <stdio.h>


/****
  Data structures
 */

// the class
typedef struct _datasource datasource_t;

// reader function signature
typedef ssize_t (reader_fn)(char* buf, size_t len, void* ctx);


/****
  Interface
 */

// constructor
datasource_t*
datasource_new(
    reader_fn* fn,
    void* ctx
);

// destructor
void
datasource_destroy(
    datasource_t** p_self
);

// read some data
ssize_t
datasource_read(
    datasource_t* self,
    char* buf,
    size_t len
);

#endif // DATASOURCE_H_
