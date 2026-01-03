/**
 * params.c     Orchestrator parameters.
 *
 *  Created on: 04-Jan-2018
 *      Author: procters
 */

#include "zcphase2.h"

#include "params.h"


/****
  Constants
 */

#define CFG_CORRELATION_TIMEOUT         "correlationTimeout"
#define CFG_FRONT_CAPTURE_MODE          "frontCaptureMode"
#define CFG_REAR_CAPTURE_MODE           "rearCaptureMode"
#define CFG_SPEED_MODE                  "speedMode"
#define CFG_PRE_SOV_DISTANCE            "preSovDistance"
#define CFG_MIN_PRE_SOV_TIME            "minPreSovTime"
#define CFG_MAX_PRE_SOV_TIME            "maxPreSovTime"
#define CFG_INTRA_TRIP_DISTANCE         "intraTripDistance"
#define CFG_CAMERA_LOCKOUT              "cameraLockout"
#define CFG_HEARTBEATS                  "heartbeats"

#define DEFAULT_CORRELATION_TIMEOUT     1000    // msec
#define DEFAULT_MIN_PRE_SOV_TIME        50      // msec
#define DEFAULT_MAX_PRE_SOV_TIME        10000   // msec
#define DEFAULT_CAMERA_LOCKOUT          50      // msec


/*
  Class: params_t
    Stores the configuration parameters for the orchestrator module.
*/
struct _params {
    msec_t                  correlationTimeout; // correlation timeout
    front_capture_mode_t    frontCaptureMode;   // front capture mode
    rear_capture_mode_t     rearCaptureMode;    // rear capture mode
    speed_mode_t            speedMode;          // speed mode
    int                     preSovDistance;     // pre-SOV distance
    msec_t                  minPreSovTime;      // min pre-SOV to SOV time
    msec_t                  maxPreSovTime;      // max pre-SOV to SOV time
    int                     intraTripDistance;  // intra-trip distance
    msec_t                  cameraLockout;      // camera lockout period
    msec_t                  hbInterval;         // heartbeat interval
};


/*

  Group: Public Methods
  ________________________

 */

/*
  Constructor: params_new
    Constructs a new instance of the <params_t> class.

  Parameters:
    cfg - The configuration settings.

  Returns:
    A pointer to the newly created object.
*/
params_t*
params_new(
    const config_setting_t* cfg
){
    // allocate space
    params_t* self = zmalloc(sizeof(params_t));
    assert(self);

    // get the correlation timeout
    int param;
    self->correlationTimeout = DEFAULT_CORRELATION_TIMEOUT;
    if (config_setting_lookup_int(cfg, CFG_CORRELATION_TIMEOUT, &param))
          self->correlationTimeout = param;

    // get the front capture mode
    if (config_setting_lookup_int(cfg, CFG_FRONT_CAPTURE_MODE, &param))
          self->frontCaptureMode = param;

    // get the rear capture mode
    if (config_setting_lookup_int(cfg, CFG_REAR_CAPTURE_MODE, &param))
          self->rearCaptureMode = param;

    // get the speed mode
    if (config_setting_lookup_int(cfg, CFG_SPEED_MODE, &param))
        self->speedMode = param;

    // get the pre-SOV distance
    config_setting_lookup_int(cfg, CFG_PRE_SOV_DISTANCE,
          &self->preSovDistance);

    // get the minimum pre-SOV to SOV time
    if (config_setting_lookup_int(cfg, CFG_MIN_PRE_SOV_TIME, &param))
        self->minPreSovTime = param;
    else
        self->minPreSovTime = DEFAULT_MIN_PRE_SOV_TIME;

    // get the maximum pre-SOV to SOV time
    if (config_setting_lookup_int(cfg, CFG_MAX_PRE_SOV_TIME, &param))
        self->maxPreSovTime = param;
    else
        self->maxPreSovTime = DEFAULT_MAX_PRE_SOV_TIME;

    // get the intra-trip distance
    config_setting_lookup_int(cfg, CFG_INTRA_TRIP_DISTANCE,
          &self->intraTripDistance);

    // get the camera lockout period
    if (config_setting_lookup_int(cfg, CFG_CAMERA_LOCKOUT, &param))
        self->cameraLockout = param;
    else
        self->cameraLockout = DEFAULT_CAMERA_LOCKOUT;

    // get the heartbeat interval
    if (config_setting_lookup_int(cfg, CFG_HEARTBEATS, &param))
        self->hbInterval = param * 1000;

    // return the new object
    return self;
}

