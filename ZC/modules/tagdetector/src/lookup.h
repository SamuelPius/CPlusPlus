/**
 * lookup.h     Very simple lookup table implementation.
 *
 *  Created on: 13-Apr-2017
 *      Author: procters
 */

#ifndef LOOKUP_H_
#define LOOKUP_H_

#include <limits.h>


/****
  Constants
 */

#define LOOKUP_NOT_FOUND        INT_MIN


/****
  Data structures
 */

// the class definition
typedef struct _lookup {
    int         id;             // item ID
    const void* data;           // item data
} lookup_t;


/****
  Interface
 */

// perform a lookup
const void*
lookup(
    const lookup_t* self,
    int id
);

#endif // LOOKUP_H_
