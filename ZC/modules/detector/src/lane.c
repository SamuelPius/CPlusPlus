/**
 * lane.c       Lane definition.
 *
 *  Created on: 04-Oct-2016
 *      Author: procters
 */


#include "zcphase2.h"

#include "event.h"
#include "lane.h"
#include "params.h"


/****
  Constants
 */

// lock bits for a locked lane
#define         LOCKED_FROM_LEFT        0x1
#define         LOCKED_FROM_RIGHT       0x2

// enumeration of presence types
typedef enum _presence {
    PRESENCE_NONE,
    PRESENCE_TIMED,
    PRESENCE_PRESENT
} presence_t;


/****
  Data structures
 */

// the class definition
struct _lane {
    lanecfg_t           cfg;              // the lane configuration
    params_t*           params;           // configuration parameters
    zsock_t*            pipe;             // the pipe to the application
    lane_t*             left;             // the lane to the left
    lane_t*             right;            // the lane to the right
    bool                overheight;       // overheight indication
    bool                intraTripSent;    // intra-trip trigger sent
    int                 locked;           // lane locked indication
    presence_t          state;            // presence state
    int                 presenceTimer;    // presence timer
};


/****
  Helpers
 */

// clear the presence timer
static void
s_clear_presence_timer(
    lane_t* self,
    zloop_t* reactor
){
    // if we're in the timed presence state
    if (self->state == PRESENCE_TIMED) {
        // stop and clear the presence timer
        zloop_timer_end(reactor, self->presenceTimer);
        self->presenceTimer = -1;

        // reset state to no presence
        self->state = PRESENCE_NONE;
    }
}

// process a start-of-vehicle
static void
s_sov(
    lane_t* self,
    msec_t time,
    zloop_t* reactor
){
    // clear presence timer
    s_clear_presence_timer(self, reactor);

    // mark vehicle present
    self->state = PRESENCE_PRESENT;

    // if there is a lane to the left of this one
    if (self->left) {
        // lock the lane
        self->left->locked |= LOCKED_FROM_RIGHT;

        // clear presence in the lane
        s_clear_presence_timer(self->left, reactor);
    }

    // if there is a lane to the right of this one
    if (self->right) {
        // lock the lane
        self->right->locked |= LOCKED_FROM_LEFT;

        // clear presence in the lane
        s_clear_presence_timer(self->right, reactor);
    }

    // start-of-vehicle - start the scanner
    zsys_info("[Lane%02d]: SOV at %lld", self->cfg.id, time);
    zstr_sendfm(self->pipe, "Scanner%02dE_START", self->cfg.id);
    zsock_send(self->pipe, "8", time);

    // publish the start-of-vehicle timestamp
    zstr_sendm(self->pipe, "STATE");
    zstr_sendfm(self->pipe, "Scanner%02dE/Vehicle", self->cfg.id);
    zstr_sendf(self->pipe, "SOV/%ld", time);
}

// process an end-of-vehicle
static void
s_eov(
    lane_t* self,
    msec_t time,
    zloop_t* reactor
){
    // unused parameters
    (void)reactor;

    // end-of-vehicle - stop the measurement scanner
    zsys_info("[Lane%02d]: EOV at %lld", self->cfg.id, time);
    zstr_sendfm(self->pipe, "Scanner%02dE_STOP", self->cfg.id);
    zsock_send(self->pipe, "8", time);

    // publish the end-of-vehicle timestamp
    zstr_sendm(self->pipe, "STATE");
    zstr_sendfm(self->pipe, "Scanner%02dE/Vehicle", self->cfg.id);
    zstr_sendf(self->pipe, "EOV/%ld", time);

    // reset lane state
    self->state = PRESENCE_NONE;
    self->overheight = false;
    self->intraTripSent = false;

    // if we have a lane to the left of this one
    if (self->left) {
        // clear the "locked from right" bit
        self->left->locked &= ~LOCKED_FROM_RIGHT;
    }

    // if we have a lane to the right of this one
    if (self->right) {
        // clear the "locked from left" bit
        self->right->locked &= ~LOCKED_FROM_LEFT;
    }
}

// check if any of the mask bits have changed in the event
static bool
s_changed(
    fieldevent_t* event,
    fieldset_t* mask
){
    // same scanner, some fields changed
    return event->state.scanner == mask->scanner &&
          (event->changed & mask->fields);
}

