/**
 * process.c    A child process.
 *
 *  Created on: 25-Jan-2017
 *      Author: procters
 */

#include <assert.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>
#include <time.h>
#include <unistd.h>
#include <sys/prctl.h>
#include <sys/wait.h>

#include "process.h"


/****
  Constants
 */

#define CHECK_PERIOD    100     // termination check period, msec


/****
  Data structures
 */

// the class definition
struct _process {
    pid_t           pid;        // the process ID
    int             timeout;    // termination timeout, msec
};


/****
  Implementation
 */

// create the process
process_t*
process_new(
    const char* file,
    const char** args,
    const char* libpath,
    int timeout
){
    // make a note of our process ID
    pid_t ppid = getpid();

    // fork to create a new process
    int pid = fork();
    if (pid < 0) {
        syslog(LOG_WARNING, "Fork failed: %m");
        return NULL;
    }

    // check whether we're parent or child
    if (!pid) {
        // force the parent to send us SIGTERM when it terminates
        if (prctl(PR_SET_PDEATHSIG, SIGTERM) < 0) {
            syslog(LOG_WARNING, "%s: set death signal failed: %m",
                  file);
            abort();
        }

        // make sure the parent is still alive (i.e. didn't exit just
        // before we set the death signal)
        if (getppid() != ppid) {
            syslog(LOG_WARNING, "%s: parent exited", file);
            abort();
        }

        // if a library path was specified
        if (libpath) {
            // if we have an existing path
            char* new_path;
            const char* old_path = getenv("LD_LIBRARY_PATH");
            if (old_path) {
                // prepend the new path to the existing path
                new_path = malloc(strlen(old_path) + strlen(libpath) + 2);
                sprintf(new_path, "%s:%s", libpath, old_path);
            }
            else {
                // else just copy the new path
                new_path = strdup(libpath);
            }

            // set the new path in the environment, and free it
            setenv("LD_LIBRARY_PATH", new_path, 1);
            free(new_path);
        }

        // execute the application
        execvp(file, (char**)args);

        // if we reach here, application execution failed
        syslog(LOG_WARNING, "Execution of %s failed: %m", file);
        abort();
    }

    // this is the parent process - allocate space for the object
    process_t* self = malloc(sizeof(process_t));
    assert(self);

    // store the process ID and termination timeout
    self->pid = pid;
    self->timeout = timeout;

    // return the new object
    return self;
}

// destructor
void
process_destroy(
    process_t** p_self
){
    process_t* self = *p_self;
    if (self) {
        // if the process is still running
        if (process_wait(self) < 0) {
            // tell the process to abort and generate a coredump
            syslog(LOG_WARNING, "Process ID %d still running; aborting",
                  self->pid);
            kill(self->pid, SIGABRT);

            // wait to allow the process to terminate cleanly
            if (process_wait(self) < 0) {
                // still running, so kill it forcibly
                syslog(LOG_WARNING, "Process ID %d abort failed; killing",
                      self->pid);
                kill(self->pid, SIGKILL);

                // wait again for termination (should be immediate)
                process_wait(self);
            }
        }

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the process ID
int
process_id(
    process_t* self
){
    return self->pid;
}

// check if the process is still running
bool
process_running(
    process_t* self
){
    // if we have no process, no action required
    if (!self->pid)
        return false;

    // if the process hasn't terminated, return positively
    int status;
    int rc = waitpid(self->pid, &status, WNOHANG);
    if (!rc)
        return true;

    // check for an error
    if (rc < 0) {
        // the call failed - shouldn't happen
        syslog(LOG_WARNING, "Wait failed: %m");
        return true;
    }

    // the process has terminated
    if (WIFEXITED(status)) {
        // normal termination
        syslog(LOG_NOTICE, "Process ID %d exited (%d)", rc,
              WEXITSTATUS(status));
    }
    else if (WIFSIGNALED(status)) {
        // terminated via a signal
        int sig = WTERMSIG(status);
        syslog(LOG_WARNING, "Process ID %d %s by signal %d", rc,
              strsignal(sig), sig);
    }
    else {
        // this shouldn't happen
        syslog(LOG_WARNING, "Process ID %d terminated, unknown status %d",
              rc, status);
    }

    // clear the process ID
    self->pid = 0;

    // return negative result
    return false;
}

// wait for termination
int
process_wait(
    process_t* self
){
    // compute how many iterations we will wait for
    int count = 1;
    int period = self->timeout;
    if (self->timeout > CHECK_PERIOD) {
        count = self->timeout / CHECK_PERIOD;
        period = CHECK_PERIOD;
    }

    // compute the delay per iteration
    const struct timespec delay = {
        period / 1000,
        (period * 1000000) % 1000000000
    };

    // wait to allow the process to terminate cleanly
    while (count-- > 0 && process_running(self))
        nanosleep(&delay, NULL);

    // return successfully if we are no longer running
    return !process_running(self)? 0: -1;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Wrapper functions
 */

// wrap the fork() function
pid_t
__wrap_fork(
    void
){
    // return the mocked result
    return mock_type(pid_t);
}

// wrap the prctl() function
int
__wrap_prctl(
    int option,
    unsigned long arg2,
    unsigned long arg3,
    unsigned long arg4,
    unsigned long arg5
){
    // unchecked parameters
    (void)option;
    (void)arg2;
    (void)arg3;
    (void)arg4;
    (void)arg5;

    // return -1 in order to exercise lines 67-69, which handles the error
    // - process_new() function still continues normally because we have
    // wrapped the abort() function to do nothing
    return -1;
}

// wrap the abort() function
void
__wrap_abort(
    void
){
    // do nothing
}

// wrap the execvp() function
int
__wrap_execvp(
    const char *name,
    const char *argv[]
){
    // unchecked parameters
    (void)name;
    (void)argv;

    // return successfully
    return 0;
}

// wrap the kill() function
int
__wrap_kill(
    pid_t pid,
    int sig
){
    // check that we received the expected parameters
    check_expected(pid);
    check_expected(sig);

    // return successfully
    return 0;
}

// wrap the waitpid() function
int
__wrap_waitpid(
    pid_t pid,
    int *status,
    int options
){
    // unchecked parameter
    (void)options;

    // check if error returned
    int retval = mock_type(int);
    if (retval <= 0) {
        return retval;
    }

    // check that we received the expected parameter
    check_expected(pid);

    // assign status
    *status = mock_type(int);

    // return mock result
    return retval;
}


/****
 * Tests
 */

// test constructor for a parent process
static void
s_test_process_new(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate the call to fork() - returns PID of a spawned
    //         child process
    const pid_t PID = 1111;
    will_return(__wrap_fork, PID);

    // Test - create a process_t object
    const int TIMEOUT = 1000;
    process_t* self = process_new(NULL, NULL, NULL, TIMEOUT);

    // Result 1 - object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_int_equal(self->pid, PID);
    assert_int_equal(self->timeout, TIMEOUT);

    // Cleanup - object pointer is nullified
    free(self);
}

// test constructor for a child process
static void
s_test_process_new_child(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate the call to fork() - returns 0 for simulating
    //         child process
    will_return(__wrap_fork, 0);

    // Test - process_t object is not created in the child process
    process_t* self = process_new(NULL, NULL, "LIB_PATH", 0);

    // Cleanup - object would not normally be created, but because we
    //           have wrapped abort() to do nothing, we are falling
    //           through to the object creation code, which is normally
    //           executed in the parent process
    free(self);
}

// test constructor for failed to create a child process
static void
s_test_process_new_fail(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate the call to fork() - returns -1 for fail to
    //         create child process
    will_return(__wrap_fork, -1);

    // Test - try to create a process_t object
    process_t* self = process_new(NULL, NULL, NULL, 0);

    // Result - no object is created
    assert_null(self);
}

// test destructor
static void
s_test_process_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - first, create the test object and assign components
    process_t* self = malloc(sizeof(process_t));
    const pid_t PID = 1111;     // create a fake pid
    self->pid = PID;
    self->timeout = 0;

    // ... next, simulate the call to waitpid() function for six calls -
    // returns 0 for first 5 calls indicating the process is runnning
    // and returns 1 for normal termination of process for the last call,
    expect_value(__wrap_waitpid, pid, PID);
    will_return_count(__wrap_waitpid, 0, 5);
    will_return(__wrap_waitpid, 1);
    will_return(__wrap_waitpid, 0); // assigns status for the last call

    // ... then simulate the call to kill() function for two times
    expect_value_count(__wrap_kill, pid, PID, 2);
    expect_value(__wrap_kill, sig, SIGABRT);
    expect_value(__wrap_kill, sig, SIGKILL);

    // Test - destroy the process object
    process_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test accessor
static void
s_test_process_id(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object
    const pid_t PID = 1111;
    process_t self = { pid: PID };

    // Test - access the process ID
    pid_t pid = process_id(&self);

    // Result - PID is returned
    assert_int_equal(pid, PID);
}

// test process_running method
static void
s_test_process_running(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with the creation of the test object,...
    process_t self = { pid: 1111 };

    // ... then simulate the call to waitpid() function to return 0 for
    // process is runnning uninterruptedly
    will_return(__wrap_waitpid, 0);

    // Test - check if the process is running
    bool rc = process_running(&self);

    // Result - returns true because process running successfully
    assert_true(rc);
}

// test process_running method for failed wait
static void
s_test_process_running_waitfail(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with the creation of the test object,...
    process_t self = { pid: 1111 };

    // ... then simulate the call to waitpid() function to return -1 for
    // failed wait
    will_return(__wrap_waitpid, -1);

    // Test - check if the process is running
    bool rc = process_running(&self);

    // Result - process not terminated
    assert_true(rc);
}

// test process_running method for a normal termination
static void
s_test_process_running_normaltermination(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with the creation of the test object,...
    const pid_t PID = 1111;
    process_t self = { pid: PID };

    // ... then simulate the call to waitpid() function to return PID
    // for normal termination of process
    expect_value(__wrap_waitpid, pid, PID);
    will_return(__wrap_waitpid, PID);
    will_return(__wrap_waitpid, 0);

    // Test - check if the process is running
    bool rc = process_running(&self);

    // Result 1 - process is terminated normally
    assert_false(rc);

    // Result 2 - process ID is cleared
    assert_int_equal(self.pid, 0);
}

// test process_running method for termination via a signal
static void
s_test_process_running_signaltermination(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with creation of the test object,...
    const pid_t PID = 1111;
    process_t self = { pid: PID };

    // ... simulate the call to waitpid() function to return PID - status
    // value indicates termination via signal
    expect_value(__wrap_waitpid, pid, PID);
    will_return(__wrap_waitpid, PID);
    will_return(__wrap_waitpid, SIGTERM);

    // Test - check if the process is running
    bool rc = process_running(&self);

    // Result 1 - process is terminated via a signal
    assert_false(rc);

    // Result 2 - process ID is cleared
    assert_int_equal(self.pid, 0);
}

// test process_running method for termination with unknown status
static void
s_test_process_running_unknowntermination(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - begin with creation of the test object,...
    const pid_t PID = 1111;
    process_t self = { pid: PID };

    // ... then simulate the call to waitpid() function to return PID for
    // the process is terminated and assign -1 to status for unknown status
    expect_value(__wrap_waitpid, pid, PID);
    will_return(__wrap_waitpid, PID);
    will_return(__wrap_waitpid, W_STOPCODE(0));

    // Test - check if the process is running
    bool rc = process_running(&self);

    // Result 1 - process is terminated with unknown status
    assert_false(rc);

    // Result 2 - process ID is cleared
    assert_int_equal(self.pid, 0);
}

// test process_running method with no process
static void
s_test_process_running_withnoprocess(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object and initlialise process ID 
    process_t self = { pid: 0 };

    // Test - check for running process
    bool rc = process_running(&self);

    // Result - returns false
    assert_false(rc);
}

// test process_wait method
static void
s_test_process_wait(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object and initlialise components
    process_t self = { pid: 0, timeout: 1000 };

    // Test - wait for the process termination
    int rc = process_wait(&self);

    // Result - returns successfully
    assert_int_equal(rc, 0);
}

// self-test function
int
process_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_process_new),
        cmocka_unit_test(s_test_process_new_child),
        cmocka_unit_test(s_test_process_new_fail),
        cmocka_unit_test(s_test_process_destroy),
        cmocka_unit_test(s_test_process_id),
        cmocka_unit_test(s_test_process_running),
        cmocka_unit_test(s_test_process_running_waitfail),
        cmocka_unit_test(s_test_process_running_normaltermination),
        cmocka_unit_test(s_test_process_running_signaltermination),
        cmocka_unit_test(s_test_process_running_unknowntermination),
        cmocka_unit_test(s_test_process_running_withnoprocess),
        cmocka_unit_test(s_test_process_wait)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME