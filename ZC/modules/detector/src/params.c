/**
 * params.c     Toll zone parameters.
 *
 *  Created on: 21-Nov-2016
 *      Author: procters
 */

#include "zcphase2.h"

#include "params.h"


/****
  Constants
 */

#define CFG_LANES                       "lanes"
#define CFG_LEFT_SHOULDER               "leftShoulder"
#define CFG_RIGHT_SHOULDER              "rightShoulder"
#define CFG_MAX_SCANNER_FAILURES        "maxScannerFailures"
#define CFG_SCANNER_FAIL_TIME           "scanEventTime"
#define CFG_TIMED_PRESENCE              "timedPresence"
#define CFG_LS_LOCKS_FAST_LANE          "leftShoulderLocksFastLane"
#define CFG_RS_LOCKS_SLOW_LANE          "rightShoulderLocksSlowLane"
#define CFG_PRE_SOV_IN_TRIP             "preSovInTrip"
#define CFG_STUCK_HIGH_ALERT            "stuckHighAlert"
#define CFG_STUCK_HIGH_FIELD_CHECKS     "stuckHighFieldChecks"
#define CFG_ISLAND                      "island"

#define DEFAULT_LANES                   1       // number of lanes
#define DEFAULT_LEFT_SHOULDER           false   // left shoulder present
#define DEFAULT_RIGHT_SHOULDER          false   // right shoulder present
#define DEFAULT_MAX_SCANNER_FAILURES    10      // failures before event
#define DEFAULT_SCANNER_FAIL_TIME       300     // seconds
#define DEFAULT_TIMED_PRESENCE          16      // milliseconds
#define DEFAULT_LS_LOCKS_FAST_LANE      false   // do not lock out
#define DEFAULT_RS_LOCKS_SLOW_LANE      false   // do not lock out
#define DEFAULT_PRE_SOV_IN_TRIP         true    // pre-SOV while in trip
#define DEFAULT_STUCK_HIGH_ALERT        3600    // seconds
#define DEFAULT_STUCK_HIGH_FIELD_CHECKS 3       // check first 3 fields


/****
  Data structures
 */

// the class definition
struct _params {
    int     lanes;                  // number of lanes
    bool    leftShoulder;           // left shoulder present
    bool    rightShoulder;          // right shoulder present
    int     maxScannerFailures;     // max scanner failures before event
    int     scannerFailTime;        // scanner fail time, seconds
    int     timedPresence;          // timeout for timed presence
    bool    leftShoulderLocksFastLane;  // left shoulder locks fast lane
    bool    rightShoulderLocksSlowLane; // right shoulder locks slow lane
    bool    preSovInTrip;           // generate pre-SOV while in a trip
    int     stuckHighAlert;         // timeout for field stuck high alert
    int     stuckHighFieldChecks;   // number of fields to check stuck high
    lane_id_t island;               // island straddle lane (no devices)
};


/****
  Implementation
 */

