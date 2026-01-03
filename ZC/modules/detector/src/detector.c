/**
 * detector.c   Vehicle detector.
 *
 *  Created on: 02-Oct-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "detector.h"
#include "event.h"
#include "lane.h"
#include "modulectx.h"
#include "params.h"
#include "scanner.h"


/****
  Data structures
 */

// the class definition
struct _detector {
    params_t*       params;         // the parameters
    zlistx_t*       scanners;       // the scanners
    zhashx_t*       lookup;         // the scanner lookup
    zlistx_t*       lanes;          // the lanes
    zsock_t*        pipe;           // the pipe to the application
};


/****
  Helpers
 */

// add a scanner
static void
s_add_scanner(
    detector_t* self,
    device_id_t id
){
    // create and store the scanner
    scanner_t* scanner = scanner_new(id, self->params);
    zlistx_add_end(self->scanners, scanner);

    // store a pointer to the scanner, indexed by name
    zhashx_insert(self->lookup, scanner_name(scanner), scanner);
}

// add a pair of scanners
static void
s_add_scanner_pair(
    detector_t* self,
    lane_id_t lane
){
    // add the entry scanner
    s_add_scanner(self, SCANNER_ENTRY(lane));

    // add the exit scanner
    s_add_scanner(self, SCANNER_EXIT(lane));
}

// create the scanners
static void
s_create_scanners(
    detector_t* self
){
    // create the container
    self->scanners = zlistx_new();
    zlistx_set_destructor(self->scanners,
          (zlistx_destructor_fn*)scanner_destroy);

    // create the lookup
    self->lookup = zhashx_new();

    // if we have a left shoulder
    if (params_left_shoulder(self->params)) {
        // add the left shoulder entry and exit scanners
        s_add_scanner_pair(self, LANE_LS);
    }

    // create the lane 1 entry scanner
    s_add_scanner(self, SCANNER_ENTRY(LANE_01));

    // iterate through the remaining lanes
    for (int lane = 2; lane <= params_num_lanes(self->params); ++lane) {
        // create the preceding straddle lane entry and exit scanners
        s_add_scanner_pair(self, LANE_PREV_STRADDLE(lane));

        // create the travel lane entry scanner
        s_add_scanner(self, SCANNER_ENTRY(lane));
    }

    // if we have a right shoulder
    if (params_right_shoulder(self->params)) {
        // add the right shoulder entry and exit scanners
        s_add_scanner_pair(self, LANE_RS);
    }
}

// find a scanner
static scanner_t*
s_find_scanner(
    detector_t* self,
    device_id_t id
){
    // find the scanner
    scanner_t* scanner = zlistx_first(self->scanners);
    while (scanner && scanner_id(scanner) != id)
        scanner = zlistx_next(self->scanners);

    // return the scanner
    return scanner;
}

// link a scanner to a lane
static void
s_link_scanner(
    detector_t* self,
    device_id_t id,
    lane_t* lane
){
    // make sure a scanner was specified
    if (id) {
        // find the scanner
        scanner_t* scanner = s_find_scanner(self, id);
        if (scanner) {
            // link the scanner to the lane
            scanner_add_lane(scanner, lane);
        }
        else
            zsys_warning("[" MODULE_NAME "]: Scanner ID %d not found", id);
    }
}

// add a lane
static void
s_add_lane(
    detector_t* self,
    lanecfg_t cfg
){
    // add the lane
    lane_t* lane = lane_new(cfg, self->params);
    assert(lane);
    zlistx_add_end(self->lanes, lane);

    // link each affected scanner to the lane
    s_link_scanner(self, cfg.presence.scanner, lane);
    s_link_scanner(self, cfg.timedPresence.scanner, lane);
    s_link_scanner(self, cfg.overheight.scanner, lane);
    s_link_scanner(self, cfg.preSovTrigger.scanner, lane);
    s_link_scanner(self, cfg.intraTripTrigger.scanner, lane);
}

