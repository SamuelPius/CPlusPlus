/**
 * zset.c       Repurpose zhashx_t as an integer-valued set container.
 *
 *  Created on: 26-May-2022
 *      Author: procters
 */

#include <czmq.h>

#include "zset.h"


/****
  Data structures
 */

// the class definition
struct _zset {
    zhashx_t*   items;          // the set of items
    bool        containsZero;   // a flag which indicates whether the
                                //   value zero is contained within the
                                //   set. We can't store zero directly
                                //   in items, as zhashx_insert() does
                                //   not permit the use of zero as a key.
};


/****
  Helpers
 */

// subtraction comparator for integer keys
static int
s_subtract_comparator(
    const void* item1,
    const void* item2
){
    return (intptr_t)item1 - (intptr_t)item2;
}

// identity hasher for integer keys
static size_t
s_identity_hasher(
    const void* key
){
    return (size_t)key;
}


/****
  Implementation
 */

// constructor
zset_t*
zset_new(
    void
){
    // allocate space
    zset_t* self = zmalloc(sizeof(zset_t));
    assert(self);

    // create the container for items
    self->items = zhashx_new();
    assert(self->items);

    // set the key management parameters
    zhashx_set_key_destructor(self->items, NULL);
    zhashx_set_key_duplicator(self->items, NULL);
    zhashx_set_key_comparator(self->items, s_subtract_comparator);
    zhashx_set_key_hasher(self->items, s_identity_hasher);

    // return the new object
    return self;
}

