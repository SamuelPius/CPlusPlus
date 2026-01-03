/**
 * imgcfg.c     Image archive configuration.
 *
 *  Created on: 12-Jan-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "imgcfg.h"


/****
  Constants
 */

#define CFG_ROOT                "root"
#define CFG_EXT                 "ext"

#define DEFAULT_ROOT            "/data/archive"
#define DEFAULT_EXT             "jpg"


/****
  Data structures
 */

// the class definition
struct _imgcfg {
    const char*     root;               // image archive root directory
    const char*     ext;                // image filename extension
};


/****
  Implementation
 */

// constructor
imgcfg_t*
imgcfg_new(
    const config_setting_t* cfg
){
    // allocate storage
    imgcfg_t* self = zmalloc(sizeof(imgcfg_t));
    assert(self);

    // set the image archive root directory
    if (!config_setting_lookup_string(cfg, CFG_ROOT, &self->root))
        self->root = DEFAULT_ROOT;

    // set the image filename extension
    if (!config_setting_lookup_string(cfg, CFG_EXT, &self->ext))
        self->ext = DEFAULT_EXT;

    // return the new object
    return self;
}

// destructor
void
imgcfg_destroy(
    imgcfg_t** p_self
){
    imgcfg_t* self = *p_self;
    if (self) {
        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the image archive root directory
const char*
imgcfg_root(
    imgcfg_t* self
){
    return self->root;
}

// access the image extension
const char*
imgcfg_ext(
    imgcfg_t* self
){
    return self->ext;
}


//  --------------------------------------------------------------------------
//    Self-test
//  -------------

#ifdef TESTNAME

#include "unittest.h"


/****
 * Wrapper functions
 */

// wrap the config_setting_lookup_string() function
int
__wrap_config_setting_lookup_string(
    const config_setting_t* setting,
    const char* name,
    const char** value
){
    // unchecked parameters
    (void)setting;
    (void)name;

    // access the mocked value - if none, just return not found
    const char* found = mock_type(const char*);
    if (!found)
        return CONFIG_FALSE;

    // store the found value
    *value = found;

    // give back return code
    return CONFIG_TRUE;
}


/****
 * Tests
 */

// test constructor
static void
s_test_imgcfg_new(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a imgcft_t object
    const char* ROOT = "ROOTDIR";
    const char* EXT = "EXT";
    will_return(__wrap_config_setting_lookup_string, ROOT);
    will_return(__wrap_config_setting_lookup_string, EXT);
    imgcfg_t* self = imgcfg_new(NULL);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_string_equal(self->root, ROOT);
    assert_string_equal(self->ext, EXT);

    // Cleanup - destroy the object
    imgcfg_destroy(&self);
}

// test constructor for default configuration
static void
s_test_imgcfg_new_default(
    void** state
){
    // unused parameter
    (void)state;

    // Test - create a imgcfg_t object - with no preset configuration
    will_return(__wrap_config_setting_lookup_string, NULL);
    will_return(__wrap_config_setting_lookup_string, NULL);
    imgcfg_t* self = imgcfg_new(NULL);

    // Result 1 - the object is created
    assert_non_null(self);

    // Result 2 - components are assigned
    assert_string_equal(self->root, DEFAULT_ROOT);
    assert_string_equal(self->ext, DEFAULT_EXT);

    // Cleanup - destroy the object
    imgcfg_destroy(&self);
}

// test destructor
static void
s_test_imgcfg_destroy(
    void** state
){
    // unused parameter
    (void)state;

    // Test - destroy the test object
    imgcfg_t* self = malloc(sizeof(imgcfg_t));
    imgcfg_destroy(&self);

    // Result - object pointer is nullified
    assert_null(self);
}

// test imgcfg_root() method
static void
s_test_imgcfg_root(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the image archive root directory
    const char* ROOT = "ROOTDIR";
    imgcfg_t self = { root: ROOT };
    assert_string_equal(imgcfg_root(&self), ROOT);
}

// test imgcfg_ext() method
static void
s_test_imgcfg_ext(
    void** state
){
    // unused parameter
    (void)state;

    // Test - access the image extension
    const char* EXT = "EXT";
    imgcfg_t self = { ext: EXT };
    assert_string_equal(imgcfg_ext(&self), EXT);
}

// self-test function
int
imgcfg_test(
    void
){
    // define the tests
    const struct CMUnitTest tests[] = {
        cmocka_unit_test(s_test_imgcfg_new),
        cmocka_unit_test(s_test_imgcfg_new_default),
        cmocka_unit_test(s_test_imgcfg_destroy),
        cmocka_unit_test(s_test_imgcfg_root),
        cmocka_unit_test(s_test_imgcfg_ext),
    };

    // run the tests
    return RUN_UNIT_TESTS(tests);
}

#endif // TESTNAME