/*
  Destructor: params_destroy
    Destroys a <params_t> object and nullifies the pointer to the
    object.

  Parameters:
    p_self - A pointer to the object pointer.
*/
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

/*
  Method: params_correlation_timeout
    Accesses the correlation timeout. The parameter is used to delay the
    sending of a transaction <at end-of-vehicle: lane_t.lane_eov>, so
    that tag correlation messages which arrive after end-of-vehicle can
    still be <associated: lane_t.lane_tag> with the transaction.

  Parameters:
    self - A pointer to the object.

  Returns:
    The correlation timeout.
*/
msec_t
params_correlation_timeout(
    params_t* self
){
    return self->correlationTimeout;
}

/*
  Method: params_front_capture_mode
    Accesses the front image capture mode.

  Parameters:
    self - A pointer to the object.

  Returns:
    The front capture mode.
*/
front_capture_mode_t
params_front_capture_mode(
    params_t* self
){
    return self->frontCaptureMode;
}

/*
  Method: params_rear_capture_mode
    Accesses the rear image capture mode.

  Parameters:
    self - A pointer to the object.

  Returns:
    The rear capture mode.
*/
rear_capture_mode_t
params_rear_capture_mode(
    params_t* self
){
    return self->rearCaptureMode;
}

/*
  Method: params_speed_mode
    Accesses the speed mode.

  Parameters:
    self - A pointer to the object.

  Returns:
    The speed mode.
*/
speed_mode_t
params_speed_mode(
    params_t* self
){
    return self->speedMode;
}

/*
  Method: params_pre_sov_distance
    Accesses the distance from <pre-SOV: lane_t.lane_pre_sov_trigger> to
    <start-of-vehicle: lane_t.lane_sov> trigger points.

  Parameters:
    self - A pointer to the object.

  Returns:
    The pre-SOV to SOV distance.
*/
int
params_pre_sov_distance(
    params_t* self
){
    return self->preSovDistance;
}

/*
  Method: params_min_pre_sov_time
    Accesses the minimum offset from <start-of-vehicle: lane_t.lane_sov>
    time for accepting <pre-SOV: lane_t.lane_pre_sov_trigger> images.

  Parameters:
    self - A pointer to the object.

  Returns:
    The minimum pre-SOV time.
*/
msec_t
params_min_pre_sov_time(
    params_t* self
){
    return self->minPreSovTime;
}

/*
  Method: params_max_pre_sov_time
    Accesses the maximum offset from <start-of-vehicle: lane_t.lane_sov>
    time for accepting <pre-SOV: lane_t.lane_pre_sov_trigger> images.

  Parameters:
    self - A pointer to the object.

  Returns:
    The maximum pre-SOV time.
*/
msec_t
params_max_pre_sov_time(
    params_t* self
){
    return self->maxPreSovTime;
}

/*
  Method: params_intra_trip_distance
    Accesses the distance from <start-of-vehicle: lane_t.lane_sov> to
    <intra-trip: lane_t.lane_intra_trip_trigger> trigger points.

  Parameters:
    self - A pointer to the object.

  Returns:
    The intra-trip distance.
*/
int
params_intra_trip_distance(
    params_t* self
){
    return self->intraTripDistance;
}

/*
  Method: params_camera_lockout
    Accesses the camera lockout time, in milliseconds. Cameras are
    prevented from capturing further images for this period following
    each image <capture: cameras_t.cameras_capture>.

  Parameters:
    self - A pointer to the object.

  Returns:
    The camera lockout time.
*/
msec_t
params_camera_lockout(
    params_t* self
){
    return self->cameraLockout;
}

