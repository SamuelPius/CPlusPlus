/**
 * dynlib.c     Encapsulates access to a dynamically linked library.
 *
 *  Created on: 13-Nov-2016
 *      Author: procters
 */

#include <assert.h>
#include <dlfcn.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <syslog.h>

#include "dynlib.h"


/****
  Data structures
 */

// the class
struct _dynlib {
    char*       filename;           // the name of the library file
    void*       handle;             // handle to the library
};


/****
  Implementation
 */

// constructor
dynlib_t*
dynlib_new(
    const char* libname,
    bool* loaded
){
    // allocate space
    dynlib_t* self = malloc(sizeof(dynlib_t));
    assert(self);

    // create the shared object file name
    self->filename = malloc(strlen(libname) + 7);
    assert(self->filename);
    sprintf(self->filename, "lib%s.so", libname);

    // check if the file is already open - if so, return immediately
    self->handle = dlopen(self->filename, RTLD_NOW | RTLD_NOLOAD);
    if (self->handle) {
        *loaded = false;
        return self;
    }

    //  not open yet - try to open
    self->handle = dlopen(self->filename, RTLD_NOW);
    if (!self->handle) {
        // failed to load
        syslog(LOG_WARNING, "Failed to open %s: %s", self->filename,
              dlerror());
        dynlib_destroy(&self);
        return NULL;
    }

    // opened for the first time
    *loaded = true;

    // return the new object
    return self;
}

