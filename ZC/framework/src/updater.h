/**
 * updater.h    Library file updater.
 *
 *  Created on: 08-Nov-2016
 *      Author: procters
 */

#ifndef UPDATER_H_
#define UPDATER_H_

#include "appcfg.h"


/****
  Data structures
 */

// the class
typedef struct _updater updater_t;


/****
  Interface
 */

// constructor
updater_t*
updater_new(
    const char* remote_repo
);

// destructor
void
updater_destroy(
    updater_t** p_self
);

// update a library file
int
updater_update(
    updater_t* self,
    const char* local_path,
    const char* remote_path
);

#endif // UPDATER_H_