// create the lanes
static void
s_create_lanes(
    detector_t* self
){
    // create the container for the lanes
    self->lanes = zlistx_new();
    zlistx_set_destructor(self->lanes,
          (zlistx_destructor_fn*)lane_destroy);

    // initialise the lane 1 configuration, assuming no left shoulder
    lanecfg_t lane1_cfg = {
        id:               LANE_01,
        presence:         { SCANNER_ENTRY(LANE_01), FIELD_A | FIELD_C },
        timedPresence:    { SCANNER_ENTRY(LANE_01), FIELD_A },
        overheight:       { SCANNER_ENTRY(LANE_01), FIELD_B },
        preSovTrigger:    { SCANNER_EXIT(LANE_12),  FIELD_A },
        intraTripTrigger: { SCANNER_EXIT(LANE_12),  FIELD_A },
    };

    // if we have a left shoulder
    if (params_left_shoulder(self->params)) {
        // create the left shoulder configuration
        lanecfg_t ls_cfg = {
            id:               LANE_LS,
            presence:         { SCANNER_ENTRY(LANE_LS), FIELD_A | FIELD_C },
            overheight:       { SCANNER_ENTRY(LANE_LS), FIELD_B },
            preSovTrigger:    { SCANNER_EXIT(LANE_LS),  FIELD_C },
            intraTripTrigger: { SCANNER_EXIT(LANE_LS),  FIELD_C },
        };

        // add the left shoulder lane
        s_add_lane(self, ls_cfg);

        // use the left shoulder exit scanner for lane 1 triggers
        lane1_cfg.preSovTrigger.scanner = SCANNER_EXIT(LANE_LS);
        lane1_cfg.preSovTrigger.fields = FIELD_B;
        lane1_cfg.intraTripTrigger.scanner = SCANNER_EXIT(LANE_LS);
        lane1_cfg.intraTripTrigger.fields = FIELD_B;
    }

    // add lane 1
    s_add_lane(self, lane1_cfg);

    // iterate through the remaining lanes
    for (int lane = 2; lane <= params_num_lanes(self->params); ++lane) {
        // identify entry/exit scanners on the preceding straddle
        lane_id_t straddle = LANE_PREV_STRADDLE(lane);
        device_id_t straddle_entry = SCANNER_ENTRY(straddle);
        device_id_t straddle_exit = SCANNER_EXIT(straddle);

        // the travel lane secondary trigger usually comes from the B
        // field of the preceding straddle exit scanner
        fieldset_t travel_lane_secondary = { straddle_exit, FIELD_B };

        // if the preceding straddle is an island
        if (straddle == params_island(self->params)) {
            // don't configure any triggers for the straddle...
            straddle_entry = 0;
            straddle_exit = 0;

            // ... and use the A field of the next straddle exit scanner
            // for the travel lane secondary trigger
            travel_lane_secondary.scanner =
                  SCANNER_EXIT(LANE_NEXT_STRADDLE(lane));
            travel_lane_secondary.fields = FIELD_A;
        }

        // create the configuration for the preceding straddle lane
        lanecfg_t straddle_cfg = {
            id:               straddle,
            presence:         { straddle_entry, FIELD_A | FIELD_C },
            overheight:       { straddle_entry, FIELD_B },
            preSovTrigger:    { straddle_exit,  FIELD_C },
            intraTripTrigger: { straddle_exit,  FIELD_C },
        };

        // add the straddle lane
        s_add_lane(self, straddle_cfg);

        // create the travel lane configuration
        lanecfg_t travel_cfg = {
            id:               lane,
            presence:         { SCANNER_ENTRY(lane), FIELD_A | FIELD_C },
            timedPresence:    { SCANNER_ENTRY(lane), FIELD_A },
            overheight:       { SCANNER_ENTRY(lane), FIELD_B },
            preSovTrigger:    travel_lane_secondary,
            intraTripTrigger: travel_lane_secondary,
        };

        // add the travel lane
        s_add_lane(self, travel_cfg);
    }

    // if we have a right shoulder
    if (params_right_shoulder(self->params)) {
        // create the right shoulder lane configuration
        lanecfg_t rs_cfg = {
            id:               LANE_RS,
            presence:         { SCANNER_ENTRY(LANE_RS), FIELD_A | FIELD_C },
            overheight:       { SCANNER_ENTRY(LANE_RS), FIELD_B },
            preSovTrigger:    { SCANNER_EXIT(LANE_RS),  FIELD_C },
            intraTripTrigger: { SCANNER_EXIT(LANE_RS),  FIELD_C },
        };

        // add the right shoulder lane
        s_add_lane(self, rs_cfg);
    }

    // set left/right lane pointers
    lane_t* prev = zlistx_first(self->lanes);
    lane_t* this = zlistx_next(self->lanes);
    while (this) {
        // register the previous lane as left of this one
        lane_set_left(this, prev);

        // register this lane as right of the previous one
        lane_set_right(prev, this);

        // move to the next lane
        prev = this;
        this = zlistx_next(self->lanes);
    }
}

// create the scanner field checks for an entry scanner
static void
s_create_entry_checks(
    detector_t* self,
    scanner_t* scanner
){
    // find an adjacent entry scanner to check this one
    lane_id_t lane = DEVICE_LANE(scanner_id(scanner));

    // for the left shoulder lane, use lane 1
    lane_id_t checker_lane = lane == LANE_LS? LANE_01:
          // for right shoulder lane, use the final travel lane
          lane == LANE_RS? params_num_lanes(self->params):
          // for straddle lanes, use the preceding travel lane
          LANE_IS_STRADDLE(lane)? LANE_PREV_TRAVEL(lane):
          // for all but lane 1, use the preceding straddle
          lane != LANE_01? LANE_PREV_STRADDLE(lane):
          // for lane 1, use left shoulder if we have one
          params_left_shoulder(self->params)? LANE_LS:
          // lane 1 but no left shoulder - use first straddle
          LANE_12;

    // if the checker lane is an island
    lane_id_t island = params_island(self->params);
    if (island && checker_lane == island) {
        // use the following straddle instead of the preceding one
        checker_lane = LANE_NEXT_STRADDLE(lane);
    }

    // find the adjacent entry scanner which will check this one
    device_id_t checker_id = SCANNER_ENTRY(checker_lane);
    scanner_t* checker = s_find_scanner(self, checker_id);
    if (!checker) {
        zsys_warning("[" MODULE_NAME "]: Adjacent scanner 0x%04X not found "
              "for %s", checker_id, scanner_name(scanner));
        return;
    }

    // field A is checked by field C of the adjacent scanner
    scanner_add_check(scanner, 0, FIELD_A, checker, FIELD_C);

    // field C is checked by field A of the *same* scanner
    scanner_add_check(scanner, 2, FIELD_C, scanner, FIELD_A);
}

// create the scanner field checks for an exit scanner
static void
s_create_exit_checks(
    detector_t* self,
    scanner_t* scanner
){
    // exit scanners are checked by the corresponding entry scanner
    device_id_t checker_id = SCANNER_ENTRY(DEVICE_LANE(scanner_id(scanner)));

    // find the entry scanner which will check the exit scanner
    scanner_t* checker = s_find_scanner(self, checker_id);
    if (!checker) {
        zsys_warning("[" MODULE_NAME "]: No corresponding entry scanner "
              "0x%04X for %s", checker_id, scanner_name(scanner));
        return;
    }

    // the exit scanner fields are checked by fields A and C of the checker
    scanner_add_check(scanner, 0, FIELD_A | FIELD_B | FIELD_C,
          checker, FIELD_A | FIELD_C);
}

// create the scanner field checks
static void
s_create_checks(
    detector_t* self
){
    // iterate through a a shallow copy of the scanner list - the
    // s_create_*_checks methods use s_find_scanner, which in turn uses
    // the scanner list iterator
    zlistx_t* scanners = zlistx_dup(self->scanners);
    zlistx_set_destructor(scanners, NULL);
    lane_id_t island = params_island(self->params);
    scanner_t* scanner = zlistx_first(scanners);
    while (scanner) {
        // check only if the scanner lane is not an island
        device_id_t id = scanner_id(scanner);
        if (!island || DEVICE_LANE(id) != island) {
            // checks depend on scanner type
            if (DEVICE_SUBTYPE(id) == SCANNER_TYPE_EXIT)
                s_create_exit_checks(self, scanner);
            else {
                s_create_entry_checks(self, scanner);
            }
        }

        // move to the next scanner
        scanner = zlistx_next(scanners);
    }

    // destroy the shallow list copy
    zlistx_destroy(&scanners);
}

// handle a field state change
static void
s_field(
    void* receiver,
    event_t* event
){
    // receive the scanner name and field state
    zmsg_t* msg = event_msg(event);
    char* name = zmsg_popstr(msg);
    char* field_str = zmsg_popstr(msg);
    if (!name || !field_str) {
        event_set_error(event, "Malformed FIELD message");
        return;
    }

    // find the scanner
    detector_t* self = receiver;
    scanner_t* scanner = zhashx_lookup(self->lookup, name);
    if (scanner) {
        // process the state change
        zloop_t* reactor = event_reactor(event);
        if (scanner_process_state(scanner, atoi(field_str), reactor)) {
            // there was a state change - write out the new state
            char* state = scanner_print(scanner);
            zsys_debug("[" MODULE_NAME "]: %s", state);
            zstr_free(&state);
        }
    }
    else
        zsys_warning("[" MODULE_NAME "]: Scanner %s not found", name);

    // free the received data
    zstr_free(&name);
    zstr_free(&field_str);
}
    

/****
  Implementation
 */

// constructor
detector_t*
detector_new(
    modulectx_t* ctx
){
    // allocate space
    detector_t* self = zmalloc(sizeof(detector_t));
    assert(self);

    // set the module name
    modulectx_set_name(ctx, MODULE_NAME);

    // load the toll zone parameters
    self->params = params_new(modulectx_cfg(ctx));

    // create the scanners
    s_create_scanners(self);

    // create the lanes
    s_create_lanes(self);

    // create the scanner field checks
    s_create_checks(self);

    // register for FIELD messages
    modulectx_register(ctx, "FIELD");

    // return the new object
    return self;
}

// destructor
void
detector_destroy(
    detector_t** p_self
){
    detector_t* self = *p_self;
    if (self) {
        // destroy the scanner lookup
        zhashx_destroy(&self->lookup);

        // destroy the scanners
        zlistx_destroy(&self->scanners);

        // destroy the lanes
        zlistx_destroy(&self->lanes);

        // destroy the parameters
        params_destroy(&self->params);

        // free our storage
        free(self);
        *p_self = NULL;
    }
}

// run the detector
int
detector_run(
    detector_t* self,
    zsock_t* pipe
){
    // pass the pipe to the scanners
    scanner_t* scanner = zlistx_first(self->scanners);
    while (scanner) {
        // store the pipe
        scanner_set_pipe(scanner, pipe);

        // move to the next scanner
        scanner = zlistx_next(self->scanners);
    }

    // pass the pipe to the lanes
    lane_t* lane = zlistx_first(self->lanes);
    while (lane) {
        // store the pipe
        lane_set_pipe(lane, pipe);

        // move to the next lane
        lane = zlistx_next(self->lanes);
    }

    // create the reactor
    zloop_t* reactor = zloop_new();
    assert(reactor);

    // set the ticket delay for the scanner field stuck high checks
    msec_t stuck_high_alert = params_stuck_high_alert(self->params) * 1000;
    zloop_set_ticket_delay(reactor, stuck_high_alert);

    // create the router
    router_t* router = router_new();
    router_add(router, "FIELD", handler_new(s_field, self));

    // start receiving events
    router_start(router, pipe, reactor);

    // start the reactor loop
    zloop_start(reactor);

    // destroy the router
    router_destroy(&router);

    // destroy the reactor
    zloop_destroy(&reactor);

    // return successfully
    return 0;
}
