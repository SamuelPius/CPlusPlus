/**
 * img.c        An image.
 *
 *  Created on: 23-Jul-2017
 *      Author: procters
 */

#include <czmq.h>

#include "img.h"


/****
  Implementation
 */

// constructor
img_t*
img_new(
    const char* filename
){
    // read the image data
    zchunk_t* data = zchunk_slurp(filename, 0);
    if (!data || !zchunk_size(data))
        return NULL;

    // pack the data into a frame
    img_t* self = zchunk_pack(data);
    zchunk_destroy(&data);

    // return the new object
    return self;
}

// destructor
void
img_destroy(
    img_t** p_self
){
    // destroy the frame
    zframe_destroy(p_self);
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Wrapper functions
 */

// wrap the zchunk_slurp() function
zchunk_t*
__wrap_zchunk_slurp(
    const char* filename,
    size_t maxsize
){
    // unchecked parameters
    (void)maxsize;
    (void)filename;

    // return mock result
    return mock_type(zchunk_t*);
}

// wrap the zchunk_size() function
size_t
__wrap_zchunk_size(
    zchunk_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(size_t);
}

// wrap the zchunk_pack() function
zframe_t*
__wrap_zchunk_pack(
    zchunk_t* self
){
    // unchecked parameters
    (void)self;

    // return mock result
    return mock_type(zframe_t*);
}

// wrap the zchunk_destroy() function
void
__wrap_zchunk_destroy(
    zchunk_t** self_p
){
    // check that we received the expected parameter
    check_expected(*self_p);

    // nullify the pointer
    *self_p = NULL;
}

// wrap the zframe_destroy() function
void
__wrap_zframe_destroy(
    zframe_t** self_p
){
    // check that we received the expected parameter
    check_expected(*self_p);

    // nullify the pointer
    *self_p = NULL;
}


/****
 * Tests
 */

// test constructor
static void
s_test_img_new(
    void** state
){
    // unused parameter
    (void)state;

    // Setup - read and store the image into frame
    zframe_t* FRAME = g_fakeptr();
    zchunk_t* DATA = g_fakeptr();
    will_return(__wrap_zchunk_slurp, DATA);
    will_return(__wrap_zchunk_size, 1);
    will_return(__wrap_zchunk_pack, FRAME);

    // Test - create a img_t object
    expect_value(__wrap_zchunk_destroy, *self_p, DATA);
    img_t* self = img_new(NULL);

    // Result - image frame is created
    assert_ptr_equal(self, FRAME);

    // Cleanup - destroy the object
    expect_value(__wrap_zframe_destroy, *self_p, self);
    img_destroy(&self);
}

// test constructor for no image data
static void
s_test_img_new_empty(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a img_t object - with no data
    will_return(__wrap_zchunk_slurp, NULL);
    img_t* self = img_new(NULL);

    // Result - no frame created
    assert_null(self);
}

// test destructor
static void
s_test_img_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    img_t* self = g_fakeptr();
    expect_value(__wrap_zframe_destroy, *self_p, self);
    img_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}


// self-test function
int
img_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_img_new),
        cmocka_unit_test(s_test_img_new_empty),
        cmocka_unit_test(s_test_img_destroy)
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME