/**
 * processmgr.c         Manager for child processes.
 *
 *  Created on: 08-Mar-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "process.h"
#include "processmgr.h"


/****
  Data structures
 */

// the class definition
struct _processmgr {
    msec_t      timeout;        // process termination timeout
    zlistx_t*   items;          // the items
};

// structure to hold an item
struct _item {
    process_t*  process;        // the process
    zactor_t*   killer;         // the async process termination thread
};


/****
  Helpers
 */

// destroy an item
static void
s_item_destroy(
    struct _item** p_item
){
    struct _item* item = *p_item;
    if (item) {
        // destroy the process killer
        zactor_destroy(&item->killer);

        // destroy the process
        process_destroy(&item->process);

        // free the storage
        free(item);
        *p_item = NULL;
    }
}

// create a process
static process_t*
s_create(
    processmgr_t* self,
    const char* argv[],
    const char* libpath
){
    // create the process
    process_t* process = process_new(argv[0], argv, libpath, self->timeout);

    // if the process was created successfully
    if (process) {
        // create the process item
        struct _item* item = zmalloc(sizeof(struct _item));
        assert(item);
        item->process = process;

        // store the process item in the list
        zlistx_add_end(self->items, item);
    }

    // return the new process
    return process;
}

// kill a process
static void
s_kill(
    zsock_t* pipe,
    void* arg
){
    // signal the pipe
    zsock_signal(pipe, 0);

    // destroy the process
    struct _item* item = arg;
    process_destroy(&item->process);
}


/****
  Implementation
 */

// create the processmgr
processmgr_t*
processmgr_new(
    int timeout
){
    // allocate space
    processmgr_t* self = zmalloc(sizeof(processmgr_t));
    assert(self);

    // create the list of process items
    self->items = zlistx_new();
    assert(self->items);
    zlistx_set_destructor(self->items,
          (zlistx_destructor_fn*)s_item_destroy);

    // set the process termination timeout
    self->timeout = timeout;

    // return the new object
    return self;
}

