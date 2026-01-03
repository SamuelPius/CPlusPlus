/**
 * aegupsmgr.c  UPS manager module for the AEG UPS.
 *
 *  Created on: 26-Sep-2024
 *      Author: procters
 */

#include "zcphase2.h"

#include "modulectx.h"
#include "aegups.h"
#include "aegupsmgr.h"


/****
  Constants
 */

#define CFG_FILENAME            "filename"
#define CFG_PERIOD              "period"
#define CFG_AUTOCLEAR           "autoclear"

#define DEFAULT_FILENAME        "/var/log/upslog"
#define DEFAULT_PERIOD          30
#define DEFAULT_AUTOCLEAR       600

#define AEG_MSG                 "GXSERVE"


/****
  Data structures
 */

// the class
struct _aegupsmgr {
    zhashx_t*       units;              // the UPS units
    zsock_t*        pipe;               // the pipe to the application
    const char*     filename;           // the name of the file to monitor
    FILE*           fp;                 // the UPS log file handle
    char            buf[BUFSIZ];        // the read buffer
    int             period;             // the file poll period, sec
    int             autoclear;          // the auto-clear period, sec
};


/****
  Helpers
 */

// process a line from the UPS log file
static void
s_process_line(
    aegupsmgr_t* self,
    zloop_t* reactor
){
    // make sure we have some relevant data
    char* data = strstr(self->buf, AEG_MSG);
    if (!data)
        return;

    // search backwards to find the delimiter of the device ID
    char* device = data - 2;
    *(data - 1) = '\0';
    while (device >= self->buf && *device != ' ' && *device != '.')
        --device;

    // if we didn't find the device ID, ignore the line
    if (device < self->buf) {
        // ignore the line
        zsys_info("[" MODULE_NAME "]: Ignoring malformed message");
        return;
    }

    // find the UPS unit
    const char* id = device + 1;
    aegups_t* unit = zhashx_lookup(self->units, id);
    if (!unit) {
        // if not found, create and store it
        unit = aegups_new(id, self->pipe);
        zhashx_insert(self->units, id, unit);
    }

    // process the data
    aegups_process(unit, data, reactor);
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

    // we must perform a seek between output and input

    // try to read a line - we must perform a seek between output and input
    aegupsmgr_t* self = arg;
    zsys_debug("[" MODULE_NAME "]: Checking %s for data", self->filename);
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
aegupsmgr_t*
aegupsmgr_new(
    modulectx_t* ctx
){
    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // allocate storage
    aegupsmgr_t* self = zmalloc(sizeof(aegupsmgr_t));
    assert(self);

    // create the container for the UPS units
    self->units = zhashx_new();
    assert(self->units);
    zhashx_set_destructor(self->units, (zhashx_destructor_fn*)aegups_destroy);

    // get the UPS log file name
    const config_setting_t* cfg = modulectx_cfg(ctx);
    self->filename = DEFAULT_FILENAME;
    config_setting_lookup_string(cfg, CFG_FILENAME, &self->filename);

    // get the log file poll period
    self->period = DEFAULT_PERIOD;
    config_setting_lookup_int(cfg, CFG_PERIOD, &self->period);

    // get the auto-clear period
    self->autoclear = DEFAULT_AUTOCLEAR;
    config_setting_lookup_int(cfg, CFG_AUTOCLEAR, &self->autoclear);

    // open and truncate the file
    self->fp = fopen(self->filename, "w+e");
    if (!self->fp) {
        zsys_warning("[" MODULE_NAME "]: Failed to open %s: %m",
              self->filename);
        aegupsmgr_destroy(&self);
        return NULL;
    }

    // return the new object
    return self;
}

// destructor
void
aegupsmgr_destroy(
    aegupsmgr_t** p_self
){
    aegupsmgr_t* self = *p_self;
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
aegupsmgr_run(
    aegupsmgr_t* self,
    zsock_t* pipe
){
    // store the pipe
    self->pipe = pipe;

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
    zsys_notice("[" MODULE_NAME "]: Monitoring file %s", self->filename);
    zloop_start(reactor);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
