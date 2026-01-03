/**
 * params.c     Tag detector module parameters.
 *
 *  Created on: 14-Jul-2019
 *      Author: procters
 */

#include "zcphase2.h"

#include "params.h"
#include "drivercfg.h"
#include "ztable.h"


/****
  Constants
 */

// config tokens
#define CFG_DRIVER_CFGFILE              "rdcfg"
#define CFG_READERS                     "readers"
#define CFG_TASK                        "task"
#define CFG_LANE                        "lane"
#define CFG_MODE                        "mode"
#define CFG_NO_DRIVERS                  "noDrivers"
#define CFG_CLIENT_PORT                 "clientPort"
#define CFG_READER_MODE                 "readerMode"
#define CFG_CORRELATION_DISTANCE        "correlationDistance"
#define CFG_CORRELATION_DISTANCE_TIMED  "correlationDistanceTimed"
#define CFG_CORRELATION_TIMEOUT         "correlationTimeout"
#define CFG_MIN_FLUSH_SPEED             "minFlushSpeed"
#define CFG_FLUSH_DISTANCE              "flushDistance"
#define CFG_MIN_FLUSH_AGE               "minFlushAge"
#define CFG_PURGE_PERIOD                "purgePeriod"
#define CFG_BUFFERED_TAG_INTERVAL       "bufferedTagInterval"
#define CFG_MAX_TAG_AGE                 "maxTagAge"
#define CFG_FAULT_TIMER                 "faultTimer"
#define CFG_WARN_CORRELATED_UNSEEN      "warnCorrelatedUnseen"
#define CFG_CLEAR_FAULT                 "clearFault"
#define CFG_ERROR_CORRECTION            "errorCorrection"

// config defaults
#define DEFAULT_DRIVER_CFGFILE          "rd.cfg"// reader driver cfg file
#define DEFAULT_CLIENT_PORT             4500    // client port
#define DEFAULT_READER_MODE             20      // reader mode
#define DEFAULT_CORRELATION_DISTANCE        (0.74)  // lanes
#define DEFAULT_CORRELATION_DISTANCE_TIMED  (0.37)  // lanes
#define DEFAULT_CORRELATION_TIMEOUT     1000    // milliseconds
#define DEFAULT_MIN_FLUSH_SPEED         10      // km/hr
#define DEFAULT_FLUSH_DISTANCE          16      // metres
#define DEFAULT_MIN_FLUSH_AGE           1100    // millseconds
#define DEFAULT_PURGE_PERIOD            10      // seconds
#define DEFAULT_BUFFERED_TAG_INTERVAL   12      // milliseconds
#define DEFAULT_MAX_TAG_AGE             (24 * 60)   // minutes
#define DEFAULT_FAULT_TIMER             5       // seconds
#define DEFAULT_WARN_CORRELATED_UNSEEN  5       // warn about consecutive
                                                // correlated unseen tags
#define DEFAULT_CLEAR_FAULT             10      // fault clear timeout, sec
#define DEFAULT_ERROR_CORRECTION        false   // don't correct errors

// environment variable for reader driver config file name
#define ENV_DRIVER_CFGFILE              "arcscfg"


/****
  Data structures
 */

// the class definition
struct _params {
    const char* name;                   // the module name
    ztable_t*   drivercfgs;             // the reader driver configs
    int         lanes;                  // number of travel lanes
    int         clientPort;             // the client port
    bool        noDrivers;              // don't run reader drivers
    int         mode;                   // the reader mode
    double      correlationDistance;    // correlation distance, lanes
    double      correlationDistanceTimed;   // correlation distance for
                                            // timed correlation, lanes
    msec_t      correlationTimeout;     // correlation timeout
    int         minFlushSpeed;          // min vehicle speed to flush
    int         flushDistance;          // travel distance to flush tag
    msec_t      minFlushAge;            // minimum flush age, ms
    msec_t      purgePeriod;            // tag purge period
    msec_t      bufferedTagInterval;    // buffered tag interval
    msec_t      maxTagAge;              // maximum believeable tag age
    msec_t      faultTimer;             // start reporting faults after this
    int         warnCorrelatedUnseen;   // warn about consecutive
                                        // correlated unseen tags
    msec_t      clearFault;             // fault clear timeout
    bool        errorCorrection;        // perform error correction?
};


/****
  Helpers
 */

// load a reader driver configuration
static int
s_load_drivercfg(
    params_t* self,
    const config_setting_t* cfg,
    FILE* fp
){
    // get the reader driver task name
    const char* task;
    if (!config_setting_lookup_string(cfg, CFG_TASK, &task)) {
        zsys_warning("[%s]: Reader driver task not specified", self->name);
        return -1;
    }

    // get the lane ID
    int lane;
    if (!config_setting_lookup_int(cfg, CFG_LANE, &lane)) {
        zsys_warning("[%s]: No lane for reader driver task <%s>",
              self->name, task);
        return -1;
    }

    // if this is the rightmost travel lane so far
    if (LANE_IS_TRAVEL(lane) && lane > self->lanes) {
        // update the number of lanes
        self->lanes = lane;
    }

    // make sure we don't already have a driver config for the lane
    if (ztable_find(self->drivercfgs, lane)) {
        zsys_warning("[%s]: Duplicate lane %d for reader driver task "
              "<%s>", self->name, lane, task);
        return -1;
    }

    // get the reader mode
    int mode = 0;
    config_setting_lookup_int(cfg, CFG_MODE, &mode);

    // scan the config file until we find the relevant line
    const char* pattern[] = { task, "io", "client", "net", NULL };
    const char** target = pattern;
    char token[256];
    while (*target && fscanf(fp, "%s", token) == 1) {
        // if the token matches, advance target, else reset
        target = streq(token, *target)? target + 1: pattern;
    }

    // read the driver configuration
    if (*target || fscanf(fp, "%s", token) != 1) {
        zsys_warning("[%s]: Reader driver task <%s> not configured",
              self->name, task);
        return -1;
    }

    // create the reader driver configuration
    drivercfg_t* drivercfg = drivercfg_new(task, token, mode);
    if (!drivercfg) {
        // invalid reader driver configuration
        zsys_warning("[%s]: Invalid configuration for reader driver "
              "task <%s>: %s", self->name, task, token);
        return -1;
    }

    // store the reader driver configuration
    ztable_add(self->drivercfgs, lane, drivercfg);

    // return successfully
    return 0;
}

// load reader driver configs
static int
s_load_drivercfgs(
    params_t* self,
    config_setting_t* cfg
){
    // get the reader configuration
    const config_setting_t* cfgs = config_setting_lookup(cfg, CFG_READERS);
    if (!cfgs) {
        zsys_warning("[%s]: No reader configuration", self->name);
        return -1;
    }

    // get the reader config file
    const char* cfgfile = DEFAULT_DRIVER_CFGFILE;
    config_setting_lookup_string(cfg, CFG_DRIVER_CFGFILE, &cfgfile);

    // open the reader config file
    FILE* fp = fopen(cfgfile, "r");
    if (!fp) {
        zsys_warning("[%s]: Failed to open reader config file %s: %m",
              self->name, cfgfile);
        return -1;
    }

    // set the reader driver config file environment variable
    setenv(ENV_DRIVER_CFGFILE, cfgfile, 1);

    // create a container for the reader driver configs
    self->drivercfgs = ztable_new();
    assert(self->drivercfgs);
    zhashx_set_destructor(self->drivercfgs,
          (zhashx_destructor_fn*)drivercfg_destroy);

    // iterate through the configured readers
    int rc = 0;
    int nreaders = config_setting_length(cfgs);
    for (int i = 0; !rc && i < nreaders; ++i) {
        // get the configuration for this reader
        const config_setting_t* rdcfg = config_setting_get_elem(cfgs, i);

        // add the reader
        rc = s_load_drivercfg(self, rdcfg, fp);
    }

    // close the reader config file
    fclose(fp);

    // return the result code
    return rc;
}


