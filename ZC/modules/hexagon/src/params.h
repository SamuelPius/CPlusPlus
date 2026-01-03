/**
 * params.h     HxGN EAM interface parameters.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#ifndef PARAMS_H_
#define PARAMS_H_

#include "zcphase2.h"


/****
  Data structures
 */

// the class
typedef struct _params params_t;


/****
  Interface
 */

// constructor
params_t*
params_new(
    const config_setting_t* cfg
);

// destructor
void
params_destroy(
    params_t** p_self
);


// access our location
const char*
params_location(
    params_t* self
);

// access the base URL
const char*
params_base_url(
    params_t* self
);

// access the tenant
const char*
params_tenant(
    params_t* self
);

// access the organisation
const char*
params_organisation(
    params_t* self
);

// access the username
const char*
params_username(
    params_t* self
);

// access the password
const char*
params_password(
    params_t* self
);

// access the timeout
msec_t
params_timeout(
    params_t* self
);

// access the 5xx retry delay
msec_t
params_retry_delay(
    params_t* self
);

// access the "send year as UTC" flag
bool
params_year_as_utc(
    params_t* self
);

// access the "log messages" flag
bool
params_log_messages(
    params_t* self
);

// access the fixed device ID, for testing
const char*
params_test_device(
    params_t* self
);

#endif // PARAMS_H_
