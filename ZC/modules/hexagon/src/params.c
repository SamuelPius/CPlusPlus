/**
 * params.c     HxGN EAM interface parameters.
 *
 *  Created on: 07-Jun-2023
 *      Author: procters
 */

#include "zcphase2.h"

#include "params.h"


/****
  Constants
 */

// configuration tokens
#define CFG_LOCATION            "location"          // our location
#define CFG_BASE_URL            "baseUrl"           // the base URL
#define CFG_TENANT              "tenant"            // the tenant
#define CFG_ORGANISATION        "organisation"      // the organisation
#define CFG_USERNAME            "username"          // the username
#define CFG_PASSWORD            "password"          // the password
#define CFG_TIMEOUT             "timeout"           // the timeout
#define CFG_RETRY_DELAY         "retryDelay"        // 5xx retry delay
#define CFG_LOG_MESSAGES        "logMessages"       // log HTTP messages?
#define CFG_YEAR_AS_UTC         "yearAsUtc"         // send year as UTC?
#define CFG_TEST_DEVICE         "testDevice"        // device name for test

// configuration defaults
#define DEFAULT_BASE_URL        "http://slkeamapp.dts.local/axis/restservices"
#define DEFAULT_TENANT          "PROD"
#define DEFAULT_ORGANISATION    "SALIK"
#define DEFAULT_USERNAME        "ALS"
#define DEFAULT_PASSWORD        "Welcome@1"
#define DEFAULT_TIMEOUT         30                  // seconds
#define DEFAULT_RETRY_DELAY     2                   // seconds
#define DEFAULT_LOG_MESSAGES    false
#define DEFAULT_YEAR_AS_UTC     true


/****
  Data structures
 */

// the class definition
struct _params {
    const char*     location;       // our location
    const char*     baseUrl;        // the base URL
    const char*     tenant;         // the tenant
    const char*     organisation;   // the organisation
    const char*     username;       // the username
    const char*     password;       // the password
    msec_t          timeout;        // the timeout
    msec_t          retryDelay;     // the 5xx retry delay
    bool            logMessages;    // log HTTP messages
    bool            yearAsUtc;      // send year as UTC?
    const char*     testDevice;     // fixed device ID, for testing
};


/****
  Implementation
 */

// constructor
params_t*
params_new(
    const config_setting_t* cfg
){
    // get the location
    const char* location;
    if (!config_setting_lookup_string(cfg, CFG_LOCATION, &location)) {
        zsys_warning("[" MODULE_NAME "]: No location specified");
        return NULL;
    }

    // allocate storage
    params_t* self = zmalloc(sizeof(params_t));
    assert(self);

    // store the location
    self->location = location;

    // get the base URL
    self->baseUrl = DEFAULT_BASE_URL;
    config_setting_lookup_string(cfg, CFG_BASE_URL, &self->baseUrl);

    // get the tenant
    self->tenant = DEFAULT_TENANT;
    config_setting_lookup_string(cfg, CFG_TENANT, &self->tenant);

    // get the organisation
    self->organisation = DEFAULT_ORGANISATION;
    config_setting_lookup_string(cfg, CFG_ORGANISATION, &self->organisation);

    // get the username
    self->username = DEFAULT_USERNAME;
    config_setting_lookup_string(cfg, CFG_USERNAME, &self->username);

    // get the password
    self->password = DEFAULT_PASSWORD;
    config_setting_lookup_string(cfg, CFG_PASSWORD, &self->password);

    // get the timeout
    int timeout = DEFAULT_TIMEOUT;
    config_setting_lookup_int(cfg, CFG_TIMEOUT, &timeout);
    self->timeout = timeout * 1000;

    // get the 5xx retry delay
    int retry_delay = DEFAULT_RETRY_DELAY;
    config_setting_lookup_int(cfg, CFG_RETRY_DELAY, &retry_delay);
    self->retryDelay = retry_delay * 1000;

    // get the "log messages" flag
    int log_messages = DEFAULT_LOG_MESSAGES;
    config_setting_lookup_bool(cfg, CFG_LOG_MESSAGES, &log_messages);
    self->logMessages = log_messages;

    // get the "send year as UTC" flag
    int year_as_utc = DEFAULT_YEAR_AS_UTC;
    config_setting_lookup_bool(cfg, CFG_YEAR_AS_UTC, &year_as_utc);
    self->yearAsUtc = year_as_utc;

    // get the fixed device ID, for testing
    config_setting_lookup_string(cfg, CFG_TEST_DEVICE, &self->testDevice);

    // return the new object
    return self;
}

// destructor
void
params_destroy(
    params_t** p_self
){
    params_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access our location
const char*
params_location(
    params_t* self
){
    return self->location;
}

// access the base URL
const char*
params_base_url(
    params_t* self
){
    return self->baseUrl;
}

// access the tenant
const char*
params_tenant(
    params_t* self
){
    return self->tenant;
}

// access the organisation
const char*
params_organisation(
    params_t* self
){
    return self->organisation;
}

// access the username
const char*
params_username(
    params_t* self
){
    return self->username;
}

// access the password
const char*
params_password(
    params_t* self
){
    return self->password;
}

// access the timeout
msec_t
params_timeout(
    params_t* self
){
    return self->timeout;
}

// access the 5xx retry delay
msec_t
params_retry_delay(
    params_t* self
){
    return self->retryDelay;
}

// access the "log messages" flag
bool
params_log_messages(
    params_t* self
){
    return self->logMessages;
}

// access the "send year as UTC" flag
bool
params_year_as_utc(
    params_t* self
){
    return self->yearAsUtc;
}

// access the fixed device ID, for testing
const char*
params_test_device(
    params_t* self
){
    return self->testDevice;
}
