/**
 * modulectx.h  Module context.
 *
 *  Created on: 10-Apr-2018
 *      Author: procters
 */

#ifndef MODULECTX_H_
#define MODULECTX_H_

#include "zcphase2.h"

#include "router.h"


/****
  Data structures
 */

// the class
typedef struct _modulectx modulectx_t;


/****
  Interface
 */

// constructor
modulectx_t*
modulectx_new(
    const config_setting_t* cfg,
    const char* site
);

// destructor
void
modulectx_destroy(
    modulectx_t** p_self
);

// reset the configuration
void
modulectx_reset(
    modulectx_t* self
);

// set the module name
void
modulectx_set_name(
    modulectx_t* self,
    const char* name
);

// set the module version
void
modulectx_set_version(
    modulectx_t* self,
    const char* version,
    const char* date,
    const char* time
);

// access the module name
const char*
modulectx_name(
    modulectx_t* self
);

// access the module version
const char*
modulectx_version(
    modulectx_t* self
);

// register a message handled by the module
void
modulectx_register(
    modulectx_t* self,
    const char* type
);

// access the module configuration
config_setting_t*
modulectx_cfg(
    modulectx_t* self
);

// access the site ID
const char*
modulectx_site(
    modulectx_t* self
);

// access the list of message types handled by the module
zlistx_t*
modulectx_messages(
    modulectx_t* self
);

#endif // MODULECTX_H_
