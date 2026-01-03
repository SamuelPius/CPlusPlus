/**
 * unittest.c   main() function for unit test programs.
 *
 *  Created on: 13-Jan-2021
 *      Author: procters
 */

#include <stdbool.h>
#include <stdio.h>
#include <syslog.h>

#include "unittest.h"

// the 'tests running' flag
bool g_tests_running;

// helper function to generate a fake object pointer
void*
g_fakeptr(
    void
){
    // start from "no value used yet"
    static uintptr_t last_value = 0;

    // return the next value
    return (void*)++last_value;
}

// define an empty setup function as a default implementation
int
SETUP_FN(
    void** state
){
    // unused parameters
    (void)state;

    // return successfully
    return 0;
}

// define an empty teardown function as a default implementation
int
TEARDOWN_FN(
    void** state
){
    // unused parameters
    (void)state;

    // return successfully
    return 0;
}

// main function
int main(
    void
){
    // set the flag to indicate that we're running the tests
    g_tests_running = true;

    // run the test functions
    int rc = TEST_FN();

    // clear the 'test running' flag
    g_tests_running = false;

    // close stdin, stdout, stderr, and the system logger, to prevent
    // valgrind complaining about open file descriptors
    fclose(stdin);
    fclose(stdout);
    fclose(stderr);
    closelog();

    // return the result code
    return rc;
}
