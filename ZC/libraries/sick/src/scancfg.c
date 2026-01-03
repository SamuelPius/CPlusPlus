/**
 * scancfg.c    Scanner configuration.
 *
 *  Created on: 18-Oct-2016
 *      Author: procters
 */

#include "zcphase2.h"

#include "scancfg.h"


/****
  Constants
 */

#define CFG_HEIGHT                  "height"
#define CFG_LANE_WIDTH              "laneWidth"
#define CFG_FREQUENCY               "frequency"
#define CFG_ANGLE_START             "angleStart"
#define CFG_ANGLE_INTERVAL          "angleInterval"
#define CFG_STEPS                   "steps"

#define M_PI                        3.14159265358979323846
#define DEG_PER_RAD                 (180.0 / M_PI)

// default configuration parameters
static const scancfg_t s_defaults = {
    650,                        // scanner height, cm
    366,                        // lane width, cm
    100.0,                      // scan frequency
    56.0 / DEG_PER_RAD,         // starting scan angle, rad
    1.0 / DEG_PER_RAD,          // scan angle interval, rad
    69                          // number of steps in scan
};


/****
  Implementation
 */

// constructor
scancfg_t*
scancfg_new(
    const config_setting_t* cfg
){
    // allocate space
    scancfg_t* self = zmalloc(sizeof(scancfg_t));
    assert(self);

    // initialise with defaults
    *self = s_defaults;

    // get scanner height
    config_setting_lookup_int(cfg, CFG_HEIGHT, &self->height);

    // get lane width
    config_setting_lookup_int(cfg, CFG_LANE_WIDTH, &self->laneWidth);

    // get scan frequency
    config_setting_lookup_float(cfg, CFG_FREQUENCY, &self->frequency);

    // get starting scan angle
    if (config_setting_lookup_float(cfg, CFG_ANGLE_START,
          &self->startAngle)) {
        // convert to radians
        self->startAngle /= DEG_PER_RAD;
    }

    // get scan angle interval
    if (config_setting_lookup_float(cfg, CFG_ANGLE_INTERVAL,
          &self->angleInterval)) {
        // convert to radians
        self->angleInterval /= DEG_PER_RAD;
    }

    // get number of steps
    config_setting_lookup_int(cfg, CFG_STEPS, &self->steps);

    // return the new object
    return self;
}

// destructor
void
scancfg_destroy(
    scancfg_t** p_self
){
    scancfg_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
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
    // unchecked parameter
    (void)setting;

    // check that we received the expected parameters
    check_expected(name);
    
    // store field value
    *value = mock_type(int);

    // always returns true
    return CONFIG_TRUE;
}

// wrap the config_setting_lookup_float() function
int
__wrap_config_setting_lookup_float(
    const config_setting_t* setting, 
    const char* name, 
    double* value
){
    // unchecked parameter
    (void)setting;

    // check that we received the expected parameter
    check_expected(name);

    // assign return value
    *value = mock_type(int);

    // always returns true
    return CONFIG_TRUE;
}


/****
 * Tests
 */

// test the constructor
static void
s_test_scancfg_new(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - simulate the scanner configuration for integer type -
    //           First call assigns HEIGHT...
    const int HEIGHT = 700;
    expect_string(__wrap_config_setting_lookup_int, name, CFG_HEIGHT);
    will_return(__wrap_config_setting_lookup_int, HEIGHT);

    // ... second call assigns WIDTH...
    const int WIDTH = 350;
    expect_string(__wrap_config_setting_lookup_int, name, CFG_LANE_WIDTH);
    will_return(__wrap_config_setting_lookup_int, WIDTH);

    // ... third call assigns STEPS
    const int STEPS = 70;
    expect_string(__wrap_config_setting_lookup_int, name, CFG_STEPS);
    will_return(__wrap_config_setting_lookup_int, STEPS);

    // Setup 2 - simulate the scanner configuration for float type -
    //           First call assigns FREQUENCY...
    const int FREQUENCY = 80.0;
    expect_string(__wrap_config_setting_lookup_float, name, CFG_FREQUENCY);
    will_return(__wrap_config_setting_lookup_float, FREQUENCY);

    // ... second call assigns ANGLE_START...
    const int ANGLE_START = 60.0;
    expect_string(__wrap_config_setting_lookup_float, name, CFG_ANGLE_START);
    will_return(__wrap_config_setting_lookup_float, ANGLE_START);

    // ... third call assigns ANGLE_INTERVAL
    const int ANGLE_INTERVAL = 2.0;
    expect_string(__wrap_config_setting_lookup_float, name, CFG_ANGLE_INTERVAL);
    will_return(__wrap_config_setting_lookup_float, ANGLE_INTERVAL);

    // Test - create the test object
    scancfg_t* scancfg = scancfg_new(g_fakeptr());

    // Result 1 - the object is created
    assert_non_null(scancfg);

    // Result 2 - all components are assigned correctly
    assert_int_equal(scancfg->height, HEIGHT);
    assert_int_equal(scancfg->laneWidth, WIDTH);
    assert_int_equal(scancfg->frequency, FREQUENCY);
    assert_float_equal(scancfg->startAngle, ANGLE_START / DEG_PER_RAD,
          1e-6);
    assert_float_equal(scancfg->angleInterval, 
          ANGLE_INTERVAL / DEG_PER_RAD, 1e-6);
    assert_int_equal(scancfg->steps, STEPS);

    // Cleanup - destroy the test object
    scancfg_destroy(&scancfg);
}

// test the destructor
static void
s_test_scancfg_destructor(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object
    scancfg_t* self = malloc(sizeof(scancfg_t));

    // Test - destroy the object
    scancfg_destroy(&self);

    // Result - the pointer is nullified
    assert_null(self);
}

// self-test function
int
scancfg_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_scancfg_new),
        cmocka_unit_test(s_test_scancfg_destructor),
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
