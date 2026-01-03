/**
 * appcfg.h     Application config.
 *
 *  Created on: 09-Nov-2016
 *      Author: procters
 */

#ifndef APPCFG_H_
#define APPCFG_H_

#include <libconfig.h>

#include "servercfg.h"


/****
  Data structures
 */

// the class
typedef struct _appcfg appcfg_t;


/****
  Interface
 */

// constructor
appcfg_t*
appcfg_new(
    servercfg_t* servercfg
);

// destructor
void
appcfg_destroy(
    appcfg_t** p_self
);

// acccess the timeout
int
appcfg_timeout(
    appcfg_t* self
);

// lookup a config setting
config_setting_t*
appcfg_lookup(
    appcfg_t* self,
    const char* name
);

// lookup a boolean
bool
appcfg_lookup_bool(
    appcfg_t* self,
    const char* name
);

// lookup a string
const char*
appcfg_lookup_string(
    appcfg_t* self,
    const char* name
);

// reload the configuration
int
appcfg_reload(
    appcfg_t* self
);

// reopn output streams
int appcfg_reopen(
    appcfg_t* self
);

// access the server config
servercfg_t*
appcfg_servercfg(
    appcfg_t* self
);

#endif // APPCFG_H_
