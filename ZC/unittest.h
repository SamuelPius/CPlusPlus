/**
 * unittest.h   Header for unit test programs.
 *
 *  Created on: 13-Jan-2021
 *      Author: procters
 */

#ifndef UNITTEST_H_
#define UNITTEST_H_

#include <setjmp.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>

#include <cmocka.h>

#define STR(x)          #x
#define XSTR(x)         STR(x)

#define CONCAT(x,y)     x ## y
#define XCONCAT(x,y)    CONCAT(x, y)

// define the function names for test, setup, and teardown
#define TEST_FN         XCONCAT(TESTNAME, _test)
#define SETUP_FN        XCONCAT(TESTNAME, _test_setup)
#define TEARDOWN_FN     XCONCAT(TESTNAME, _test_teardown)

// define the macro to run the unit tests
#define RUN_UNIT_TESTS(tests) cmocka_run_group_tests_name(  \
      XSTR(TESTNAME),                                       \
      tests,                                                \
      SETUP_FN,                                             \
      TEARDOWN_FN)

// flag to indicate whether we're currently running tests
extern bool g_tests_running;

// helper function to generate a fake object pointer
void* g_fakeptr(void);

// declare the test, setup, and teardown functions
int                         TEST_FN(void);
int __attribute__((weak))   SETUP_FN(void** state);
int __attribute__((weak))   TEARDOWN_FN(void** state);

#endif // UNITTEST_H_
