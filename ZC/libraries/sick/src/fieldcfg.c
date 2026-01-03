/**
 * fieldcfg.c   Scanner field configuration.
 *
 *  Created on: 11-Feb-2018
 *      Author: procters
 */

#include "zcphase2.h"

#include "fieldcfg.h"


/****
  Implementation
 */

// constructor
fieldcfg_t*
fieldcfg_new(
    const config_setting_t* cfg
){
    // allocate space
    fieldcfg_t* self = zmalloc(sizeof(fieldcfg_t));
    assert(self);

    // for each scanner field
    char token[] = "fieldA";
    for (int i = 0; i < SCANNER_FIELDS; ++i) {
        // check for a field mapping definition
        int output;
        if (config_setting_lookup_int(cfg, token, &output)) {
            // ensure output number is valid
            if (output < 1 || output > SCANNER_OUTPUTS) {
                zsys_warning("%s: Invalid output number %d", token, output);
                fieldcfg_destroy(&self);
                return NULL;
            }

            // log the override
            zsys_info("%s: mapped to output %d", token, output);
        }
        else {
            // no field mapping definition - assign to default output
            output = i + 1;
        }

        // set the field mask
        self->mask[i] = 1 << (output - 1);

        // update field name in the config token
        ++token[5];
    }

    // return the new object
    return self;
}

// destructor
void
fieldcfg_destroy(
    fieldcfg_t** p_self
){
    fieldcfg_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Wrapper functions
 */

// wrap the config_setting_lookup_int() function
int
__wrap_config_setting_lookup_int(
    const config_setting_t* setting, 
    const char* name, 
    int* value
){
    // unchecked parameter
    (void)setting;
    (void)name;

    // receive the return code
    int rc = mock_type(int);
    
    if (rc == CONFIG_TRUE) {
        // if return code is true
        *value = mock_type(int);
    }

    // give back return code
    return rc;
}


/****
 * Tests
 */
 
// test the constructor
static void
s_test_fieldcfg_new(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate each checking of the field mapping definitions -
    //         for the first call configured value parameter is 4 and
    //         return CONFIG_TRUE...
    will_return(__wrap_config_setting_lookup_int, CONFIG_TRUE);
    will_return(__wrap_config_setting_lookup_int, 4);

    // ... return CONFIG_FALSE for subsequent calls
    will_return_count(__wrap_config_setting_lookup_int, CONFIG_FALSE,
          SCANNER_FIELDS - 1);

    // Test - create a valid fieldcfg_t object 
    fieldcfg_t* self = fieldcfg_new(g_fakeptr());

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - the components are assigned correctly
    assert_int_equal(self->mask[0], OUTPUT_4);
    assert_int_equal(self->mask[1], OUTPUT_2);
    assert_int_equal(self->mask[2], OUTPUT_3);

    // Cleanup - the pointer is nullified
    fieldcfg_destroy(&self);
}

// test constructor for an invalid field
static void
s_test_fieldcfg_new_invalidfield(
    void** state
){
    // unused parameters
    (void)state;

    // Setup - simulate the check of the field mapping definitions for
    //         an illegal config value - assign an out-of-range value to
    //         the parameter, and return CONFIG_TRUE
    will_return(__wrap_config_setting_lookup_int, CONFIG_TRUE);
    will_return(__wrap_config_setting_lookup_int, 10);

    // Test - try to create an object with invalid value in settings
    fieldcfg_t* self = fieldcfg_new(g_fakeptr());

    // Result - the object is not created
    assert_null(self);
}

// test destructor
static void
s_test_fieldcfg_destroy(
    void** state
){
    // unused parameters
    (void)state;
    
    // Setup - create a fieldcfg_t fake object
    fieldcfg_t* self = malloc(sizeof(fieldcfg_t));

    // Test - destroy the object
    fieldcfg_destroy(&self);

    // Result - the pointer is nullified
    assert_null(self);
}

// self-test function
int
fieldcfg_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_fieldcfg_new),
        cmocka_unit_test(s_test_fieldcfg_new_invalidfield),
        cmocka_unit_test(s_test_fieldcfg_destroy),
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME
