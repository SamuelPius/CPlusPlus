/**
 * upsmgr.c     UPS manager module.
 *
 *  Created on: 25-Dec-2016
 *      Author: procters
 */

#include "zcphase2.h"

#include "modulectx.h"
#include "ups.h"
#include "upsmgr.h"


/****
  Constants
 */

#define CFG_UNITS               "units"
#define CFG_FILENAME            "filename"
#define CFG_PERIOD              "period"
#define CFG_AUTOCLEAR           "autoclear"

#define DEFAULT_FILENAME        "/var/log/upslog"
#define DEFAULT_PERIOD          30
#define DEFAULT_AUTOCLEAR       600

#define UPS_MSG                 "UPS:"


// default unit ID-to-IP address suffix mapping
static const char* DEFAULT_UNITS[] = {
    "UPS1", ".3",                       // UPS1 at IP address 172.16.x.3
    "UPS2", ".4",                       // UPS2 at IP address 172.16.x.4
    NULL,                               // terminator
};


/****
  Data structures
 */

// the class
struct _upsmgr {
    zhashx_t*       units;              // the UPS units
    FILE*           fp;                 // UPS log file pointer
    char            buf[BUFSIZ];        // the read buffer
    int             period;             // the file poll period, sec
    int             autoclear;          // the auto-clear period, sec
};


/****
  Helpers
 */

// create the UPS units
static int
s_create_units(
    upsmgr_t* self,
    config_setting_t* cfg
){
    // check for configured units
    config_setting_t* units = config_setting_lookup(cfg, CFG_UNITS);

    // if we have configured units
    if (units) {
        // make sure the configuration is a group
        if (!config_setting_is_group(units)) {
            // not a group - fail
            zsys_warning("[" MODULE_NAME "]: Unit configuration \""
                  CFG_UNITS "\" is not a group");
            return -1;
        }

        // iterate through the units
        int num_units = config_setting_length(units);
        for (int i = 0; i < num_units; ++i) {
            // get the config setting for the unit
            const config_setting_t* unitcfg = config_setting_get_elem(units, i);

            // create the unit
            const char* id = config_setting_name(unitcfg);
            const char* addr = config_setting_get_string(unitcfg);
            ups_t* unit = ups_new(id);
            zhashx_insert(self->units, addr, unit);
        }
    }
    else {
        // iterate through the default UPS units
        const char** p = DEFAULT_UNITS;
        while (*p) {
            // create the unit
            const char* id = *p++;
            const char* addr = *p++;
            ups_t* unit = ups_new(id);
            zhashx_insert(self->units, addr, unit);
        }
    }

    // return successfully
    return 0;
}

// process a line from the UPS log file
static int
s_process_line(
    upsmgr_t* self,
    zloop_t* reactor
){
    // make sure we have a UPS message
    const char* ups = strstr(self->buf, UPS_MSG);
    if (!ups)
        return -1;

    // search backwards to find the first non-whitespace character,
    // i.e. the end of the preceding token
    const char* addr = ups - 1;
    while (addr >= self->buf && isspace(*addr))
        --addr;

    // if we didn't find a preceding token, ignore the line
    if (addr < self->buf) {
        // ignore the line
        zsys_info("[" MODULE_NAME "]: Ignoring malformed message: %s",
              self->buf);
        return -1;
    }

    // iterate through the UPS units to find the appropriate one
    ups_t* unit = zhashx_first(self->units);
    while (unit) {
        // get the IP address/hostname suffix for the unit
        const char* suffix = zhashx_cursor(self->units);
        size_t suffixlen = strlen(suffix);

        // find where the start of the suffix would be located
        const char* start = addr - suffixlen + 1;

        // if the line can accomodate the suffix
        if (start >= self->buf) {
            // check for a match
            if (strncmp(start, suffix, suffixlen) == 0) {
                // we have a match - break out of the loop
                break;
            }
        }

        // move to the next unit
        unit = zhashx_next(self->units);
    }

    // if we found the unit
    if (unit) {
        // search past any whitespace following the end of the UPS token
        const char* data = ups + strlen(UPS_MSG);
        while (*data && isspace(*data))
            ++data;

        // if we have data following the token
        if (*data) {
            // process it
            ups_process(unit, data, reactor);
        }
    }

    // return successfully
    return 0;
}

// read some data from the UPS log file
static int
s_read(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)timer_id;

    // try to read a line - we must perform a seek between output and input
    upsmgr_t* self = arg;
    zsys_debug("[" MODULE_NAME "]: Checking UPS log file for data");
    fseek(self->fp, 0, SEEK_CUR);
    while (fgets(self->buf, BUFSIZ, self->fp)) {
        // process the line
        zsys_info("[" MODULE_NAME "]: Processing message: %s", self->buf);
        s_process_line(self, reactor);
    }

    // return successfully
    return 0;
}

// the only message we expect to receive is termination
static int
s_recv(
    zloop_t* reactor,
    zsock_t* src,
    void* arg
){
    // unused parameters
    (void)reactor;
    (void)src;
    (void)arg;

    // terminate the reactor loop
    return -1;
}


/****
  Implementation
 */

// constructor
upsmgr_t*
upsmgr_new(
    modulectx_t* ctx
){
    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // allocate storage
    upsmgr_t* self = zmalloc(sizeof(upsmgr_t));
    assert(self);

    // create the container for the unit ID-to-IP address suffix mapping
    self->units = zhashx_new();
    assert(self->units);
    zhashx_set_destructor(self->units, (zhashx_destructor_fn*)ups_destroy);

    // create the units
    config_setting_t* cfg = modulectx_cfg(ctx);
    s_create_units(self, cfg);

    // get the UPS log file name
    const char* filename = DEFAULT_FILENAME;
    config_setting_lookup_string(cfg, CFG_FILENAME, &filename);

    // get the log file poll period
    self->period = DEFAULT_PERIOD;
    config_setting_lookup_int(cfg, CFG_PERIOD, &self->period);

    // get the auto-clear period
    self->autoclear = DEFAULT_AUTOCLEAR;
    config_setting_lookup_int(cfg, CFG_AUTOCLEAR, &self->autoclear);

    // open and truncate the file
    self->fp = fopen(filename, "w+e");
    if (!self->fp) {
        zsys_warning("[" MODULE_NAME "]: Failed to open %s: %m", filename);
        upsmgr_destroy(&self);
        return NULL;
    }

    // return the new object
    return self;
}

// destructor
void
upsmgr_destroy(
    upsmgr_t** p_self
){
    upsmgr_t* self = *p_self;
    if (self) {
        // close the file
        if (self->fp) {
            fclose(self->fp);
            self->fp = NULL;
        }

        // destroy the UPS units
        zhashx_destroy(&self->units);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the UPS manager
int
upsmgr_run(
    upsmgr_t* self,
    zsock_t* pipe
){
    // provide the pipe to each of the UPS units
    ups_t* unit = zhashx_first(self->units);
    while (unit) {
        // log the unit details
        zsys_info("[" MODULE_NAME "]: Monitoring %s (%s)",
              ups_id(unit), zhashx_cursor(self->units));

        // store the pipe
        ups_set_pipe(unit, pipe);

        // move to the next unit
        unit = zhashx_next(self->units);
    }

    // create the reactor
    zloop_t* reactor = zloop_new();
    assert(reactor);

    // set the ticket delay for auto-clearing faults
    zloop_set_ticket_delay(reactor, self->autoclear * 1000);

    // register the message receiver
    zloop_reader(reactor, pipe, s_recv, self);

    // register a timer to poll the file for data
    zloop_timer(reactor, self->period * 1000, 0, s_read, self);

    // start the reactor loop
    zloop_start(reactor);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