// destructor
void
zset_destroy(
    zset_t** p_self
){
    zset_t* self = *p_self;
    if (self) {
        // destroy the items
        zhashx_destroy(&self->items);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// get the size of the set
size_t
zset_size(
    zset_t* self
){
    return zhashx_size(self->items) + (self->containsZero? 1: 0);
}

// add a value to the set
int
zset_add(
    zset_t* self,
    unsigned long value
){
    // if the value is nonzero, add it to items as a hash key
    if (value)
        return zhashx_insert(self->items, (void*)value, (void*)true);

    // the value is zero - if the set already contains zero, fail
    if (self->containsZero)
        return -1;

    // we are adding the value zero - set the flag and return successfully
    self->containsZero = true;
    return 0;
}

// check if the set contains a specified value
bool
zset_contains(
    zset_t* self,
    unsigned long value
){
    // if the value is nonzero, check if it is contained within items
    if (value)
        return zhashx_lookup(self->items, (void*)value);

    // the value is zero - return the contains zero flag
    return self->containsZero;
}

// pack the set data into a frame
zframe_t*
zset_pack(
    zset_t* self
){
    // create a frame to contain the data - frame format is
    //   . number of items (64-bit long unsigned int)
    //   . items (64-bit long unsigned int per item)
    size_t size = (zset_size(self) + 1) * sizeof(uint64_t);
    zframe_t* frame = zframe_new(NULL, size);
    assert(frame);

    // store the number of items
    uint64_t* p = (void*)zframe_data(frame);
    *p++ = zset_size(self);

    // if the set contains the value zero, store it
    if (self->containsZero)
        *p++ = 0;

    // store the rest of the items
    void* iter = zhashx_first(self->items);
    while (iter) {
        // add the item to the frame
        *p++ = (intptr_t)zhashx_cursor(self->items);

        // move to the next item
        iter = zhashx_next(self->items);
    }

    // return the frame
    return frame;
}

// unpack set data from a frame
zset_t*
zset_unpack(
    zframe_t* frame
){
    // make sure the frame is large enough to contain the size field
    size_t size;
    if (!frame || (size = zframe_size(frame)) < sizeof(uint64_t))
        return NULL;

    // make sure the frame is large enough to contain all the data
    uint64_t* p = (void*)zframe_data(frame);
    uint64_t nitems = *p++;
    if (size < (nitems + 1) * sizeof(uint64_t))
        return NULL;

    // create the set
    zset_t* self = zset_new();
    assert(self);

    // iterate through the items, adding them to the set
    while (nitems-- > 0)
        zset_add(self, *p++);

    // return the set
    return self;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// test the zset_new() method
static void
s_test_zset_new(
    void** state
){
    // unused parameters
    (void)state;

    // Test - create the test object
    zset_t* self = zset_new();

    // Result - the object is created
    assert_non_null(self);

    // Cleanup - destroy the object
    zset_destroy(&self);
}

// test the zset_destroy() method
static void
s_test_zset_destroy(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object
    zset_t* self = zset_new();

    // Test - destroy the test object
    zset_destroy(&self);

    // Result - the object pointer is nullified
    assert_null(self);
}

// test the zset_add() method for a nonzero value
static void
s_test_zset_add(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object
    zset_t* self = zset_new();

    // Test - add a value to the test object
    const int VALUE = 1;
    int rc = zset_add(self, VALUE);

    // Result 1 - the return code indicates success
    assert_int_equal(rc, 0);

    // Result 2 - items contains exactly one value
    assert_int_equal(zhashx_size(self->items), 1);

    // Result 3 - the contains zero flag is not set
    assert_false(self->containsZero);

    // Result 4 - the set contains the value
    assert_true(zset_contains(self, VALUE));

    // Result 5 - the set does not contain the value zero
    assert_false(zset_contains(self, 0));

    // Cleanup - destroy the test object
    zset_destroy(&self);
}

// test the zset_add() method for the value zero
static void
s_test_zset_add_zero(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object
    zset_t* self = zset_new();

    // Test - add the value zero to the test object
    int rc = zset_add(self, 0);

    // Result 1 - the return code indicates success
    assert_int_equal(rc, 0);

    // Result 2 - the contains zero flag is set
    assert_true(self->containsZero);

    // Result 3 - items remains empty
    assert_int_equal(zhashx_size(self->items), 0);

    // Result 4 - the set contains the value zero
    assert_true(zset_contains(self, 0));

    // Cleanup - destroy the test object
    zset_destroy(&self);
}

// test the zset_add() method for the value zero when it is already present
static void
s_test_zset_add_zero_alreadypresent(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object containing the value zero
    zset_t* self = zset_new();
    zset_add(self, 0);

    // Test - re-add the value zero to the test object
    int rc = zset_add(self, 0);

    // Result - the return code indicates failure to add the value
    assert_int_equal(rc, -1);

    // Cleanup - destroy the test object
    zset_destroy(&self);
}

// test the zset_pack() method
static void
s_test_zset_pack(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create the test object containing zero and another value
    const int VALUE = 1;
    zset_t* self = zset_new();
    zset_add(self, 0);
    zset_add(self, VALUE);

    // Test - pack the object into a frame
    zframe_t* frame = zset_pack(self);

    // Result 1 - the frame is created
    assert_non_null(frame);

    // Result 2 - the frame consists of three 64-bit numbers
    assert_int_equal(zframe_size(frame), 3 * sizeof(uint64_t));

    // Result 3 - the first number is the number of items, i.e. two
    uint64_t* p = (void*)zframe_data(frame);
    assert_int_equal(*p++, 2);

    // Result 4 - the second number is the value zero (always comes first)
    assert_int_equal(*p++, 0);

    // Result 5 - the second number is the other value
    assert_int_equal(*p++, VALUE);

    // Cleanup - destroy the frame and the test object
    zframe_destroy(&frame);
    zset_destroy(&self);
}

// test the zset_unpack() method
static void
s_test_zset_unpack(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - build a frame containing a value
    const size_t NITEMS = 1;
    const int VALUE = 1;
    uint64_t data[] = { NITEMS, VALUE };
    zframe_t* frame = zframe_new(data, sizeof data);

    // Test - unpack the set from the frame
    zset_t* self = zset_unpack(frame);

    // Result 1 - the set is created
    assert_non_null(self);

    // Result 2 - the set contains the correct number of items
    assert_int_equal(zset_size(self), NITEMS);

    // Result 3 - the set contains the specified value
    assert_true(zset_contains(self, VALUE));

    // Cleanup - destroy the frame and the test object
    zframe_destroy(&frame);
    zset_destroy(&self);
}

// test the zset_unpack() method when no frame is specified
static void
s_test_zset_unpack_null(
    void** state
){
    // unused parameters
    (void)state;

    // Test - try to unpack when no frame is specified
    zset_t* self = zset_unpack(NULL);

    // Result - no set is created
    assert_null(self);
}

// test the zset_unpack() method when the specified frame is too small
static void
s_test_zset_unpack_toosmall(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - create a too-small frame
    const uint64_t data[] = { 1, 0 };
    zframe_t* frame = zframe_new(data, 2 * sizeof(uint64_t) - 1);

    // Test - try to unpack from the frame
    zset_t* self = zset_unpack(frame);

    // Result - no set is created
    assert_null(self);

    // Cleanup - destroy the frame
    zframe_destroy(&frame);
}

// self-test function
int
zset_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_zset_new),
        cmocka_unit_test(s_test_zset_destroy),
        cmocka_unit_test(s_test_zset_add),
        cmocka_unit_test(s_test_zset_add_zero),
        cmocka_unit_test(s_test_zset_add_zero_alreadypresent),
        cmocka_unit_test(s_test_zset_pack),
        cmocka_unit_test(s_test_zset_unpack),
        cmocka_unit_test(s_test_zset_unpack_null),
        cmocka_unit_test(s_test_zset_unpack_toosmall),
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