// destructor
void
dynlib_destroy(
    dynlib_t** p_self
){
    assert(p_self);
    dynlib_t* self = *p_self;
    if (self) {
        // if we opened the library
        if (self->handle) {
            // close the library
            int rc = dlclose(self->handle);
            if (rc) {
                syslog(LOG_WARNING, "Failed to close %s: %s(%d)", 
                      self->filename, dlerror(), rc);
            }
        }

        // free the filename
        free(self->filename);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the name of the library file
const char*
dynlib_file(
    dynlib_t* self
){
    return self->filename;
}

// access a symbol within the library
void*
dynlib_symbol(
    dynlib_t* self,
    const char* name
){
    return dlsym(self->handle, name);
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Wrapper functions
 */

// wrap the dlopen() function
void*
__wrap_dlopen(
    const char* filename,
    int flags
){
    // check that we received the expected parameters
    check_expected(filename);
    check_expected(flags);

    // return the mocked result
    return mock_type(void*);
}

// wrap the dlclose() function
int
__wrap_dlclose(
    void* handle
){
    // check that we received the expected parameter
    check_expected(handle);

    // return the mocked result
    return mock_type(int);
}

// wrap the dlsym() function
void*
__wrap_dlsym(
    void* handle,
    const char* symbol
){
    // check that we received the expected parameters
    check_expected(handle);
    check_expected(symbol);

    // return the mocked result
    return mock_type(void*);
}

// wrap the dlerror() function
char*
__wrap_dlerror(
    void
){
    // return the mocked result
    return mock_type(char*);
}


/****
 * Tests
 */

// test the constructor
static void
s_test_dynlib_new(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate to check a library file is not open - then try
    //         to open it
    const char* FILENAME = "liblibname.so";
    const void* HANDLE = g_fakeptr();
    expect_string_count(__wrap_dlopen, filename, FILENAME, 2);
    expect_value(__wrap_dlopen, flags, RTLD_NOW | RTLD_NOLOAD);
    expect_value(__wrap_dlopen, flags, RTLD_NOW);
    will_return(__wrap_dlopen, NULL);
    will_return(__wrap_dlopen, HANDLE);

    // Test - construct the dynlib_t object
    bool loaded;
    dynlib_t* self = dynlib_new("libname", &loaded);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - verify the filename matches
    assert_string_equal(self->filename, FILENAME);

    // Result 3 - the stored handle matches the return value from dlopen()
    assert_ptr_equal(self->handle, HANDLE);

    // Result 4 - the library was loaded
    assert_true(loaded);

    // Cleanup - free filename and the test object
    free(self->filename);
    free(self);
}

// test the constructor when the library is already open
static void
s_test_dynlib_new_alreadyopen(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate to check a library file is open
    const char* FILENAME = "liblibname.so";
    const void* HANDLE = g_fakeptr();
    expect_string(__wrap_dlopen, filename, FILENAME);
    expect_value(__wrap_dlopen, flags, RTLD_NOW | RTLD_NOLOAD);
    will_return(__wrap_dlopen, HANDLE);

    // Test - construct the object
    bool loaded;
    dynlib_t* self = dynlib_new("libname", &loaded);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - verify the filename matches
    assert_string_equal(self->filename, FILENAME);

    // Result 3 - the stored handle matches the return value from dlopen()
    assert_ptr_equal(self->handle, HANDLE);

    // Result 4 - the library was not loaded
    assert_false(loaded);

    // Cleanup - free the filename and the test object
    free(self->filename);
    free(self);
}

// test the constructor when the library can't be opened
static void
s_test_dynlib_new_notfound(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - simulate to check a library file is not open and try
    //         openning it - this should fail
    const char* FILENAME = "liblibname.so";
    expect_string_count(__wrap_dlopen, filename, FILENAME, 2);
    expect_value(__wrap_dlopen, flags, RTLD_NOW | RTLD_NOLOAD);
    expect_value(__wrap_dlopen, flags, RTLD_NOW);
    will_return_count(__wrap_dlopen, NULL, 2);

    // Setup 2 - the call to dlerror() will return an error message
    will_return(__wrap_dlerror, "error");

    // Test - construct the object
    bool loaded;
    dynlib_t* self = dynlib_new("libname", &loaded);

    // Result - the object isn't created
    assert_null(self);
}

// test the destructor
static void
s_test_dynlib_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - we expect a handle to the library that will be passed
    //           to dlclose() and return successfully
    void* HANDLE = g_fakeptr();
    expect_value(__wrap_dlclose, handle, HANDLE);
    will_return(__wrap_dlclose, 0);

    // Setup 2 - create a fake object to destroy
    dynlib_t* self = malloc(sizeof(dynlib_t));
    assert_non_null(self);
    memset(self, 0, sizeof *self);
    self->handle = HANDLE;

    // Test - destroy the object
    dynlib_destroy(&self);

    // Result - the pointer has been cleared
    assert_null(self);
}

// test the destructor when dlclose fails
static void
s_test_dynlib_destroy_closefail(
    void** state
){
    // unused parameters
    (void)state;

    // Setup 1 - the call to dlclose() will fail (in order to exercise the
    //         code which outputs the error message)
    void* HANDLE = g_fakeptr();
    expect_value(__wrap_dlclose, handle, HANDLE);
    will_return(__wrap_dlclose, -1);

    // Setup 2 - the call to dlerror() will return an error message
    will_return(__wrap_dlerror, "error");

    // Setup 3 - create a fake test object to destroy
    dynlib_t* self = malloc(sizeof(dynlib_t));
    assert(self);
    memset(self, 0, sizeof *self);
    self->handle = HANDLE;

    // Test - destroy the object
    dynlib_destroy(&self);

    // Result - the object pointer is cleared
    assert_null(self);
} 

// test the filename accessor
static void
s_test_dynlib_file(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create a fake object
    const char* FILENAME = "libsomething.so";
    dynlib_t self = { filename: strdup(FILENAME) };

    // Test - access the filename
    const char* filename = dynlib_file(&self);

    // Result - verify the filename matches
    assert_string_equal(filename, FILENAME);

    // Cleanup - free the filename
    free(self.filename);
}

// test the symbol lookup method
static void
s_test_dynlib_symbol(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - the call to dlsym() will return the address of the symbol
    const char* SYMBOL_NAME = "symbol_name";
    const void* ADDRESS = g_fakeptr();
    expect_any(__wrap_dlsym, handle);
    expect_string(__wrap_dlsym, symbol, SYMBOL_NAME);
    will_return(__wrap_dlsym, ADDRESS);

    // Test - find the symbol
    dynlib_t self;
    void* address = dynlib_symbol(&self, SYMBOL_NAME);

    // Result - the address is correct
    assert_ptr_equal(address, ADDRESS);
}

// self-test function
int
dynlib_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_dynlib_new),
        cmocka_unit_test(s_test_dynlib_new_alreadyopen),
        cmocka_unit_test(s_test_dynlib_new_notfound),
        cmocka_unit_test(s_test_dynlib_destroy),
        cmocka_unit_test(s_test_dynlib_destroy_closefail),
        cmocka_unit_test(s_test_dynlib_file),
        cmocka_unit_test(s_test_dynlib_symbol),
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
