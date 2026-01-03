/**
 * logging.c    Logging-related utility functions.
 *
 *  Created on: 09-Nov-2016
 *      Author: procters
 */

#include <stddef.h>
#include <strings.h>
#define SYSLOG_NAMES
#include <syslog.h>


/****
  Implementation
 */

// set log level
int
set_loglevel(
    const char* name
){
    // find the named log level
    int* level = NULL;
    for (int i = 0; !level && prioritynames[i].c_name; ++i)
        if (strcasecmp(name, prioritynames[i].c_name) == 0)
            level = &prioritynames[i].c_val;

    // make sure we found the level
    if (!level) {
        syslog(LOG_WARNING, "Unrecognised log level: %s", name);
        return -1;
    }

    // set the log level
    syslog(LOG_NOTICE, "Setting log level to %s", name);
    setlogmask(LOG_UPTO(*level));

    // return successfully
    return 0;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
  Wrapper functions
 */

// wrap the setlogmask() function
int
__wrap_setlogmask(
    int mask
){
    // check that we received the expected parameter value
    check_expected(mask);

    // return
    return 0;
}


/****
  Tests
 */

// test setting the log level
static void
s_test_set_loglevel_good(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - we expect the logmask to be set to all priorities up to
    //         LOG_WARNING
    expect_value(__wrap_setlogmask, mask, LOG_UPTO(LOG_WARNING));

    // Test - set the log level
    int rc = set_loglevel("WARNING");

    // Result - the operation succeeded
    assert_int_equal(rc, 0);
}

// test trying to set the log level to an invalid value
static void
s_test_set_loglevel_bad(
    void** state
){
    // unused parameters
    (void)state;

    // Test - try to set the log level to an invalid value
    int rc = set_loglevel("INVALID");

    // Result - the operation failed
    assert_int_equal(rc, -1);
}

// self-test function
int
logging_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_set_loglevel_good),
        cmocka_unit_test(s_test_set_loglevel_bad),
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