// destructor
void
processmgr_destroy(
    processmgr_t** p_self
){
    processmgr_t* self = *p_self;
    if (self) {
        // destroy the process items
        zlistx_destroy(&self->items);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// create a child process
process_t*
processmgr_create(
    processmgr_t* self,
    const char* executable
){
    // make an array to store the argument pointers
    const char* argv[] = { executable, NULL };

    // return the new process
    return s_create(self, argv, NULL);
}

// create a child process with arguments
process_t*
processmgr_createx(
    processmgr_t* self,
    const char* executable,
    zlistx_t* args,
    const char* libpath
){
    // make an array to store the exe, arg pointers, and null terminator
    int num_args = zlistx_size(args);
    const char** argv = zmalloc((num_args + 2) * sizeof(char*));
    assert(argv);

    // the first argument is the executable
    *argv = executable;

    // populate the array
    const char** argvp = argv + 1;
    for (const char* arg = zlistx_first(args); arg; arg = zlistx_next(args))
        *argvp++ = arg;

    // add the null terminator
    *argvp = NULL;

    // create the process
    process_t* process = s_create(self, argv, libpath);

    // free the argument array
    free(argv);

    // return the process
    return process;
}

// asynchronously terminate a child process
void
processmgr_terminate(
    processmgr_t* self,
    process_t** p_process
){
    // iterate through the list of process items
    struct _item* item = zlistx_first(self->items);
    while (item) {
        // if the process no longer exists
        if (!item->process) {
            // delete the item
            zlistx_delete(self->items, zlistx_cursor(self->items));
        }
        else if (item->process == *p_process && !item->killer) {
            // target process, not yet being killed - check if running
            if (!process_running(*p_process)) {
                // not running, so destroy it immediately
                zlistx_delete(self->items, zlistx_cursor(self->items));
            }
            else {
                // create an actor to asynchronously terminate the process
                zsys_info("Scheduling PID %d for termination",
                      process_id(item->process));
                item->killer = zactor_new(s_kill, item);
            }
        }

        // move to the next process item
        item = zlistx_next(self->items);
    }

    // nullify the reference
    *p_process = NULL;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Wrapper functions
 */

// wrap the zactor_destroy() function
void
__wrap_zactor_destroy(
    zactor_t** p_self
){
    // nullify the pointer
    *p_self = NULL;
}

// wrap the zactor_new() function
zactor_t*
__wrap_zactor_new(
    zactor_fn task,
    void *args
){
    // unused parameter
    (void)args;

    // check expected parameters
    check_expected(task);

    // return mock result
    return mock_type(zactor_t*);
}

// wrap the process_destroy() function
void
__wrap_process_destroy(
    process_t** p_self
){
    // nullify the pointer
    *p_self = NULL;
}

// wrap the process_new() function
process_t*
__wrap_process_new(
    const char* file,
    const char** args,
    const char* libpath,
    int timeout
){
    // unchecked parameters
    (void)file;
    (void)args;
    (void)libpath;
    (void)timeout;

    // return mock result
    return mock_type(process_t*);
}

// wrap the process_running() function
bool
__wrap_process_running(
    process_t* self
){
    // unchecked parameter
    (void)self;

    // return mock result
    return mock_type(bool);
}

// wrap the process_id() function
int
__wrap_process_id(
    process_t* self
){
    // unchecked parameter
    (void)self;

    // return a fake process ID
    return 1111;
}

// wrap the function zsock_signal() function
int
__wrap_zsock_signal(
    void *self,
    byte status
){
    //unchecked parameters
    (void)self;
    (void)status;

    // return successfully
    return 0;
}


/****
 * Tests
 */

// test s_item_destroy() method
static void
s_test_s_item_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create an _item object
    struct _item* item = malloc(sizeof(struct _item));
    item->killer = g_fakeptr();
    item->process = g_fakeptr();

    // Test - destroy the object
    s_item_destroy(&item);

    // Result - object pointer is nullified
    assert_null(item);
}

// test s_create() method
static void
s_test_s_create(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - create the test object and initialize components
    processmgr_t self = { items: zlistx_new(), timeout: 0 };
    
    // Setup 2 - simulate to create a fake process
    process_t* PROCESS = g_fakeptr();
    will_return(__wrap_process_new, PROCESS);

    // Test - create a process
    const char* argv[] = { NULL, NULL };
    process_t* process = s_create(&self, argv, NULL);

    // Result 1 - object is created
    assert_ptr_equal(process, PROCESS);

    // Result 2 - the process is stored
    struct _item* item = zlistx_first(self.items);
    assert_ptr_equal(item->process, PROCESS);

    // Cleanup - free the items list and the item
    zlistx_destroy(&self.items);
    free(item);
}

// test s_kill() method
static void
s_test_s_kill(
    void** state
){
    // unused parameters
    (void)state;

    // Test - kill a process
    struct _item item = { process: g_fakeptr() };
    s_kill(NULL, &item);

    // Result - the process is destroyed
    assert_null(item.process);
}

// test the constructor
static void
s_test_processmgr_new(
    void** state
){
    // unused parameters
    (void)state;

    // Test - create processmgr_t object
    const msec_t TIMEOUT = 100;
    processmgr_t* self = processmgr_new(TIMEOUT);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - timeout is assigned
    assert_int_equal(self->timeout, TIMEOUT);

    // Cleanup - destroy the object
    processmgr_destroy(&self);
}

// test the destructor
static void
s_test_processmgr_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object and initialize item list component
    processmgr_t* self = malloc(sizeof(processmgr_t));
    self->items = zlistx_new();

    // Test - destroy the object
    processmgr_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test processmgr_create() method
static void
s_test_processmgr_create(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - create the test object
    processmgr_t* self = processmgr_new(0);

    // Setup 2 - prepare a fake PROCESS to be created
    process_t* PROCESS = g_fakeptr();
    will_return(__wrap_process_new, PROCESS);

    // Test  - create a child process
    process_t* process = processmgr_create(self, NULL);

    // Result 1 - the process is created 
    assert_ptr_equal(process,  PROCESS);

    // Result 2 - it is stored in the items list
    assert_int_equal(zlistx_size(self->items), 1);

    // Cleanup - destroy the test object
    processmgr_destroy(&self);
}

// test processmgr_createx() method
static void
s_test_processmgr_createx(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - create an arguement list and add an argument
    zlistx_t* args = zlistx_new();
    zlistx_add_end(args, (void*)"ARG");

    // Setup 2 - create the test object
    processmgr_t* self = processmgr_new(0);

    // Setup 3 - simulate creation of a process
    process_t* PROCESS = g_fakeptr();
    will_return(__wrap_process_new, PROCESS);

    // Test - create a child process with arguements
    process_t* process = processmgr_createx(self, NULL, args, NULL);

    // Result 1 - process is created
    assert_ptr_equal(process, PROCESS);

    // Result 2 - it is stored in the item list
    assert_int_not_equal(zlistx_size(self->items), 0);

    // Cleanup - free the item list and the test object
    zlistx_destroy(&args);
    processmgr_destroy(&self);
}

// test processmgr_terminate() method
static void
s_test_processmgr_terminate(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - add a process item to the list...
    process_t* PROCESS = g_fakeptr();
    struct _item item = { process: PROCESS };
    processmgr_t self = { items: zlistx_new() };
    zlistx_add_end(self.items, &item);

    // ... followed by a check if the process is running...
    will_return(__wrap_process_running, true);

    // ... then prepare an actor to terminate the process
    zactor_t* KILLER = g_fakeptr();
    expect_value(__wrap_zactor_new, task, s_kill);
    will_return(__wrap_zactor_new, KILLER);

    // Test - kill the process
    processmgr_terminate(&self, &PROCESS);

    // Result - process killer is initiated
    struct _item* items = zlistx_first(self.items);
    assert_ptr_equal(items->killer, KILLER);

    // Cleanup - destroy item list
    zlistx_destroy(&self.items);
}

// test processmgr_terminate() method for process not running
static void
s_test_processmgr_terminate_notrunning(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - add a process item to the list...
    process_t* PROCESS = g_fakeptr();
    processmgr_t self = { items: zlistx_new() };
    struct _item item = { process: PROCESS };
    zlistx_add_end(self.items, &item);

    // ... check if the process is not running
    will_return(__wrap_process_running, false);

    // Test - try to kill the process
    processmgr_terminate(&self, &PROCESS);

    // Result - process list is empty
    assert_int_equal(zlistx_size(self.items), 0);

    // Cleanup - destroy the item list
    zlistx_destroy(&self.items);
}

// test processmgr_terminate() method when no process exists
static void
s_test_processmgr_terminate_noprocess(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - add an item with no process
    processmgr_t self = { items: zlistx_new() };
    struct _item item = { process: NULL };
    zlistx_add_end(self.items, &item);

    // Test - try to kill the process that does not exist
    process_t* PROCESS = g_fakeptr();
    processmgr_terminate(&self, &PROCESS);

    // Result - process list is empty
    assert_int_equal(zlistx_size(self.items), 0);

    // Cleanup - destroy the item list
    zlistx_destroy(&self.items);
}

// self-test function
int
processmgr_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_item_destroy),
        cmocka_unit_test(s_test_s_create),
        cmocka_unit_test(s_test_s_kill),
        cmocka_unit_test(s_test_processmgr_new),
        cmocka_unit_test(s_test_processmgr_destroy),
        cmocka_unit_test(s_test_processmgr_create),
        cmocka_unit_test(s_test_processmgr_createx),
        cmocka_unit_test(s_test_processmgr_terminate),
        cmocka_unit_test(s_test_processmgr_terminate_notrunning),
        cmocka_unit_test(s_test_processmgr_terminate_noprocess)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME