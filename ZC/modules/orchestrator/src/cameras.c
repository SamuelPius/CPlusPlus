/**
 * cameras.c    A collection of license plate cameras.
 *
 *  Created on: 26-Mar-2018
 *      Author: procters
 */

#include "zcphase2.h"

#include "cameras.h"


/*
  Structure: _camstate
    Encapsulates a list of captures for a camera, and the time of the
    last capture.

  Fields:
    captures - The list of captures.
    lastCapture - The time of the last capture.
*/
struct _camstate {
    zlistx_t*           captures;       // the pending captures
    msec_t              lastCapture;    // the last capture time
};


/*
  Class: cameras_t
    A collection of cameras.

    For each camera, the class records a list of current captures, and
    the time of the last capture. Collectively, this data is known as
    the <camera state: _camstate>. The class permits retrieval of a set
    of captures from a specified time window.
*/
struct _cameras {
    params_t*           params;         // the parameters
    zsock_t*            pipe;           // the pipe to the application
    unsigned            maxCaptures;    // max number of stored captures
    struct _camstate    state[100];     // camera state for each lane
};


/*

  Group: Private Functions
  ________________________

 */

/*
  Function: s_laneevt_dup
    Creates a copy of a <laneevt_t> object.

  Parameters:
    self - A pointer to the <laneevt_t> object.

  Returns:
    A pointer to the newly created copy.
*/
static laneevt_t*
s_laneevt_dup(
    laneevt_t* self
){
    // create the duplicate
    laneevt_t* dup = zmalloc(sizeof(laneevt_t));
    assert(dup);

    // copy the details
    *dup = *self;

    // return the duplicate
    return dup;
}