// check if a given set of bits has just gone high
static bool
s_gone_high(
    fieldevent_t* event,
    fieldset_t* mask
){
    // same scanner, some fields changed, all fields high
    return s_changed(event, mask) &&
          (event->state.fields & mask->fields) == mask->fields;
}

// check if a given set of bits has just gone low
static bool
s_gone_low(
    fieldevent_t* event,
    fieldset_t* mask
){
    // same scanner, some fields changed, all fields low
    return s_changed(event, mask) &&
          (event->state.fields & mask->fields) == 0;
}

// handle presence timer expiry
static int
s_present(
    zloop_t* reactor,
    int timer_id,
    void* arg
){
    // unused parameters
    (void)timer_id;

    // it's a start of vehicle
    lane_t* self = arg;
    msec_t time = zclock_time();
    zsys_debug("[Lane%02d]: Presence timer expired at %lld",
          self->cfg.id, time);
    s_sov(self, time, reactor);

    // return successfully
    return 0;
}

// process an event while no vehicle is present
static void
s_presence_none(
    lane_t* self,
    fieldevent_t* event,
    zloop_t* reactor
){
    // if we're not locked
    if (!self->locked) {
        // if presence bits changed to high
        if (s_gone_high(event, &self->cfg.presence)) {
            // it's a start of vehicle
            s_sov(self, event->time, reactor);
        }

        // else if timed presence bits changed to high
        else if (s_gone_high(event, &self->cfg.timedPresence)) {
            // move to timed presence state
            zsys_debug("[Lane%02d]: Starting presence timer at %lld",
                  self->cfg.id, event->time);
            self->state = PRESENCE_TIMED;

            // start the presence timer
            int timeout = params_timed_presence(self->params);
            self->presenceTimer = zloop_timer(reactor, timeout, 1,
                  s_present, self);
        }
    }
}

// process an event while we're in a timed presence state
static void
s_presence_timed(
    lane_t* self,
    fieldevent_t* event,
    zloop_t* reactor
){
    // if presence bits went high, and we're not locked
    if (s_gone_high(event, &self->cfg.presence) && !self->locked) {
        // it's a start of vehicle
        s_sov(self, event->time, reactor);
    }
    // else if presence bits went low
    else if (s_gone_low(event, &self->cfg.timedPresence)) {
        // no vehicle, so clear the presence timer
        s_clear_presence_timer(self, reactor);
    }
}

// process an event while a vehicle is present
static void
s_presence_present(
    lane_t* self,
    fieldevent_t* event,
    zloop_t* reactor
){
    // if presence bits changed to low
    if (s_gone_low(event, &self->cfg.presence)) {
        // it's an end of vehicle
        s_eov(self, event->time, reactor);
    }
}


/****
  Implementation
 */

// constructor
lane_t*
lane_new(
    lanecfg_t cfg,
    params_t* params
){
    // allocate storage
    lane_t* self = zmalloc(sizeof(lane_t));
    assert(self);

    // populate structure
    self->cfg = cfg;
    self->params = params;
    self->presenceTimer = -1;

    // return the new object
    return self;
}

// destructor
void
lane_destroy(
    lane_t** p_self
){
    lane_t* self = *p_self;
    if (self) {
        // free our storage
        free(self);
        *p_self = NULL;
    }
}

// store the pipe to the application
void
lane_set_pipe(
    lane_t* self,
    zsock_t* pipe
){
    self->pipe = pipe;
}

// set the lane to the left of this one
void
lane_set_left(
    lane_t* self,
    lane_t* left
){
    // if this is the right shoulder and right shoulder doesn't lock
    if (self->cfg.id == LANE_RS && !params_rs_locks_slow(self->params)) {
        // do nothing
        return;
    }

    // store a pointer to the lane to our left
    self->left = left;
}

// set the lane to the right of this one
void
lane_set_right(
    lane_t* self,
    lane_t* right
){
    // if this is the left shoulder and left shoulder doesn't lock
    if (self->cfg.id == LANE_LS && !params_ls_locks_fast(self->params)) {
        // do nothing
        return;
    }

    // store a pointer to the lane to our right
    self->right = right;
}

// process a state change event for this lane
void
lane_process_state(
    lane_t* self,
    fieldevent_t* event,
    zloop_t* reactor
){
    switch (self->state) {
        case PRESENCE_NONE:
            // no vehicle currently present
            s_presence_none(self, event, reactor);
            break;

        case PRESENCE_TIMED:
            // presence timer is running
            s_presence_timed(self, event, reactor);
            break;

        case PRESENCE_PRESENT:
            // vehicle is currently present
            s_presence_present(self, event, reactor);
            break;
    }

    // if a vehicle is now present
    bool vehicle = (self->state == PRESENCE_PRESENT);
    if (vehicle) {
        // if any of the overheight bits are set
        if (s_changed(event, &self->cfg.overheight) &&
              (event->state.fields & self->cfg.overheight.fields)) {
            // set overheight
            zsys_debug("[Lane%02d]: Overheight at %lld", self->cfg.id,
                  event->time);
            self->overheight = true;
        }

        // if the intra-trip trigger is seen for the first time
        if (s_gone_high(event, &self->cfg.intraTripTrigger) &&
              !self->intraTripSent) {
            // create the lane event
            zsys_debug("[Lane%02d]: Intra-trip trigger at %lld",
                  self->cfg.id, event->time);
            laneevt_t evt = {
                lane: self->cfg.id,
                timestamp: event->time,
            };

            // send the intra-trip trigger message to our parent
            zsock_send(self->pipe, "ssb", "PARENT", "INTRA_TRIP_TRIGGER",
                  &evt, sizeof evt);

            // remember that we sent it
            self->intraTripSent = true;
        }
    }

    // if no vehicle, or we are generating pre-SOVs within a trip
    if (!vehicle || params_pre_sov_in_trip(self->params)) {
        // if the pre-SOV trigger has just gone high
        if (s_gone_high(event, &self->cfg.preSovTrigger)) {
            // create the lane event
            zsys_debug("[Lane%02d]: Pre-SOV trigger at %lld",
                  self->cfg.id, event->time);
            laneevt_t evt = {
                lane: self->cfg.id,
                timestamp: event->time,
            };

            // send the pre-SOV trigger message to our parent
            zsock_send(self->pipe, "ssb", "PARENT", "PRE_SOV_TRIGGER",
                  &evt, sizeof evt);
        }
    }
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// declare constants
#define SCANNER_ID      1
#define FIELDS          FIELD_A
#define TIMESTAMP       1

const int TIMER_ID = 1; 

// a field mask
const fieldset_t FIELD_MASK = { .scanner = SCANNER_ID, .fields = FIELDS };

// a "field gone high" event
const fieldevent_t FIELD_HIGH_EVENT = {
    .state = { .scanner = SCANNER_ID, .fields = FIELDS },
    .changed = FIELDS,
    .time = TIMESTAMP,
};

// a "field gone low" event
const fieldevent_t FIELD_LOW_EVENT = {
    .state = { .scanner = SCANNER_ID, .fields = 0 },
    .changed = FIELDS,
    .time = TIMESTAMP,
};


/****
  Helpers
 */

// setup function for start-of-vehicle and end-of-vehicle
static void
s_setup_sov_eov(
    const char* string
){
    // send sov/eov
    will_return(__wrap_zstr_sendfm, string);
    will_return(__wrap_zstr_sendfm, "Vehicle");
}


/****
 * Wrapper functions
 */

// wrap the params_timed_presence() function
int
__wrap_params_timed_presence(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return timeout
    return 1;
}

// wrap the params_rs_locks_slow() function
int
__wrap_params_rs_locks_slow(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return false
    return false;
}

// wrap the params_ls_locks_fast() function
int
__wrap_params_ls_locks_fast(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return false
    return false;
}

// wrap the params_pre_sov_in_trip() function
int
__wrap_params_pre_sov_in_trip(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return false
    return false;
}

// wrap the zloop_timer() function
int
__wrap_zloop_timer(
    zloop_t *self,
    size_t delay,
    size_t times,
    zloop_timer_fn handler,
    void *arg
){
    // unchecked parameters
    (void)self;
    (void)delay;
    (void)times;
    (void)arg;

    // checked expected parameters
    assert_ptr_equal(handler, s_present);

    // return timer ID
    return TIMER_ID;
}

// wrap the zloop_timer_end() function
int
__wrap_zloop_timer_end(
    zloop_t* self,
    int timer_id
){
    // unchecked parameters
    (void)self;

    // check expected parameters
    assert_int_equal(timer_id, TIMER_ID);

    // return successfully
    return 0;
}

// wrap the zsys_info() function
void
__wrap_zsys_info(
    const char* format,
    ...
){
    // unchecked parameters
    (void)format;
}

// wrap the zstr_sendf() function
int
__wrap_zstr_sendf(
    void* dest,
    const char* format,
    ...
){
    // unchecked parameters
    (void)dest;
    (void)format;

    // return successfully
    return 0;
}

// wrap the zstr_sendfm() function
int
__wrap_zstr_sendfm(
    void* dest,
    const char* format,
    ...
){
    // unchecked parameters
    (void)dest;

    // get the messages and check message parameters
    assert_non_null(strstr(format, mock_type(const char*)));

    // return successfully
    return 0;
}

// wrap the zstr_sendm() function
int
__wrap_zstr_sendm(
    void* dest,
    const char* string
){
    // unchecked parameters
    (void)dest;
    (void)string;

    // return successfully
    return 0;
}

// wrap the zsock_send() function
int
__wrap_zsock_send(
    void* self,
    const char* picture,
    ...
){
    // unchecked parameters
    (void)self;

    // check if we want to verify a trigger
    if (streq(picture, "ssb")) {
        // extract trigger arguments for verification
        va_list argptr;
        va_start(argptr, picture);
        const char* dest = va_arg(argptr, const char*);
        const char* type = va_arg(argptr, const char*);

        // check the arguments are as expected
        check_expected(dest);
        check_expected(type);

        // dispose of the argument list iterator
        va_end(argptr);
    }

    // return successfully
    return 0;
}


/****
 * Tests
 */

// test s_clear_presence_timer() method
static void
s_test_s_clear_presence_timer(
    void** state
){
    // unused parameter
    (void)state;

    // Test - clear the presence timer
    lane_t self = { .state = PRESENCE_TIMED, .presenceTimer = TIMER_ID };
    s_clear_presence_timer(&self, NULL);

    // Result 1 - presence timer is reset
    assert_int_equal(self.presenceTimer, -1);

    // Result 2 - state is reset to no presence
    assert_int_equal(self.state, PRESENCE_NONE);
}

// test s_sov() method
static void
s_test_s_sov(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - send the start-of-vehicle
    s_setup_sov_eov("START");

    // Test - process the start-of-vehicle with lanes on both sides
    lane_t left = {
        .locked = 0,
        .state = PRESENCE_TIMED,
        .presenceTimer = TIMER_ID
    };
    lane_t right = {
        .locked = 0,
        .state = PRESENCE_TIMED,
        .presenceTimer = TIMER_ID
    };
    lane_t self = {
        .left = &left,
        .right = &right,
        .state = PRESENCE_TIMED,
        .presenceTimer = TIMER_ID
    };
    s_sov(&self, TIMESTAMP, NULL);

    // Result 1 - lane presence state is changed to vehicle present
    assert_int_equal(self.state, PRESENCE_PRESENT);

    // Result 2 - left lane is locked
    assert_int_equal(self.left->locked, LOCKED_FROM_RIGHT);

    // Result 3 - right lane is locked
    assert_int_equal(self.right->locked, LOCKED_FROM_LEFT);

    // Result 4 - presence timer is reset for this lane
    assert_int_equal(self.presenceTimer, -1);

    // Result 5 - presence timer is reset for the left lane
    assert_int_equal(self.left->presenceTimer, -1);

    // Result 6 - presence timer is reset for the right lane
    assert_int_equal(self.right->presenceTimer, -1);
}

// test s_eov() method
static void
s_test_s_eov(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - stop the measurement scanner
    s_setup_sov_eov("STOP");

    // Test - process an end-of-vehicle
    lane_t left = { .locked = LOCKED_FROM_RIGHT, .state = PRESENCE_TIMED };
    lane_t right = { .locked = LOCKED_FROM_LEFT, .state = PRESENCE_TIMED };
    lane_t self = {
        .left = &left,
        .right = &right,
        .state = PRESENCE_PRESENT
    };
    s_eov(&self, TIMESTAMP, NULL);

    // Result 1 - lane presence state is reset to no presence
    assert_int_equal(self.state, PRESENCE_NONE);

    // Result 2 - overheight and intraTripSent are reset to false
    assert_false(self.overheight);
    assert_false(self.intraTripSent);

    // Result 3 - lock is cleared from left lane
    assert_int_equal(self.left->locked, 0);

    // Result 4 - lock is cleared from right lane
    assert_int_equal(self.right->locked, 0);
}

// test s_changed() method
static void
s_test_s_changed(
    void** state
){
    // unused parameter
    (void)state;

    // Test - check if any of the mask bits have changed in the event
    fieldevent_t event = FIELD_HIGH_EVENT;
    fieldset_t mask = FIELD_MASK;
    bool rc = s_changed(&event, &mask);

    // Result - masked bits is changed
    assert_true(rc);
}

// test s_gone_high() method
static void
s_test_s_gone_high(
    void** state
){
    // unused parameter
    (void)state;

    // Test - check if a given set of bits has just gone high
    fieldevent_t event = FIELD_HIGH_EVENT;
    fieldset_t mask = FIELD_MASK;
    bool rc = s_gone_high(&event, &mask);

    // Result - returns true
    assert_true(rc);
}

// test s_gone_low() method
static void
s_test_s_gone_low(
    void** state
){
    // unused parameter
    (void)state;

    // Test - check if a given set of bits has just gone low
    fieldevent_t event = FIELD_LOW_EVENT;
    fieldset_t mask = FIELD_MASK;
    bool rc = s_gone_low(&event, &mask);

    // Result - returns true
    assert_true(rc);
}

// test s_present() method
static void
s_test_s_present(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - send the start-of-vehicle
    s_setup_sov_eov("START");

    // Test - handle presence timer expiry
    lane_t self = {
        .left = NULL,
        .right = NULL,
        .state = PRESENCE_TIMED,
        .presenceTimer = TIMER_ID
    };
    int rc = s_present(NULL, 0, &self);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - presence timer is reset
    assert_int_equal(self.presenceTimer, -1);

    // Result 3 - lane presence state is changed to vehicle present
    assert_int_equal(self.state, PRESENCE_PRESENT);
}

// test s_presence_none() method
static void
s_test_s_presence_none(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - send the start-of-vehicle
    s_setup_sov_eov("START");

    // Test - process an event while no vehicle is present
    lane_t self = {
        .locked = 0,
        .cfg = { .presence = FIELD_MASK },
        .state = PRESENCE_NONE,
        .presenceTimer = TIMER_ID
    };
    fieldevent_t event = FIELD_HIGH_EVENT;
    s_presence_none(&self, &event, NULL);

    // Result - lane presence state is changed to vehicle present
    assert_int_equal(self.state, PRESENCE_PRESENT);
}

// test s_presence_none() method for timed presence
static void
s_test_s_presence_none_timedpresence(
    void** state
){
    // unused parameter
    (void)state;

    // Test - process an event while no vehicle is present
    lane_t self = {
        .locked = 0,
        .cfg = { .timedPresence = FIELD_MASK },
        .state = PRESENCE_NONE
    };
    fieldevent_t event = FIELD_HIGH_EVENT;
    s_presence_none(&self, &event, NULL);

    // Result 1 - lane presence state is changed to timed presence
    assert_int_equal(self.state, PRESENCE_TIMED);

    // Result 2 - presence timer ID is assigned
    assert_int_equal(self.presenceTimer, TIMER_ID);
}

// test s_presence_timed() method
static void
s_test_s_presence_timed(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - send the start-of-vehicle
    s_setup_sov_eov("START");

    // Test - process an event when in a timed presence state - presence
    //        field have gone high
    lane_t self = {
        .left = NULL,
        .right = NULL,
        .locked = 0,
        .cfg = { .presence = FIELD_MASK },
        .state = PRESENCE_TIMED,
        .presenceTimer = TIMER_ID
    };
    fieldevent_t event = FIELD_HIGH_EVENT;
    s_presence_timed(&self, &event, NULL);

    // Result 1 - presence timer is reset
    assert_int_equal(self.presenceTimer, -1);

    // Result 2 - lane presence state is changed to vehicle present
    assert_int_equal(self.state, PRESENCE_PRESENT);
}

// test s_presence_timed() method when timed presence field becomes inactive
static void
s_test_s_presence_timed_bitslow(
    void** state
){
    // unused parameter
    (void)state;

    // Test - timed presence field goes low while in timed presence state
    lane_t self = {
        .left = NULL,
        .right = NULL,
        .locked = 0,
        .cfg = { .timedPresence = FIELD_MASK },
        .state = PRESENCE_TIMED,
        .presenceTimer = TIMER_ID
    };
    fieldevent_t event = FIELD_LOW_EVENT;
    s_presence_timed(&self, &event, NULL);

    // Result 1 - presence timer is cleared
    assert_int_equal(self.presenceTimer, -1);

    // Result 2 - presence state is reset to no vehicle present
    assert_int_equal(self.state, PRESENCE_NONE);
}

// test s_presence_present() method
static void
s_test_s_presence_present(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - stop the measurement scanner
    s_setup_sov_eov("STOP");

    // Test - process an event while a vehicle is present
    lane_t self = {
        .left = NULL,
        .right = NULL,
        .locked = 0,
        .cfg = { .presence = FIELD_MASK },
        .state = PRESENCE_PRESENT
    };
    fieldevent_t event = FIELD_LOW_EVENT;
    s_presence_present(&self, &event, NULL);

    // Result - end of vehicle is initiated
    assert_int_equal(self.state, PRESENCE_NONE);
}

// test the constructor
static void
s_test_lane_new(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a lane_t object
    lanecfg_t cfg = { };
    params_t* PARAMS = g_fakeptr();
    lane_t* self = lane_new(cfg, PARAMS);

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_memory_equal(&self->cfg, &cfg, sizeof cfg);
    assert_ptr_equal(self->params, PARAMS);
    assert_int_equal(self->presenceTimer, -1);

    // Cleanup - destroy the object
    lane_destroy(&self);
}

// test the destructor
static void
s_test_lane_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    lane_t* self = malloc(sizeof(lane_t));
    lane_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test lane_set_pipe() method
static void
s_test_lane_set_pipe(
    void** state
){
    // unused parameter
    (void)state;

    // Test - store the pipe to the application
    zsock_t* PIPE = g_fakeptr();
    lane_t self;
    lane_set_pipe(&self, PIPE);

    // Result - pipe is stored
    assert_ptr_equal(self.pipe, PIPE);
}

// test lane_set_left() method
static void
s_test_lane_set_left(
    void** state
){
    // unused parameter
    (void)state;

    // Test - set the lane to the left of this lane
    lane_t* LEFT = g_fakeptr();
    lane_t self = { .cfg = { .id = LANE_01 } };
    lane_set_left(&self, LEFT);

    // Result - left lane is stored
    assert_ptr_equal(self.left, LEFT);
}

// test the lane_set_left() method for the right shoulder
static void
s_test_lane_set_left_rightshoulder(
    void** state
){
    // unused parameter
    (void)state;

    // Test - left lane pointer will not be assigned because the "right
    //        shoulder locks the slow lane" parameter is false
    lane_t* LEFT = g_fakeptr();
    lane_t self = { .cfg = { .id = LANE_RS }, .left = NULL };
    lane_set_left(&self, LEFT);

    // Result - nothing is stored to the right of this lane
    assert_ptr_equal(self.left, NULL);
}

// test lane_set_right() method
static void
s_test_lane_set_right(
    void** state
){
    // unused parameter
    (void)state;

    // Test - set the lane to the right of this lane
    lane_t* RIGHT = g_fakeptr();
    lane_t self = { .cfg = { .id = LANE_01 } };
    lane_set_right(&self, RIGHT);

    // Result - points to the lane on the right
    assert_ptr_equal(self.right, RIGHT);
}

// test lane_set_right() method for the left shoulder
static void
s_test_lane_set_right_leftshoulder(
    void** state
){
    // unused parameter
    (void)state;

    // Test - right lane pointer will not be assigned because the "left
    //        shoulder locks the fast lane" parameter is false
    lane_t* RIGHT = g_fakeptr();
    lane_t self = { .cfg = { .id = LANE_LS }, .left = NULL };
    lane_set_right(&self, RIGHT);

    // Result - nothing is stored to the right of this lane
    assert_ptr_equal(self.right, NULL);
}

// test lane_process_state() method
static void
s_test_lane_process_state(
    void** state
){
    // unused parameter
    (void)state;

    // Test - process a state change event when no vehicle is present -
    //        nothing changes
    lane_t self = {
        .state = PRESENCE_NONE,
        .cfg = { .id = SCANNER_ID }
    };
    fieldevent_t event = FIELD_HIGH_EVENT;
    lane_process_state(&self, &event, NULL);

    // Result - lane presence state remains unchanged
    assert_int_equal(self.state, PRESENCE_NONE);
}

// test lane_process_state() method when overheight vehicle is detected
static void
s_test_lane_process_state_overheight(
    void** state
){
    // unused parameter
    (void)state;

    // Test - process a state change event for an overheight vehicle
    lane_t self = {
        .state = PRESENCE_PRESENT,
        .cfg = { .overheight = FIELD_MASK, .id = SCANNER_ID }
    };
    fieldevent_t event = FIELD_HIGH_EVENT;
    lane_process_state(&self, &event, NULL);

    // Result 1 - overheight detected
    assert_true(self.overheight);

    // Result 2 - lane presence state remains unchanged
    assert_int_equal(self.state, PRESENCE_PRESENT);
}

// test lane_process_state() method when an intra-trip is detected
static void
s_test_lane_process_state_intratrip(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - send intra-trip trigger message to parent
    expect_value(__wrap_zsock_send, dest, "PARENT");
    expect_value(__wrap_zsock_send, type, "INTRA_TRIP_TRIGGER");

    // Test - process a state change event where an intra-trip trigger
    //        message is send
    lane_t self = {
        .state = PRESENCE_PRESENT,
        .cfg = { .intraTripTrigger = FIELD_MASK, .id = SCANNER_ID }
    };
    fieldevent_t event = FIELD_HIGH_EVENT;
    lane_process_state(&self, &event, NULL);

    // Result 1 - intra-trip trigger is detected
    assert_true(self.intraTripSent);

    // Result 2 - lane presence state remains unchanged
    assert_int_equal(self.state, PRESENCE_PRESENT);
}

// test lane_process_state() method when pre-SOV trigger is detected
static void
s_test_lane_process_state_presov(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - send pre-SOV trigger message to parent
    expect_value(__wrap_zsock_send, dest, "PARENT");
    expect_value(__wrap_zsock_send, type, "PRE_SOV_TRIGGER");

    // Test - process a state change event when presence timer is running
    lane_t self = {
        .state = PRESENCE_TIMED,
        .cfg = { .preSovTrigger = FIELD_MASK, .id = SCANNER_ID }
    };
    fieldevent_t event = FIELD_HIGH_EVENT;
    lane_process_state(&self, &event, NULL);

    // Result - lane presence state remains unchanged
    assert_int_equal(self.state, PRESENCE_TIMED);
}

// self-test function
int
lane_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_clear_presence_timer),
        cmocka_unit_test(s_test_s_sov),
        cmocka_unit_test(s_test_s_eov),
        cmocka_unit_test(s_test_s_changed),
        cmocka_unit_test(s_test_s_gone_high),
        cmocka_unit_test(s_test_s_gone_low),
        cmocka_unit_test(s_test_s_present),
        cmocka_unit_test(s_test_s_presence_none),
        cmocka_unit_test(s_test_s_presence_none_timedpresence),
        cmocka_unit_test(s_test_s_presence_timed),
        cmocka_unit_test(s_test_s_presence_timed_bitslow),
        cmocka_unit_test(s_test_s_presence_present),
        cmocka_unit_test(s_test_lane_new),
        cmocka_unit_test(s_test_lane_destroy),
        cmocka_unit_test(s_test_lane_set_pipe),
        cmocka_unit_test(s_test_lane_set_left),
        cmocka_unit_test(s_test_lane_set_left_rightshoulder),
        cmocka_unit_test(s_test_lane_set_right),
        cmocka_unit_test(s_test_lane_set_right_leftshoulder),
        cmocka_unit_test(s_test_lane_process_state),
        cmocka_unit_test(s_test_lane_process_state_overheight),
        cmocka_unit_test(s_test_lane_process_state_intratrip),
        cmocka_unit_test(s_test_lane_process_state_presov)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