/*
  Method: params_hb_interval
    Accesses the heartbeat interval.

  Parameters:
    self - A pointer to the object.

  Returns:
    The heartbeat interval.
*/
msec_t
params_hb_interval(
    params_t* self
){
    return self->hbInterval;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Wrapper functions
 */

// wrap the config_setting_lookup_int() function
int
__wrap_config_setting_lookup_int(
    const config_setting_t* setting,
    const char* name,
    int* value
){
    // unchecked parameters
    (void)setting;

    // check that we received the expected parameter
    check_expected(name);

    // access the mocked value - if none, just return not found
    int found = mock_type(int);
    if (found < 0)
        return CONFIG_FALSE;

    // store the found value
    *value = found;

    // give back return code
    return CONFIG_TRUE;
}


/****
 * Tests
 */

// test constructor
static void
s_test_params_new(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - get the parameter values
    const int CORRELATION_TIMEOUT = 1;
    const int PRE_SOV_DISTANCE = 1;
    const int MIN_PRE_SOV_TIME = 1;
    const int MAX_PRE_SOV_TIME = 1;
    const int INTRA_TRIP_DISTANCE = 1;
    const int CAMERA_LOCKOUT = 1;
    const int HEARTBEATS = 1;
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_CORRELATION_TIMEOUT);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_FRONT_CAPTURE_MODE);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_REAR_CAPTURE_MODE);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_SPEED_MODE);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_PRE_SOV_DISTANCE);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_MIN_PRE_SOV_TIME);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_MAX_PRE_SOV_TIME);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_INTRA_TRIP_DISTANCE);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_CAMERA_LOCKOUT);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_HEARTBEATS);
    will_return(__wrap_config_setting_lookup_int, CORRELATION_TIMEOUT);
    will_return(__wrap_config_setting_lookup_int, FRONT_CAPTURE_ON_SOV);
    will_return(__wrap_config_setting_lookup_int, REAR_CAPTURE_ON_EOV);
    will_return(__wrap_config_setting_lookup_int, SPEED_PRE_SOV_TO_SOV);
    will_return(__wrap_config_setting_lookup_int, PRE_SOV_DISTANCE);
    will_return(__wrap_config_setting_lookup_int, MIN_PRE_SOV_TIME);
    will_return(__wrap_config_setting_lookup_int, MAX_PRE_SOV_TIME);
    will_return(__wrap_config_setting_lookup_int, INTRA_TRIP_DISTANCE);
    will_return(__wrap_config_setting_lookup_int, CAMERA_LOCKOUT);
    will_return(__wrap_config_setting_lookup_int, HEARTBEATS);

    // Test - create a params_t object
    params_t* self = params_new(NULL);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_int_equal(self->correlationTimeout, CORRELATION_TIMEOUT);
    assert_int_equal(self->frontCaptureMode, FRONT_CAPTURE_ON_SOV);
    assert_int_equal(self->rearCaptureMode, REAR_CAPTURE_ON_EOV);
    assert_int_equal(self->speedMode, SPEED_PRE_SOV_TO_SOV);
    assert_int_equal(self->preSovDistance, PRE_SOV_DISTANCE);
    assert_int_equal(self->minPreSovTime, MIN_PRE_SOV_TIME);
    assert_int_equal(self->maxPreSovTime, MAX_PRE_SOV_TIME);
    assert_int_equal(self->intraTripDistance, INTRA_TRIP_DISTANCE);
    assert_int_equal(self->cameraLockout, CAMERA_LOCKOUT);
    assert_int_equal(self->hbInterval, HEARTBEATS * 1000);

    // Cleanup - destroy the object
    params_destroy(&self);
}

// test constructor for default values
static void
s_test_params_new_default(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - no configuration settings
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_CORRELATION_TIMEOUT);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_FRONT_CAPTURE_MODE);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_REAR_CAPTURE_MODE);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_SPEED_MODE);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_PRE_SOV_DISTANCE);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_MIN_PRE_SOV_TIME);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_MAX_PRE_SOV_TIME);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_INTRA_TRIP_DISTANCE);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_CAMERA_LOCKOUT);
    expect_value(__wrap_config_setting_lookup_int, name,
          CFG_HEARTBEATS);
    will_return_count(__wrap_config_setting_lookup_int, -1, 10);

    // Test - create a params_t object
    params_t* self = params_new(NULL);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_int_equal(self->correlationTimeout, DEFAULT_CORRELATION_TIMEOUT);
    assert_int_equal(self->minPreSovTime, DEFAULT_MIN_PRE_SOV_TIME);
    assert_int_equal(self->maxPreSovTime, DEFAULT_MAX_PRE_SOV_TIME);
    assert_int_equal(self->cameraLockout, DEFAULT_CAMERA_LOCKOUT);

    // Cleanup - destroy the object
    params_destroy(&self);
}

// test destructor
static void
s_test_params_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    params_t* self = malloc(sizeof(params_t));
    params_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test params_correlation_timeout()
static void
s_test_params_correlation_timeout(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the correlation timeout
    const int CORRELATION_TIMEOUT = 1;
    params_t self = { .correlationTimeout = CORRELATION_TIMEOUT };
    int timeout = params_correlation_timeout(&self);

    // Result - correlation timeout is as expected
    assert_int_equal(timeout, CORRELATION_TIMEOUT);
}

