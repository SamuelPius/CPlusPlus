/**
 * checker.c    Tag number CRC checker.
 *
 *  Created on: 28-Apr-2021
 *      Author: procters
 */

#include "checker.h"


/*
  Class: checker_t
    Implements a CRC-8 check which can be used to determine the validity
    of a 64-bit tag number.

    The class maintains a generator table used to compute the CRC, and
    an error table which is used to derive the position of the erroneous
    bit in the case of an invalid number.
*/
struct _checker {
    byte        crctable[256];      // the CRC table
    int         errtable[256];      // the error table, for correction
};


/*

  Group: Private Functions
  ________________________

 */

/*
  Function: s_crc
    Computes the CRC for a 64-bit value.

  Parameters:
    self - A pointer to the object.
    value - The 64-bit value.
*/
static byte
s_crc(
    checker_t* self,
    uint64_t value
){
    /*
      CRC computation algorithm based on http://www.sunshine2k.de/
      articles/coding/crc/understanding_crc.html#ch44
     */

    // iterate through the bytes
    byte crc = 0x00;
    for (byte* b = (byte*)&value; b < (byte*)(&value + 1); ++b) {
        byte data = *b ^ crc;
        crc = self->crctable[data];
    }

    // return the CRC
    return crc;
}


/*

  Group: Public Methods
  ________________________

 */

/*
  Constructor: checker_new
    Constructs a new instance of the <checker_t> class.

  Returns:
    A pointer to the newly created object.
*/
checker_t*
checker_new(
    void
){
    // allocate storage
    checker_t* self = zmalloc(sizeof(checker_t));
    assert(self);


    /*
      Build the CRC table - algorithm based on http://www.sunshine2k.de/
      articles/coding/crc/understanding_crc.html#ch44
     */

    // the generator is 0x19, but we are reversing, so reverse it
    const byte reversed_generator = 0x98;
    for (int i = 0; i < 256; ++i) {
        // iterate through the 8 bits
        byte value = i;
        for (int bit = 0; bit < 8; ++bit) {
            // update the value
            if (value & 0x1) {
                value >>= 1;
                value ^= reversed_generator;
            }
            else
                value >>= 1;
        }

        // store the value in the table
        self->crctable[i] = value;
    }


    /*
      Build the error correction table - algorithm based on https://
      www.drdobbs.com/an-algorithm-for-error-correcting-cyclic/184401662
     */

    // initialise all entries to "uncorrectable"
    for (int i = 0; i < 256; ++i)
        self->errtable[i] = -1;

    // iterate through the 64 bits
    for (int bit = 1; bit <= 64; ++bit) {
        // compute the CRC for the single-bit value
        uint64_t value = (uint64_t)0x1 << (64 - bit);
        byte crc = s_crc(self, value);

        // store the bit number in the error table, indexed by CRC
        self->errtable[crc] = bit;
    }


    // return the new object
    return self;
}

/*
  Destructor: checker_destroy
    Destroys a <checker_t> object and nullifies the pointer to the object.

  Parameters:
    p_self - A pointer to the object pointer.
*/
void
checker_destroy(
    checker_t** p_self
){
    checker_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

/*
  Method: checker_check
    Checks a tag number for validity by computing the CRC.

  Parameters:
    self - A pointer to the object.
    tag - The tag number.

  Returns:
    True if the computed CRC is zero.
*/
bool
checker_check(
    checker_t* self,
    tagid_t tag
){
    // convert tag number to big endian and return success if CRC is zero
    return !s_crc(self, htobe64(tag));
}

/*
  Method: checker_check_and_fix
    Checks a tag number for validity and attempts to correct the tag
    number if it is found to be invalid.

    An incorrect tag number is corrected by flipping the single bit
    indicated by the nonzero CRC result. If the original number had only
    a single bit error, this procedure recovers the correct number. In
    this case, the original tag number is overwritten with the corrected
    number.

  Parameters:
    self - A pointer to the object.
    tag - A pointer to the tag number.

  Returns:
    True if the final tag number, either original or corrected, is valid.
*/
bool
checker_check_and_fix(
    checker_t* self,
    tagid_t* tag
){
    // convert the tag number to big endian and compute the CRC
    byte crc = s_crc(self, htobe64(*tag));
    if (crc) {
        // the number is invalid - check for a correctable error
        int bit = self->errtable[crc];
        if (bit >= 0) {
            // the error is correctable - flip the relevant bit
            uint64_t corrected = htobe64(*tag) ^ ((uint64_t)0x1 << (64 - bit));

            // check the corrected byte (not sure if this is strictly
            // necessary, but let's be cautious)
            crc = s_crc(self, corrected);

            // if the corrected value is valid
            if (!crc) {
                // update the tag number
                *tag = be64toh(corrected);
            }
        }
    }

    // return success if the CRC is zero
    return !crc;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"

// constants
const tagid_t VALID_TAG = 0x0100DB0012345684;


/****
 * Tests
 */

// test the s_crc() function
static void
s_test_s_crc(
    void** state
){
    // unused parameter
    (void)state;

    // Test - compute the CRC for a known valid tag number
    checker_t* self = checker_new();
    byte crc = s_crc(self, htobe64(VALID_TAG));

    // Result - the value zero is returned
    assert_int_equal(crc, 0);

    // Cleanup - destroy the object
    checker_destroy(&self);
}

// test the constructor
static void
s_test_checker_new(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a checker_t object
    checker_t* self = checker_new();

    // Result - the object is created
    assert_non_null(self);

    // Cleanup - destroy the object
    checker_destroy(&self);
}

// test the destructor
static void
s_test_checker_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    checker_t* self = malloc(sizeof(checker_t));
    checker_destroy(&self);

    // Result - the object pointer is nullified
    assert_null(self);
}

// test the checker_check() method
static void
s_test_checker_check(
    void** state
){
    // unused parameter
    (void)state;

    // Test - check a known valid tag number
    checker_t* self = checker_new();
    bool rc = checker_check(self, VALID_TAG);

    // Result - the tag number is valid
    assert_true(rc);

    // Cleanup - destroy the object
    checker_destroy(&self);
}

// test the checker_check_and_fix() method
static void
s_test_checker_check_and_fix(
    void** state
){
    // unused parameter
    (void)state;

    // Test - check and fix a tag number with a single bit error
    tagid_t tag = VALID_TAG ^ (1UL << 13);
    checker_t* self = checker_new();
    bool rc = checker_check_and_fix(self, &tag);

    // Result 1 - the method returns true
    assert_true(rc);

    // Result 2 - the tag number has been corrected
    assert_int_equal(tag, VALID_TAG);

    // Cleanup - destroy the object
    checker_destroy(&self);
}

// self-test function
int
checker_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_s_crc),
        cmocka_unit_test(s_test_checker_new),
        cmocka_unit_test(s_test_checker_destroy),
        cmocka_unit_test(s_test_checker_check),
        cmocka_unit_test(s_test_checker_check_and_fix),
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