// constructor
params_t*
params_new(
    const config_setting_t* cfg
){
    // allocate space
    params_t* self = zmalloc(sizeof(params_t));
    assert(self);

    // get the number of lanes
    self->lanes = DEFAULT_LANES;
    config_setting_lookup_int(cfg, CFG_LANES, &self->lanes);

    // get the left shoulder present parameter
    int flag;
    if (config_setting_lookup_bool(cfg, CFG_LEFT_SHOULDER, &flag))
        self->leftShoulder = (flag == CONFIG_TRUE);
    else
        self->leftShoulder = DEFAULT_LEFT_SHOULDER;

    // get the right shoulder present parameter
    if (config_setting_lookup_bool(cfg, CFG_RIGHT_SHOULDER, &flag))
        self->rightShoulder = (flag == CONFIG_TRUE);
    else
        self->rightShoulder = DEFAULT_RIGHT_SHOULDER;

    // get the max scanner failures parameter
    self->maxScannerFailures = DEFAULT_MAX_SCANNER_FAILURES;
    config_setting_lookup_int(cfg, CFG_MAX_SCANNER_FAILURES,
          &self->maxScannerFailures);

    // get the scanner fail time parameter
    self->scannerFailTime = DEFAULT_SCANNER_FAIL_TIME;
    config_setting_lookup_int(cfg, CFG_SCANNER_FAIL_TIME,
          &self->scannerFailTime);

    // get the timed presence parameter
    self->timedPresence = DEFAULT_TIMED_PRESENCE;
    config_setting_lookup_int(cfg, CFG_TIMED_PRESENCE,
          &self->timedPresence);

    // get the left shoulder locks fast lane parameter
    int ls_locks;
    if (config_setting_lookup_bool(cfg, CFG_LS_LOCKS_FAST_LANE, &ls_locks))
        self->leftShoulderLocksFastLane = (ls_locks == CONFIG_TRUE);
    else
        self->leftShoulderLocksFastLane = DEFAULT_LS_LOCKS_FAST_LANE;

    // get the right shoulder locks slow lane parameter
    int rs_locks;
    if (config_setting_lookup_bool(cfg, CFG_RS_LOCKS_SLOW_LANE, &rs_locks))
        self->rightShoulderLocksSlowLane = (rs_locks == CONFIG_TRUE);
    else
        self->rightShoulderLocksSlowLane = DEFAULT_RS_LOCKS_SLOW_LANE;

    // get the pre-SOV in trip parameter
    if (config_setting_lookup_bool(cfg, CFG_PRE_SOV_IN_TRIP, &flag))
        self->preSovInTrip = (flag == CONFIG_TRUE);
    else
        self->preSovInTrip = DEFAULT_PRE_SOV_IN_TRIP;

    // get the stuck high alert timeout parameter
    self->stuckHighAlert = DEFAULT_STUCK_HIGH_ALERT;
    config_setting_lookup_int(cfg, CFG_STUCK_HIGH_ALERT,
          &self->stuckHighAlert);

    // get the number of fields to perform stuck high check on
    self->stuckHighFieldChecks = DEFAULT_STUCK_HIGH_FIELD_CHECKS;
    config_setting_lookup_int(cfg, CFG_STUCK_HIGH_FIELD_CHECKS,
          &self->stuckHighFieldChecks);

    // get the island straddle lane, if any
    config_setting_lookup_int(cfg, CFG_ISLAND, &self->island);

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

// access number of lanes
int
params_num_lanes(
    params_t* self
){
    return self->lanes;
}

// access left shoulder present parameter
bool
params_left_shoulder(
    params_t* self
){
    return self->leftShoulder;
}

// access right shoulder present parameter
bool
params_right_shoulder(
    params_t* self
){
    return self->rightShoulder;
}

// access max scanner failures parameter
int
params_max_scanner_failures(
    params_t* self
){
    return self->maxScannerFailures;
}

// access scanner fail time parameter
int
params_scanner_fail_time(
    params_t* self
){
    return self->scannerFailTime;
}

// access timed presence parameter
int
params_timed_presence(
    params_t* self
){
    return self->timedPresence;
}

// access left shoulder locks fast lane parameter
bool
params_ls_locks_fast(
    params_t* self
){
    return self->leftShoulderLocksFastLane;
}

// access right shoulder locks slow lane parameter
bool
params_rs_locks_slow(
    params_t* self
){
    return self->rightShoulderLocksSlowLane;
}

// access pre-SOV in trip parameter
bool
params_pre_sov_in_trip(
    params_t* self
){
    return self->preSovInTrip;
}

// access field stuck high alert timeout parameter
int
params_stuck_high_alert(
    params_t* self
){
    return self->stuckHighAlert;
}

// access number of fields to perform stuck high check on
int
params_stuck_high_field_checks(
    params_t* self
){
    return self->stuckHighFieldChecks;
}

// access the island straddle lane
lane_id_t
params_island(
    params_t* self
){
    return self->island;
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
    (void)name;

    // access the mocked value - if none, just return not found
    int found = mock_type(int);
    if (found < 0)
        return CONFIG_FALSE;

    // store the found value
    *value = found;

    // give back return code
    return CONFIG_TRUE;
}

// wrap the config_setting_lookup_bool() function
int
__wrap_config_setting_lookup_bool(
    const config_setting_t* setting,
    const char* name,
    int* value
){
    // unchecked parameters
    (void)setting;
    (void)name;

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

    // Setup - get the parameter values from configuration
    const int LANES = 1;
    const int MAX_SCANNER_FAILURES = 2;
    const int SCANNER_FAIL_TIME = 3;
    const int TIMED_PRESENCE = 4;
    const int STUCK_HIGH_ALERT = 5;
    const int STUCK_HIGH_FIELD_CHECKS = 6;
    const int ISLAND = 67;
    will_return(__wrap_config_setting_lookup_int, LANES);
    will_return(__wrap_config_setting_lookup_int, MAX_SCANNER_FAILURES);
    will_return(__wrap_config_setting_lookup_int, SCANNER_FAIL_TIME);
    will_return(__wrap_config_setting_lookup_int, TIMED_PRESENCE);
    will_return(__wrap_config_setting_lookup_int, STUCK_HIGH_ALERT);
    will_return(__wrap_config_setting_lookup_int, STUCK_HIGH_FIELD_CHECKS);
    will_return(__wrap_config_setting_lookup_int, ISLAND);
    will_return_count(__wrap_config_setting_lookup_bool, CONFIG_TRUE, 5);

    // Test - create a params_t object
    params_t* self = params_new(NULL);

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_int_equal(self->lanes, LANES);
    assert_true(self->leftShoulder);
    assert_true(self->rightShoulder);
    assert_int_equal(self->maxScannerFailures, MAX_SCANNER_FAILURES);
    assert_int_equal(self->scannerFailTime, SCANNER_FAIL_TIME);
    assert_int_equal(self->timedPresence, TIMED_PRESENCE);
    assert_true(self->leftShoulderLocksFastLane);
    assert_true(self->rightShoulderLocksSlowLane);
    assert_true(self->preSovInTrip);
    assert_int_equal(self->stuckHighAlert, STUCK_HIGH_ALERT);
    assert_int_equal(self->stuckHighFieldChecks, STUCK_HIGH_FIELD_CHECKS);
    assert_int_equal(self->island, ISLAND);

    // Cleanup - destroy the object
    params_destroy(&self);
}

// test constructor for default configuration
static void
s_test_params_new_default(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - assign default values to the parameters
    will_return_count(__wrap_config_setting_lookup_int, -1, 7);
    will_return_count(__wrap_config_setting_lookup_bool, -1, 5);

    // Test - create a params_t object
    params_t* self = params_new(NULL);

    // // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_int_equal(self->lanes, DEFAULT_LANES);
    assert_int_equal(self->leftShoulder, DEFAULT_LEFT_SHOULDER);
    assert_int_equal(self->rightShoulder, DEFAULT_RIGHT_SHOULDER);
    assert_int_equal(self->maxScannerFailures,
          DEFAULT_MAX_SCANNER_FAILURES);
    assert_int_equal(self->scannerFailTime, DEFAULT_SCANNER_FAIL_TIME);
    assert_int_equal(self->timedPresence, DEFAULT_TIMED_PRESENCE);
    assert_int_equal(self->leftShoulderLocksFastLane,
          DEFAULT_LS_LOCKS_FAST_LANE);
    assert_int_equal(self->rightShoulderLocksSlowLane,
          DEFAULT_RS_LOCKS_SLOW_LANE);
    assert_int_equal(self->preSovInTrip, DEFAULT_PRE_SOV_IN_TRIP);
    assert_int_equal(self->stuckHighAlert, DEFAULT_STUCK_HIGH_ALERT);
    assert_int_equal(self->stuckHighFieldChecks,
          DEFAULT_STUCK_HIGH_FIELD_CHECKS);
    assert_int_equal(self->island, 0);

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

// test params_num_lanes() method
static void
s_test_params_num_lanes(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access number of lanes parameter
    params_t self = { lanes: DEFAULT_LANES };
    assert_int_equal(params_num_lanes(&self), DEFAULT_LANES);
}

// test params_left_shoulder() method
static void
s_test_params_left_shoulder(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access left shoulder present parameter
    params_t self = { leftShoulder: true};
    assert_true(params_left_shoulder(&self));
}

// test params_right_shoulder() method
static void
s_test_params_right_shoulder(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access right shoulder present parameter
    params_t self = { rightShoulder: true};
    assert_true(params_right_shoulder(&self));
}

// test params_max_scanner_failures() method
static void
s_test_params_max_scanner_failures(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access max scanner failures parameter
    params_t self = { maxScannerFailures: DEFAULT_MAX_SCANNER_FAILURES};
    assert_int_equal(params_max_scanner_failures(&self),
          DEFAULT_MAX_SCANNER_FAILURES);
}

// test params_scanner_fail_time() method
static void
s_test_params_scanner_fail_time(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access scanner fail time parameter
    params_t self = { scannerFailTime: DEFAULT_SCANNER_FAIL_TIME};
    assert_int_equal(params_scanner_fail_time(&self),
          DEFAULT_SCANNER_FAIL_TIME);
}

// test params_timed_presence() method
static void
s_test_params_timed_presence(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access timed presence parameter
    params_t self = { timedPresence: DEFAULT_TIMED_PRESENCE};
    assert_int_equal(params_timed_presence(&self),
          DEFAULT_TIMED_PRESENCE);
}

// test params_ls_locks_fast() method
static void
s_test_params_ls_locks_fast(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access left shoulder lock fast lane parameter
    params_t self = { leftShoulderLocksFastLane: true };
    assert_true(params_ls_locks_fast(&self));
}

// test params_rs_locks_slow() method
static void
s_test_params_rs_locks_slow(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access right shoulder lock fast lane parameter
    params_t self = { rightShoulderLocksSlowLane: true };
    assert_true(params_rs_locks_slow(&self));
}

// test params_pre_sov_in_trip() method
static void
s_test_params_pre_sov_in_trip(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access pre-SOV in trip parameter
    params_t self = { preSovInTrip: true };
    assert_true(params_pre_sov_in_trip(&self));
}

// test params_stuck_high_alert() method
static void
s_test_params_stuck_high_alert(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access field stuck high alert timeout parameter
    params_t self = {
        stuckHighAlert: DEFAULT_STUCK_HIGH_ALERT
    };
    assert_int_equal(params_stuck_high_alert(&self),
          DEFAULT_STUCK_HIGH_ALERT);
}

// test params_stuck_high_field_checks() method
static void
s_test_params_stuck_high_field_checks(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access stuck high fields parameter
    params_t self = { stuckHighFieldChecks: DEFAULT_STUCK_HIGH_FIELD_CHECKS };
    assert_int_equal(params_stuck_high_field_checks(&self),
          DEFAULT_STUCK_HIGH_FIELD_CHECKS);
}

// test params_island() method
static void
s_test_params_island(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access island parameter
    const int ISLAND = 67;
    params_t self = { island: ISLAND };
    assert_int_equal(params_island(&self), ISLAND);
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
        cmocka_unit_test(s_test_params_num_lanes),
        cmocka_unit_test(s_test_params_left_shoulder),
        cmocka_unit_test(s_test_params_right_shoulder),
        cmocka_unit_test(s_test_params_max_scanner_failures),
        cmocka_unit_test(s_test_params_scanner_fail_time),
        cmocka_unit_test(s_test_params_timed_presence),
        cmocka_unit_test(s_test_params_ls_locks_fast),
        cmocka_unit_test(s_test_params_rs_locks_slow),
        cmocka_unit_test(s_test_params_pre_sov_in_trip),
        cmocka_unit_test(s_test_params_stuck_high_alert),
        cmocka_unit_test(s_test_params_stuck_high_field_checks),
        cmocka_unit_test(s_test_params_island)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
