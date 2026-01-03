/**
 * appcfg.c     Application config.
 *
 *  Created on: 09-Nov-2016
 *      Author: procters
 */

#include "zcphase2.h"

#include "appcfg.h"
#include "logging.h"
#include "priority.h"
#include "servercfg.h"


/****
  Constants
 */

#define CFG_STDOUT                  "stdout"
#define CFG_STDERR                  "stderr"
#define CFG_LOGLEVEL                "logLevel"
#define CFG_PRIORITY                "priority"
#define CFG_TIMEOUT                 "timeout"

#define DEFAULT_PRIORITY            "VERY_HIGH" // very high priority
#define DEFAULT_TIMEOUT             5000        // milliseconds


/****
  Data structures
 */

// the class definition
struct _appcfg {
    servercfg_t*    serverCfg;          // the server configuration
    config_t        cfg;                // the configuration
    char*           outfile;            // the file for stdout
    char*           errfile;            // the file for stderr
    int             timeout;            // the comms timeout, in msec
};


/****
  Helpers
 */

// redirect a stream
static int
s_redirect(
    appcfg_t* self,
    FILE* stream,
    const char* streamname,
    char** dst,
    bool force
){
    // get the filename - if not specified, return quietly
    const char* filename = appcfg_lookup_string(self, streamname);
    if (!filename)
        return 0;

    // if reopen forced, or file has changed
    if (force || !*dst || !streq(filename, *dst)) {
        // reopen the stream
        if (!freopen(filename, "a", stream)) {
            // file open failed
            zsys_warning("Failed to open %s: %m", filename);
            return -1;
        }

        // success
        zsys_notice("%s directed to %s", streamname, filename);

        // free the old filename and replace with the new
        free(*dst);
        *dst = strdup(filename);
    }

    // return successfully
    return 0;
}

// initialise output streams
static int
s_init_streams(
    appcfg_t* self,
    bool force
){
    int rc = 0;

    // redirect stdout
    if (s_redirect(self, stdout, CFG_STDOUT, &self->outfile, force) < 0)
        rc = -1;

    // redirect stderr
    if (s_redirect(self, stderr, CFG_STDERR, &self->errfile, force) < 0)
        rc = -1;

    // return the result code
    return rc;
}

// load the configuration
static int
s_load(
    appcfg_t* self
){
    // initialise the configuration
    config_init(&self->cfg);

    // read the config file
    const char* cfgfile = servercfg_path(self->serverCfg);
    if (!config_read_file(&self->cfg, cfgfile)) {
        // log the error
        zsys_error("Configuration file error: %s: file %s, line %d: %s",
              cfgfile,
              config_error_file(&self->cfg),
              config_error_line(&self->cfg),
              config_error_text(&self->cfg));
        config_destroy(&self->cfg);
        return -1;
    }

    // initialise the output streams
    if (s_init_streams(self, false) < 0)
        return -1;

    // set the log level
    const char* loglevel = appcfg_lookup_string(self, CFG_LOGLEVEL);
    if (loglevel)
        set_loglevel(loglevel);

    // set the priority
    const char* priority = appcfg_lookup_string(self, CFG_PRIORITY);
    set_priority(priority? priority: DEFAULT_PRIORITY);

    // set the timeout
    self->timeout = DEFAULT_TIMEOUT;
    config_lookup_int(&self->cfg, CFG_TIMEOUT, &self->timeout);
    
    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
appcfg_t*
appcfg_new(
    servercfg_t* cfg
){
    // allocate space
    appcfg_t* self = zmalloc(sizeof(appcfg_t));
    if (!self) {
        zsys_error("Failed to create config: %m");
        return NULL;
    }

    // store the server configuration
    self->serverCfg = cfg;

    // load the configuration
    if (s_load(self) < 0) {
        appcfg_destroy(&self);
        return NULL;
    }

    // return the new object
    return self;
}

// destructor
void
appcfg_destroy(
    appcfg_t** p_self
){
    appcfg_t* self = *p_self;
    if (self) {
        // destroy the configuration
        config_destroy(&self->cfg);

        // free the output file names
        free(self->outfile);
        free(self->errfile);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// acccess the timeout
int
appcfg_timeout(
    appcfg_t* self
){
    return self->timeout;
}

// lookup a config setting
config_setting_t*
appcfg_lookup(
    appcfg_t* self,
    const char* name
){
    return config_lookup(&self->cfg, name);
}

// lookup a boolean
bool
appcfg_lookup_bool(
    appcfg_t* self,
    const char* name
){
    int value;
    return config_lookup_bool(&self->cfg, name, &value) && value;
}

// lookup a string
const char*
appcfg_lookup_string(
    appcfg_t* self,
    const char* name
){
    // lookup the value
    const char* value;
    if (!config_lookup_string(&self->cfg, name, &value))
        return NULL;

    // return the value
    return value;
}

// reload the configuration
int
appcfg_reload(
    appcfg_t* self
){
    // destroy the existing configuration
    config_destroy(&self->cfg);

    // reload the configuration
    return s_load(self);
}

// reopn output streams
int appcfg_reopen(
    appcfg_t* self
){
    // reopen the output streams
    return s_init_streams(self, true);
}

// access the server config
servercfg_t*
appcfg_servercfg(
    appcfg_t* self
){
    return self->serverCfg;
}