/****
  Implementation
 */

// constructor
params_t*
params_new(
    modulectx_t* ctx
){
    // allocate storage
    params_t* self = zmalloc(sizeof(params_t));
    assert(self);

    // store the module name
    self->name = modulectx_name(ctx);

    // load the reader driver configuration
    config_setting_t* cfg = modulectx_cfg(ctx);
    if (s_load_drivercfgs(self, cfg) < 0) {
        // failed to load reader driver configs - give up
        params_destroy(&self);
        return NULL;
    }

    // get the client port number
    self->clientPort = DEFAULT_CLIENT_PORT;
    config_setting_lookup_int(cfg, CFG_CLIENT_PORT, &self->clientPort);

    // get the no drivers flag
    int flag;
    if (config_setting_lookup_bool(cfg, CFG_NO_DRIVERS, &flag) && flag)
        self->noDrivers = true;

    // get the reader mode
    self->mode = DEFAULT_READER_MODE;
    config_setting_lookup_int(cfg, CFG_READER_MODE, &self->mode);

    // get the correlation distance
    self->correlationDistance = DEFAULT_CORRELATION_DISTANCE;
    config_setting_lookup_float(cfg, CFG_CORRELATION_DISTANCE,
          &self->correlationDistance);

    // get the correlation distance for timed correlation
    self->correlationDistanceTimed = DEFAULT_CORRELATION_DISTANCE_TIMED;
    config_setting_lookup_float(cfg, CFG_CORRELATION_DISTANCE_TIMED,
          &self->correlationDistanceTimed);

    // get the correlation timeout
    int correlation_timeout = DEFAULT_CORRELATION_TIMEOUT;
    config_setting_lookup_int(cfg, CFG_CORRELATION_TIMEOUT,
          &correlation_timeout);
    self->correlationTimeout = correlation_timeout;

    // get the minimum tag flush speed
    self->minFlushSpeed = DEFAULT_MIN_FLUSH_SPEED;
    config_setting_lookup_int(cfg, CFG_MIN_FLUSH_SPEED, &self->minFlushSpeed);

    // get the tag flush distance
    self->flushDistance = DEFAULT_FLUSH_DISTANCE;
    config_setting_lookup_int(cfg, CFG_FLUSH_DISTANCE, &self->flushDistance);

    // get the minimum flush age
    int min_flush_age = DEFAULT_MIN_FLUSH_AGE;
    config_setting_lookup_int(cfg, CFG_MIN_FLUSH_AGE, &min_flush_age);
    self->minFlushAge = min_flush_age;

    // get the purge period and convert to milliseconds
    int purge_period_secs = DEFAULT_PURGE_PERIOD;
    config_setting_lookup_int(cfg, CFG_PURGE_PERIOD, &purge_period_secs);
    self->purgePeriod = purge_period_secs * 1000;

    // get the buffered tag request interval
    int buffered_tag_interval = DEFAULT_BUFFERED_TAG_INTERVAL;
    config_setting_lookup_int(cfg, CFG_BUFFERED_TAG_INTERVAL,
          &buffered_tag_interval);
    self->bufferedTagInterval = buffered_tag_interval;

    // get the maximum believeable tag age and convert to milliseconds
    int max_tag_age_mins = DEFAULT_MAX_TAG_AGE;
    config_setting_lookup_int(cfg, CFG_MAX_TAG_AGE, &max_tag_age_mins);
    self->maxTagAge = max_tag_age_mins * 60 * 1000;

    // get the fault timer delay and convert to milliseconds
    int fault_timer_secs = DEFAULT_FAULT_TIMER;
    config_setting_lookup_int(cfg, CFG_FAULT_TIMER, &fault_timer_secs);
    self->faultTimer = fault_timer_secs * 1000;

    // get the threshold to warn about consecutive correlated unseen tags
    self->warnCorrelatedUnseen = DEFAULT_WARN_CORRELATED_UNSEEN;
    config_setting_lookup_int(cfg, CFG_WARN_CORRELATED_UNSEEN,
          &self->warnCorrelatedUnseen);

    // get the fault clear timeout
    int clear_fault_secs = DEFAULT_CLEAR_FAULT;
    config_setting_lookup_int(cfg, CFG_CLEAR_FAULT, &clear_fault_secs);
    self->clearFault = clear_fault_secs * 1000;

    // get the error correction flag
    int error_correction = DEFAULT_ERROR_CORRECTION;
    config_setting_lookup_bool(cfg, CFG_ERROR_CORRECTION, &error_correction);
    self->errorCorrection = error_correction;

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
        // destroy the driver configs
        ztable_destroy(&self->drivercfgs);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the module name
const char*
params_name(
    params_t* self
){
    return self->name;
}

// access the reader driver configs
ztable_t*
params_drivercfgs(
    params_t* self
){
    return self->drivercfgs;
}

// access the number of travel lanes
int
params_lanes(
    params_t* self
){
    return self->lanes;
}

// access the client port
int
params_client_port(
    params_t* self
){
    return self->clientPort;
}

// access the no drivers flag
bool
params_no_drivers(
    params_t* self
){
    return self->noDrivers;
}

// access the reader mode
int
params_mode(
    params_t* self
){
    return self->mode;
}

// access the correlation distance
double
params_correlation_distance(
    params_t* self
){
    return self->correlationDistance;
}

// access the correlation distance for timed correlation
double
params_correlation_distance_timed(
    params_t* self
){
    return self->correlationDistanceTimed;
}

// access the correlation timeout
msec_t
params_correlation_timeout(
    params_t* self
){
    return self->correlationTimeout;
}

// access the minimum speed to trigger an EOV tag flush
int
params_min_flush_speed(
    params_t* self
){
    return self->minFlushSpeed;
}

// access the tag flush distance
int
params_flush_distance(
    params_t* self
){
    return self->flushDistance;
}

// access the minimum tag flush age
msec_t
params_min_flush_age(
    params_t* self
){
    return self->minFlushAge;
}

// access the tag purge period
msec_t
params_purge_period(
    params_t* self
){
    return self->purgePeriod;
}

// access the buffered tag request interval
msec_t
params_buffered_tag_interval(
    params_t* self
){
    return self->bufferedTagInterval;
}

// access the maximum believeable tag age
msec_t
params_max_tag_age(
    params_t* self
){
    return self->maxTagAge;
}

// access the fault timer
msec_t
params_fault_timer(
    params_t* self
){
    return self->faultTimer;
}

// access the threshold to warn about consecutive correlated unseen tags
int
params_warn_correlated_unseen(
    params_t* self
){
    return self->warnCorrelatedUnseen;
}

// access the fault clear timeout
msec_t
params_clear_fault(
    params_t* self
){
    return self->clearFault;
}

// access the error correction flag
bool
params_error_correction(
    params_t* self
){
    return self->errorCorrection;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

// test constructor and destructor
static void
s_test_params_new_destroy(
    void
){
    /**
     * Setup
     */
    
    // create an empty config setting
    config_t config;
    config_init(&config);
    config_setting_t* cfg = config_root_setting(&config);
    
    // create modulectx object and set module name
    modulectx_t* ctx = modulectx_new(cfg, "SITE");
    modulectx_set_name(ctx, "READER");
    
    // create a temp config file
    char tmpfile[] = "/tmp/tmpXXXXXX";
    int fd = mkstemp(tmpfile);
    assert(fd >= 0);
          
    // add settings for no driver flag
    config_setting_t* setting = 
          config_setting_add(cfg, CFG_NO_DRIVERS, CONFIG_TYPE_BOOL);
    config_setting_set_bool(setting, true);

    
    /**
     * Tests
     */
    
    // Test 1 - attempt to create params object
    //          with no reader config settings
    params_t* self = params_new(ctx);
        
    // Result 1 - verify if object not created
    assert(!self);
    
    // Test 2 - attempt to create params object
    //          with no driver config file
    //          add settings for one reader config
    config_setting_t* rdcfgs =
          config_setting_add(cfg, CFG_READERS, CONFIG_TYPE_LIST);
    config_setting_t* rdcfg = 
          config_setting_add(rdcfgs, NULL, CONFIG_TYPE_GROUP);
    self = params_new(ctx);
        
    // Result 2 - verify if object not created
    assert(!self);
    
    // Test 3 - attempt to create params object
    //          add a setting of a config file
    //          with no task specified
    setting = config_setting_add(cfg, CFG_DRIVER_CFGFILE, CONFIG_TYPE_STRING);
    config_setting_set_string(setting, tmpfile);
    self = params_new(ctx);
        
    // Result 3 - verify if object not created
    assert(!self);
    
    // Test 4 - attempt to create params object with 
    //          no added lane for the reader driver task
    //          add a task for the reader
    setting = config_setting_add(rdcfg, CFG_TASK, CONFIG_TYPE_STRING);
    config_setting_set_string(setting, "TASK");
    self = params_new(ctx);
        
    // Result 4 - verify if object not created
    assert(!self);

    // Test 6 - attempt to create params object
    //          with no reader driver configuration
    //          add a lane config to the reader
    setting = config_setting_add(rdcfg, CFG_LANE, CONFIG_TYPE_INT);
    config_setting_set_int(setting, 1);
    const char NO_CONFIG[] = "TASK   io   client   net   ";
    const ssize_t NO_CONFIG_SIZE = strlen(NO_CONFIG);
    ssize_t nbytes = write(fd, NO_CONFIG, NO_CONFIG_SIZE);
    assert(nbytes == NO_CONFIG_SIZE);
    self = params_new(ctx);
    
    // Result 6 - verify if object not created
    assert(!self);
    
    // Test 7 - attempt to create params object
    //          with invalid reader driver configuration
    const char INVALID[] = "INVALID";
    ssize_t INVALID_SIZE = strlen(INVALID);
    nbytes = write(fd, INVALID, INVALID_SIZE);
    assert(nbytes == INVALID_SIZE);
    self = params_new(ctx);
    
    // Result 7 - verify if object not created
    assert(!self);
    
    // Test 8 - create a valid params object
    //          append valid reader config
    const char CONFIG[] = "/55555/127.0.0.1/";
    ssize_t CONFIG_SIZE = strlen(CONFIG);
    nbytes = write(fd, CONFIG, CONFIG_SIZE);
    assert(nbytes == CONFIG_SIZE);
    self = params_new(ctx);
   
    // Result 8 - verify components assigned
    assert(self);
    assert(strcmp(self->name, "READER") == 0);
    assert(ztable_find(self->drivercfgs, 1));
    assert(self->clientPort == DEFAULT_CLIENT_PORT);
    assert(self->noDrivers);
    assert(self->mode == DEFAULT_READER_MODE);
    assert(self->correlationDistanceTimed == 
          DEFAULT_CORRELATION_DISTANCE_TIMED);
    assert(self->correlationTimeout == DEFAULT_CORRELATION_TIMEOUT);
    assert(self->minFlushSpeed == DEFAULT_MIN_FLUSH_SPEED);
    assert(self->flushDistance == DEFAULT_FLUSH_DISTANCE);
    assert(self->minFlushAge == DEFAULT_MIN_FLUSH_AGE);
    assert(self->purgePeriod == DEFAULT_PURGE_PERIOD * 1000);
    assert(self->bufferedTagInterval == DEFAULT_BUFFERED_TAG_INTERVAL);
    assert(self->maxTagAge == DEFAULT_MAX_TAG_AGE * 60 * 1000);
    params_destroy(&self);
    
    // Test 9 - attempt to create params object
    //          with duplicate lane for two readers
    //          add a second fake reader config and assign same lane to it
    rdcfg = config_setting_add(rdcfgs, NULL, CONFIG_TYPE_GROUP);
    setting = config_setting_add(rdcfg, CFG_LANE, CONFIG_TYPE_INT);
    config_setting_set_int(setting, 1);
    setting = config_setting_add(rdcfg, CFG_TASK, CONFIG_TYPE_STRING);
    config_setting_set_string(setting, "TASK");
    self = params_new(ctx);
    
    // Result 9 - verify if object not created
    assert(!self);
    
    
    /**
     * Cleanup
     */
    
    close(fd);
    unlink(tmpfile);
    modulectx_destroy(&ctx);
    config_destroy(&config);
}

// test the accessor methos
static void
s_test_params_accessors(
    void
){
    /**
     * Setup
     */
    
    params_t self;
    
    
    /**
     * Tests
     */
    
    // Test 1 - access module name and verify
    self.name = "NAME";
    assert(strcmp(params_name(&self), "NAME") == 0);
    
    // Test 2 - access the reader driver configs and verify
    ztable_t* drivercfgs = (ztable_t*)0xAB;  // arbitrary pointer
    self.drivercfgs = drivercfgs;
    assert(params_drivercfgs(&self) == drivercfgs);
    
    // Test 3 - access the number of travel lanes and verify
    self.lanes = 1;
    assert(params_lanes(&self) == 1);    
    
    // Test 4 - access the client port and verify
    self.clientPort = DEFAULT_CLIENT_PORT;
    assert(params_client_port(&self) == DEFAULT_CLIENT_PORT);
    
    // Test 5 - access the no drivers flag and verify
    self.noDrivers = true;
    assert(params_no_drivers(&self));
    
    // Test 6 - access the reader mode and verify
    self.mode = DEFAULT_READER_MODE;
    assert(params_mode(&self) == DEFAULT_READER_MODE);
    
    // Test 7 - access the correlation distance and verify
    self.correlationDistance = DEFAULT_CORRELATION_DISTANCE;
    assert(params_correlation_distance(&self) == DEFAULT_CORRELATION_DISTANCE);
    
    // Test 8 - access the correlation distance for timed correlation
    //          and verify
    self.correlationDistanceTimed = DEFAULT_CORRELATION_DISTANCE_TIMED;
    assert(params_correlation_distance_timed(&self) == 
          DEFAULT_CORRELATION_DISTANCE_TIMED);
    
    // Test 9 - access the correlation timeout and verify
    self.correlationTimeout = DEFAULT_CORRELATION_TIMEOUT;
    assert(params_correlation_timeout(&self) == DEFAULT_CORRELATION_TIMEOUT);
    
    // Test 10 - access the minimum speed to trigger 
    //           an EOV tag flush and verify
    self.minFlushSpeed = DEFAULT_MIN_FLUSH_SPEED;
    assert(params_min_flush_speed(&self) == DEFAULT_MIN_FLUSH_SPEED);
    
    // Test 11 - access the tag flush distance and verify
    self.flushDistance = DEFAULT_FLUSH_DISTANCE;
    assert(params_flush_distance(&self) == DEFAULT_FLUSH_DISTANCE);
    
    // Test 12 - access the minimum tag flush age and verify
    self.minFlushAge = DEFAULT_MIN_FLUSH_AGE;
    assert(params_min_flush_age(&self) == DEFAULT_MIN_FLUSH_AGE);
    
    // Test 13 - access the tag purge period and verify
    self.purgePeriod = DEFAULT_PURGE_PERIOD;
    assert(params_purge_period(&self) == DEFAULT_PURGE_PERIOD);
    
    // Test 14 - access the buffered tag request interval and verify
    self.bufferedTagInterval = DEFAULT_BUFFERED_TAG_INTERVAL;
    assert(params_buffered_tag_interval(&self) == 
          DEFAULT_BUFFERED_TAG_INTERVAL);
    
    // Test 15 - access the maximum believeable tag age and verify
    self.maxTagAge = DEFAULT_MAX_TAG_AGE;
    assert(params_max_tag_age(&self) == DEFAULT_MAX_TAG_AGE);
}

// self-test function
void
params_test(
    void
){
    // test class functions
    s_test_params_new_destroy();
    s_test_params_accessors();
}