/*
  Function: s_laneevt_destroy
    Destroys a <laneevt_t> object and nullifies the pointer to the object.

  Parameters:
    p_self - A pointer to the object pointer.
*/
static void
s_laneevt_destroy(
    laneevt_t** p_self
){
    laneevt_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

/*
  Function: s_state
    Finds the <camera state: _camstate> for a specified lane. The state
    object is initialised if it has not previously been accessed.

  Parameters:
    self - A pointer to the <cameras_t> object.
    id - The lane ID.

  Returns:
    A pointer to the <camera state: _camstate> for the specified lane.
*/
static struct _camstate*
s_state(
    cameras_t* self,
    lane_id_t id
){
    // make sure the capture list exists for the lane
    struct _camstate* state = &self->state[id];
    if (!state->captures) {
        // create the capture list for the lane
        state->captures = zlistx_new();
        assert(state->captures);

        // set duplicator and destructor
        zlistx_set_duplicator(state->captures,
              (czmq_duplicator*)s_laneevt_dup);
        zlistx_set_destructor(state->captures,
              (czmq_destructor*)s_laneevt_destroy);
    }

    // return the camera state for the lane
    return state;
}


/*

  Group: Public Methods
  ________________________

 */

/*
  Constructor: cameras_new
    Constructs a new instance of the <cameras_t> class.

  Parameters:
    max_captures - The maximum number of image captures which will be
                   stored for each camera.
    params - A pointer to the module's <params_t> object.
    pipe - The pipe to the application.

  Returns:
    A pointer to the newly created object.
*/
cameras_t*
cameras_new(
    int max_captures,
    params_t* params,
    zsock_t* pipe
){
    // allocate storage
    cameras_t* self = zmalloc(sizeof(cameras_t));
    assert(self);

    // store the maximum number of captures, parameters, and pipe
    self->maxCaptures = max_captures;
    self->params = params;
    self->pipe = pipe;

    // return the new object
    return self;
}

/*
  Destructor: cameras_destroy
    Destroys a <cameras_t> object and nullifies the pointer to the object.

  Parameters:
    p_self - A pointer to the object pointer.
*/
void
cameras_destroy(
    cameras_t** p_self
){
    cameras_t* self = *p_self;
    if (self) {
        // destroy the capture lists for each lane
        unsigned num_lanes = sizeof self->state / sizeof(struct _camstate);
        for (unsigned i = 0; i < num_lanes; ++i)
            zlistx_destroy(&self->state[i].captures);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

/*
  Method: cameras_capture
    Sends a trigger message to the specified *camera*. The capture data
    is stored in the associated <camera state: _camstate> object. If
    the new capture causes the maximum number of stored captures to be
    exceeded, the oldest capture is discarded.

    If the camera was recently triggered within the time specified by
    the <params_t.params_camera_lockout> parameter, the camera is not
    triggered, and the <camera state: _camstate> is not updated.

  Parameters:
    self - A pointer to the <cameras_t> object.
    camera - The device ID of the camera to be triggered.
    timestamp - The trigger timestamp.

  Returns:
    Zero if the trigger message was sent successfully, or -1 otherwise.
*/
int
cameras_capture(
    cameras_t* self,
    device_id_t camera,
    msec_t timestamp
){
    // generate the camera name
    lane_id_t lane = DEVICE_LANE(camera);
    bool front = DEVICE_SUBTYPE(camera) == CAMERA_TYPE_FRONT;
    char* name = zsys_sprintf("Camera%02d%c", lane, front? 'F': 'R');

    // check the last capture time
    int rc = 0;
    struct _camstate* state = s_state(self, lane);
    if (state->lastCapture) {
        // ensure sufficient time has passed since the last capture
        zsys_debug("[" MODULE_NAME "]: Last %s capture at %lld", name,
              state->lastCapture);
        msec_t lockout = params_camera_lockout(self->params);
        if ((timestamp - state->lastCapture) <= lockout) {
            // don't trigger - camera locked out due to recent capture
            zsys_info("[" MODULE_NAME "]: %s not triggered at %lld",
                  name, timestamp);
            rc = -1;
        }
    }

    // if we're OK
    if (!rc) {
        // generate the trigger ID
        time_t sec = timestamp / 1000;
        struct tm tm;
        gmtime_r(&sec, &tm);
        char* id = zsys_sprintf("%04d%02d%02d%02d%02d%02d%03d%d%02d",
              tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday, tm.tm_hour,
              tm.tm_min, tm.tm_sec, timestamp % 1000, front, lane);

        // send the trigger message to the camera interface
        zsys_info("[" MODULE_NAME "]: Sending trigger %s to %s", id, name);
        char* trigger = zsys_sprintf("%s_TRIGGER", name);
        if (zsock_send(self->pipe, "sss8", "CHILD", "CameraInterface",
              trigger, timestamp) < 0) {
            // failed to send trigger
            zsys_info("[" MODULE_NAME "]: Failed to trigger image %s", id);
            rc = -1;
        }

        // free the trigger and ID strings
        zstr_free(&trigger);
        zstr_free(&id);
    }

    // if we're OK
    if (!rc) {
        // store the capture in the list
        laneevt_t capture = { lane: lane, timestamp: timestamp };
        zlistx_add_end(state->captures, &capture);

        // update the last capture time
        state->lastCapture = timestamp;

        // if we have exceeded the maximum number of stored captures
        if (zlistx_size(state->captures) > self->maxCaptures) {
            // delete the oldest one
            laneevt_t* oldest = zlistx_first(state->captures);
            zsys_info("[" MODULE_NAME "]: Too many %s captures; capture "
                  "at %lld will be unused", name, oldest->timestamp);

            zlistx_delete(state->captures, NULL);
        }
    }

    // free the camera name
    zstr_free(&name);

    // return the result code
    return rc;
}

/*
  Method: cameras_populate
    Populates the array referenced by *dst* with stored captures for the
    specified *camera*, starting with the most recent capture. Only
    captures which occurred between the specified *min* and *max* times
    are retrieved.

    Following retrieval of the captures of interest, the list of
    captures for the camera is cleared.

  Parameters:
    self - A pointer to the <cameras_t> object.
    dst - A pointer to the array in which retrieved captures are to be
          stored.
    camera - The device ID for the camera.
    min - The earliest capture time for a capture to be retrieved.
    min - The latest capture time for a capture to be retrieved.
*/
void
cameras_populate(
    cameras_t* self,
    laneevt_t* dst,
    device_id_t camera,
    msec_t min,
    msec_t max
){
    // find the camera state for the specified lane
    struct _camstate* state = s_state(self, DEVICE_LANE(camera));

    // populate the structure, starting with the latest capture
    laneevt_t* capture = zlistx_last(state->captures);
    while (capture) {
        // if the capture falls within the specified limits
        msec_t timestamp = capture->timestamp;
        if ((!min || timestamp >= min) && (!max || timestamp <= max)) {
            // store the capture and advance the destination pointer
            *dst++ = *capture;
        }

        // move to the previous capture
        capture = zlistx_prev(state->captures);
    }

    // dispose of the assigned captures
    zlistx_purge(state->captures);
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
  Helpers
 */

// setup to initialise test object
cameras_t
s_testobj(
    zlistx_t* captures
){
    // create and return the test object
    return (cameras_t) {
        .maxCaptures = 1,
        .state[LANE_LS] = { .captures = captures, .lastCapture = 10 }
    };
}

// setup to test cameras_capture() method
cameras_t
s_setup_cameras_capture(
    const msec_t timestamp,
    zlistx_t* captures
){
    // send the trigger message to camera interface
    expect_value(__wrap_zsock_send, timestamp, timestamp);
    will_return(__wrap_zsock_send, 0);

    // initialise the test object
    return s_testobj(captures);
}


/****
 * Wrapper functions
 */

// wrap the params_camera_lockout() function
msec_t
__wrap_params_camera_lockout(
    params_t* self
){
    // unchecked parameters
    (void)self;

    // return the camera lockout parameter
    const int LOCKOUT = 10;
    return LOCKOUT;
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

    // return mock result
    if (mock_type(int) < 0)
        return -1;

    // check client, data, trigger and timestamp from the variable argument
    va_list argptr;
    va_start(argptr, picture);
    assert_string_equal(va_arg(argptr, const char*), "CHILD");
    assert_string_equal(va_arg(argptr, const char*), "CameraInterface");
    assert_string_equal(va_arg(argptr, const char*), "Camera00R_TRIGGER");
    msec_t timestamp = va_arg(argptr, msec_t);
    va_end(argptr);

    // check expected parameters
    check_expected(timestamp);

    // return successfully
    return 0;
}


/****
 * Tests
 */

// test s_laneevt_dup()
static void
s_test_s_laneevt_dup(
    void** state
){
    // unused parameter
    (void)state;

    // Test - duplicate a lane event
    const msec_t TIMESTAMP = 1;
    laneevt_t event = { .lane = LANE_LS, .timestamp = TIMESTAMP };
    laneevt_t* dupevent = s_laneevt_dup(&event);

    // Result 1 - event is created
    assert_non_null(dupevent);

    // Result 2 - it is a duplicate event
    assert_int_equal(dupevent->lane, LANE_LS);
    assert_int_equal(dupevent->timestamp, TIMESTAMP);

    // Cleanup - destroy the event
    s_laneevt_destroy(&dupevent);
}

// test s_laneevt_destroy()
static void
s_test_s_laneevt_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy a lane event
    laneevt_t* event = malloc(sizeof(laneevt_t));
    s_laneevt_destroy(&event);

    // Result - event is destroyed
    assert_null(event);
}

// test s_state()
static void
s_test_s_state(
    void** state
){
    // unused parameter
    (void)state;

    // Test - find the camera state
    zlistx_t* CAPTURES = g_fakeptr();
    const msec_t LASTCAPTURE = 1;
    cameras_t self = {
        .state[LANE_LS] = {
            .captures = CAPTURES,
            .lastCapture = LASTCAPTURE
        }
    };
    struct _camstate* camstate = s_state(&self, LANE_LS);

    // Result - camera state is found
    assert_ptr_equal(camstate, &self.state[LANE_LS]);
    assert_ptr_equal(camstate->captures, CAPTURES);
    assert_int_equal(camstate->lastCapture, LASTCAPTURE);
}

// test s_state() when the state is not initialised
static void
s_test_s_state_empty(
    void** state
){
    // unused parameter
    (void)state;

    // Test - find the camera state when there is no capture list
    cameras_t self = { .state[LANE_LS] = { .captures = NULL } };
    struct _camstate* camstate = s_state(&self, LANE_LS);

    // Result 1 - camera state is found
    assert_ptr_equal(camstate, &self.state[LANE_LS]);

    // Result 2 - capture list is initialized
    assert_int_equal(zlistx_size(camstate->captures), 0);

    // Cleanup - free the capture list
    zlistx_destroy(&camstate->captures);
}

// test constructor
static void
s_test_cameras_new(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a cameras_t object
    const int MAX_CAPTURES = 1;
    params_t* PARAMS = g_fakeptr();
    zsock_t* PIPE = g_fakeptr();
    cameras_t* self = cameras_new(MAX_CAPTURES, PARAMS, PIPE);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_int_equal(self->maxCaptures, MAX_CAPTURES);
    assert_ptr_equal(self->params, PARAMS);
    assert_ptr_equal(self->pipe, PIPE);

    // Cleanup - destroy the object
    cameras_destroy(&self);
}

// test destructor
static void
s_test_cameras_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    cameras_t* self = malloc(sizeof(cameras_t));
    struct _camstate* camstate = &self->state[LANE_LS];
    unsigned num_lanes = sizeof self->state / sizeof(struct _camstate);
    for (unsigned i = 0; i < num_lanes; ++i)
        camstate[i].captures = zlistx_new();
    cameras_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test cameras_capture()
static void
s_test_cameras_capture(
    void** state
){
    // unused parameter
    (void)state;

    // Test - capture an image
    const msec_t TIMESTAMP = 100;
    cameras_t self = s_setup_cameras_capture(TIMESTAMP, NULL);
    int rc = cameras_capture(&self, 0, TIMESTAMP);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - the capture is added to the list
    assert_int_equal(zlistx_size(self.state[LANE_LS].captures), 1);

    // Result 3 - last capture time is updated
    assert_int_equal(self.state[LANE_LS].lastCapture, TIMESTAMP);

    // Cleanup - free the capture list
    zlistx_destroy(&self.state[LANE_LS].captures);
}

// test cameras_capture() when the camera gets locked out
static void
s_test_cameras_capture_lockedout(
    void** state
){
    // unused parameter
    (void)state;

    // Test - try to capture an image - will fail due to recent capture
    cameras_t self = s_testobj(g_fakeptr());
    int rc = cameras_capture(&self, CAMERA_REAR(LANE_LS), 15);

    // Result - failed to capture
    assert_int_equal(rc, -1);
}

// test cameras_capture() when failed to send trigger message
static void
s_test_cameras_capture_sendfailed(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - failed to send the trigger message
    will_return(__wrap_zsock_send, -1);

    // Test - try to capture an image
    cameras_t self = s_testobj(NULL);
    int rc = cameras_capture(&self, CAMERA_REAR(LANE_LS), 100);

    // Result - failed to send
    assert_int_equal(rc, -1);

    // Cleanup - free the capture list
    zlistx_destroy(&self.state[LANE_LS].captures);
}

// test cameras_capture() when stored capture exceeds the limit
static void
s_test_cameras_capture_maxcaptures(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - initialise the test object...
    const msec_t TIMESTAMP = 100;
    cameras_t self = s_setup_cameras_capture(TIMESTAMP, zlistx_new());

    // ... and store a capture to the list
    laneevt_t capture = { lane: LANE_LS, timestamp: 0 };
    zlistx_add_end(self.state[LANE_LS].captures, &capture);

    // Test - capture an image
    int rc = cameras_capture(&self, CAMERA_REAR(LANE_LS), TIMESTAMP);

    // Result 1 - returns successfully
    assert_int_equal(rc, 0);

    // Result 2 - last capture is removed
    assert_int_equal(zlistx_size(self.state[LANE_LS].captures), 1);

    // Cleanup - free the capture list
    zlistx_destroy(&self.state[LANE_LS].captures);
}

// test cameras_populate() method
static void
s_test_cameras_populate(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - initialise the test object...
    cameras_t self = s_testobj(zlistx_new());

    // ... and store a capture to the list
    laneevt_t capture = { lane: LANE_LS, timestamp: 50 };
    zlistx_add_end(self.state[LANE_LS].captures, &capture);

    // Test - populate a capture set with stored captures
    laneevt_t* dst = malloc(sizeof(laneevt_t));
    cameras_populate(&self, dst, CAMERA_REAR(LANE_LS), 10, 100);

    // Result 1 - capture is copied to the destination pointer
    assert_int_equal(dst->lane, capture.lane);
    assert_int_equal(dst->timestamp, capture.timestamp);

    // Result 2 - capture list is empty
    assert_int_equal(zlistx_size(self.state[LANE_LS].captures), 0);

    // Cleanup - free the destination pointer and capture list
    s_laneevt_destroy(&dst);
    zlistx_destroy(&self.state[LANE_LS].captures);
}

// self-test function
int
cameras_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_laneevt_dup),
        cmocka_unit_test(s_test_s_laneevt_destroy),
        cmocka_unit_test(s_test_s_state),
        cmocka_unit_test(s_test_s_state_empty),
        cmocka_unit_test(s_test_cameras_new),
        cmocka_unit_test(s_test_cameras_destroy),
        cmocka_unit_test(s_test_cameras_capture),
        cmocka_unit_test(s_test_cameras_capture_lockedout),
        cmocka_unit_test(s_test_cameras_capture_sendfailed),
        cmocka_unit_test(s_test_cameras_capture_maxcaptures),
        cmocka_unit_test(s_test_cameras_populate)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
