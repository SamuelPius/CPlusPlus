/**
 * lms511cal.c  LMS-511 calibration module.
 *
 *  Created on: 02-Aug-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "io.h"
#include "lms511cal.h"
#include "modulectx.h"
#include "router.h"
#include "scancfg.h"


/****
  Constants
 */

#define CFG_LANE                "lane"      // cfg token for scanner lane
#define CFG_ADDR                "addr"      // config token for IP addr
#define CFG_PORT                "port"      // config token for port
#define CFG_MIN_DISTANCE        "minimum"   // minimum pavement distance

#define DEFAULT_MIN_DISTANCE    600         // default minimum distance

#define CMD_START               "sEN LMDscandata 1" // start command


/****
  Data structures
 */

// the class
struct _lms511cal {
    char*       name;               // the module name
    int         lane;               // the lane ID
    scancfg_t*  cfg;                // the scanner configuration
    int         minHeight;          // min height to treat as pavement
    zsock_t*    pipe;               // pipe to the application
    io_t*       io;                 // the I/O processor
    int         sum;                // the sum of heights
    int         numMeasurements;    // number of height measurements
    int         numScans;           // total number of scans
};


/****
  Helpers
 */

// telegram handler function
static int
s_process_telegram(
    void* receiver,
    const char* data,
    void* arg
){
    // unused parameters
    (void)arg;

    // read telegram counter and scan counter, ignoring command type,
    // command, version number, device number, serial number, and
    // device status
    lms511cal_t* self = receiver;
    int telegram_idx;
    int scan_idx;
    int consumed;
    zsys_debug("[%s]: Processing measurements", self->name);
    if (sscanf(data, "%*s %*s %*X %*X %*X %*X %*X %X %X %n",
          &telegram_idx, &scan_idx, &consumed) < 2) {
        // something went wrong - ignore the data
        zsys_warning("[%s]: Ignoring data: %s", self->name, data);
        return 0;
    }

    // skip what we've read
    data += consumed;

    // find the distance data
    static const char DISTANCES[] = "DIST1";
    data = strstr(data, DISTANCES);
    if (!data) {
        zsys_warning("[%s]: No distance data: %s", self->name, data);
        return 0;
    }

    // skip past the distances token
    data += strlen(DISTANCES) + 1;

    // read scale factor and number of measurements, ignoring offset,
    // start angle, and step size
    int scale_factor;
    int num_measurements;
    if (sscanf(data, "%X %*X %*X %*X %X %n",
          &scale_factor, &num_measurements, &consumed) < 2) {
        // something went wrong - ignore the data
        zsys_warning("[%s]: Ignoring data: %s", self->name, data);
        return 0;
    }

    // skip past the parameters
    data += consumed;

    // measurement unit is either 1mm or 2mm, depending on scale factor
    int unit = scale_factor == LMS511_SCALE_FACTOR_TWO? 2: 1;

    // process the measurements
    double angle = self->cfg->startAngle;
    for (int i = 0; i < num_measurements; ++i) {
        // read the measurement
        unsigned short measurement;
        sscanf(data, "%hX %n", &measurement, &consumed);

        // if non-zero
        if (measurement) {
            // find height in centimetres
            int height = (measurement * unit / 10) * sin(angle);
            if (height >= self->minHeight) {
                // add the measurement
                self->sum += height;
                ++self->numMeasurements;
            }
        }

        // skip past the measurement
        data += consumed;

        // increase angle by angle interval
        angle += self->cfg->angleInterval;
    }

    // increment number of scans
    if (!(++self->numScans % 100)) {
        // make sure we have some acceptable measurements
        if (self->numMeasurements) {
            // report the calibrated height
            zsys_notice("[%s]: After %d scans, height is %dcm (%d "
                  "measurements)", self->name, self->numScans,
                  self->sum / self->numMeasurements,
                  self->numMeasurements);
        }
        else {
            // no measurements greater than minimum pavement distance
            zsys_warning("[%s]: After %d scans, no measurements exceed "
                  "the minimum distance of %dcm", self->name,
                  self->numScans, self->minHeight);
        }
    }

    // return successfully
    return 0;
}


/****
  Implementation
 */

// constructor
lms511cal_t*
lms511cal_new(
    modulectx_t* ctx
){
    // get the lane ID
    const config_setting_t* cfg = modulectx_cfg(ctx);
    int lane = -1;
    config_setting_lookup_int(cfg, CFG_LANE, &lane);
    if (lane < 0) {
        zsys_warning("lms511cal: No lane ID specified");
        return NULL;
    }

    // get the IP address
    const char* ipaddr;
    if (!config_setting_lookup_string(cfg, CFG_ADDR, &ipaddr)) {
        zsys_warning("lms511: No IP address specified");
        return NULL;
    }

    // get the port
    int port = LMS511_DEFAULT_PORT;
    config_setting_lookup_int(cfg, CFG_PORT, &port);

    // allocate storage
    lms511cal_t* self = zmalloc(sizeof(lms511cal_t));
    assert(self);

    // store the lane ID
    self->lane = lane;

    // generate the module name
    self->name = zsys_sprintf("Scanner%02dE", lane);

    // set the module name
    modulectx_set_name(ctx, self->name);

    // get the minimum distance to use as pavement
    self->minHeight = DEFAULT_MIN_DISTANCE;
    config_setting_lookup_int(cfg, CFG_MIN_DISTANCE, &self->minHeight);

    // read the scanner configuration
    self->cfg = scancfg_new(cfg);

    // create the telegram handler
    msghandler_t* telegram = msghandler_new(s_process_telegram, self);

    // create the I/O processor
    sockaddr_t* addr = sockaddr_new(ipaddr, port);
    assert(addr);
    self->io = io_new(self->name, addr, CMD_START, telegram, NULL);
    assert(self->io);

    // return the new object
    return self;
}

// destructor
void
lms511cal_destroy(
    lms511cal_t** p_self
){
    lms511cal_t* self = *p_self;
    if (self) {
        // destroy the I/O processor
        io_destroy(&self->io);

        // destroy the scanner configuration
        scancfg_destroy(&self->cfg);

        // free the module name
        zstr_free(&self->name);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// run the module
int
lms511cal_run(
    lms511cal_t* self,
    zsock_t* pipe
){
    // store the pipe to the application
    self->pipe = pipe;

    // create the reactor
    zloop_t* reactor = zloop_new();

    // create the router (just to handle termination)
    router_t* router = router_new();
    router_start(router, pipe, reactor);

    // start the I/O processor
    io_start(self->io, pipe, reactor);

    // start the reactor
    zsys_info("[%s]: Entering control loop", self->name);
    zloop_start(reactor);

    // stop the I/O processor
    io_stop(self->io, reactor);

    // destroy the router
    router_destroy(&router);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