// test params_front_capture_mode()
static void
s_test_params_front_capture_mode(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the front image capture mode
    params_t self = { .frontCaptureMode = FRONT_CAPTURE_ON_SOV };
    int mode = params_front_capture_mode(&self);

    // Result - front image capture mode is as expected
    assert_int_equal(mode, FRONT_CAPTURE_ON_SOV);
}

// test params_rear_capture_mode()
static void
s_test_params_rear_capture_mode(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the rear image capture mode
    params_t self = { .rearCaptureMode = REAR_CAPTURE_ON_EOV };
    int mode = params_rear_capture_mode(&self);

    // Result - rear image capture mode is as expected
    assert_int_equal(mode, REAR_CAPTURE_ON_EOV);
}

// test params_params_speed_mode()
static void
s_test_params_params_speed_mode(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the speed mode
    params_t self = { .speedMode = SPEED_PRE_SOV_TO_SOV };
    int mode = params_speed_mode(&self);

    // Result - speed mode is as expected
    assert_int_equal(mode, SPEED_PRE_SOV_TO_SOV);
}

// test params_pre_sov_distance()
static void
s_test_params_pre_sov_distance(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the pre-SOV distance
    const int PRE_SOV_DISTANCE = 1;
    params_t self = { .preSovDistance = PRE_SOV_DISTANCE };
    int distance = params_pre_sov_distance(&self);

    // Result - pre-SOV distance is as expected
    assert_int_equal(distance, PRE_SOV_DISTANCE);
}

// test params_min_pre_sov_time()
static void
s_test_params_min_pre_sov_time(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the min pre-SOV time
    const int MIN_PRE_SOV_TIME = 1;
    params_t self = { .minPreSovTime = MIN_PRE_SOV_TIME };
    int time = params_min_pre_sov_time(&self);

    // Result - the min pre-SOV is as expected
    assert_int_equal(time, MIN_PRE_SOV_TIME);
}

// test params_max_pre_sov_time()
static void
s_test_params_max_pre_sov_time(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the max pre-SOV time
    const int MAX_PRE_SOV_TIME = 1;
    params_t self = { .maxPreSovTime = MAX_PRE_SOV_TIME };
    int time = params_max_pre_sov_time(&self);

    // Result - the max pre-SOV is as expected
    assert_int_equal(time, MAX_PRE_SOV_TIME);
}

// test params_intra_trip_distance()
static void
s_test_params_intra_trip_distance(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the intra-trip distance
    const int INTRA_TRIP_DISTANCE = 1;
    params_t self = { .intraTripDistance = INTRA_TRIP_DISTANCE };
    int distance = params_intra_trip_distance(&self);

    // Result - the intra-trip distance is as expected
    assert_int_equal(distance, INTRA_TRIP_DISTANCE);
}

// test params_camera_lockout()
static void
s_test_params_camera_lockout(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the camera lockout time
    const int CAMERA_LOCKOUT = 1;
    params_t self = { .cameraLockout = CAMERA_LOCKOUT };
    int time = params_camera_lockout(&self);

    // Result - the camera lockout time is as expected
    assert_int_equal(time, CAMERA_LOCKOUT);
}

// test params_hb_interval()
static void
s_test_params_hb_interval(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the heart beat interval
    const int HB_INTERVAL = 1;
    params_t self = { .hbInterval = HB_INTERVAL };
    int time = params_hb_interval(&self);

    // Result - the heart beat interval is as expected
    assert_int_equal(time, HB_INTERVAL);
}

// self-test function
int
params_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_params_new),
        cmocka_unit_test(s_test_params_new_default),
        cmocka_unit_test(s_test_params_destroy),
        cmocka_unit_test(s_test_params_correlation_timeout),
        cmocka_unit_test(s_test_params_front_capture_mode),
        cmocka_unit_test(s_test_params_rear_capture_mode),
        cmocka_unit_test(s_test_params_params_speed_mode),
        cmocka_unit_test(s_test_params_pre_sov_distance),
        cmocka_unit_test(s_test_params_min_pre_sov_time),
        cmocka_unit_test(s_test_params_max_pre_sov_time),
        cmocka_unit_test(s_test_params_intra_trip_distance),
        cmocka_unit_test(s_test_params_camera_lockout),
        cmocka_unit_test(s_test_params_hb_interval)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
