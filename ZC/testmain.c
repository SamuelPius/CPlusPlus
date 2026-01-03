/**
 * testmain.c   main() function for test programs.
 *
 *  Created on: 05-Mar-2020
 *      Author: procters
 */

#include <stdio.h>
#include <syslog.h>

#define STR(x)                  #x
#define XSTR(x)                 STR(x)

#define CONCAT(x,y)     x ## y
#define XCONCAT(x,y)    CONCAT(x, y)

#define TEST_FN(x)      XCONCAT(CLASSNAME, _test)


// forward-declare test function
void TEST_FN(CLASSNAME)(void);

// main function
int main(
    void
){
    // test starting
    printf(" * " XSTR(CLASSNAME) ": ");
    fflush(stdout);

    // run the test function
    TEST_FN(CLASSNAME)();

    // test completed
    printf("OK\n");

    // close stdin, stdout, stderr, and the system logger, to prevent
    // valgrind complaining about open file descriptors
    fclose(stdin);
    fclose(stdout);
    fclose(stderr);
    closelog();

    // return successfully
    return 0;
}
