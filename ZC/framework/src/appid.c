/**
 * appid.c      Application ID.
 *
 *  Created on: 21-Feb-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "appid.h"


/****
  Constants
 */

#define DIR_SEPARATOR               '/'


/****
  Data structures
 */

// the class definition
struct _appid {
    char*           identity;       // the application identity
    char*           site;           // the site ID
};


/****
  Implementation
 */

// constructor
appid_t*
appid_new(
    const char* identity
){
    // allocate space
    appid_t* self = zmalloc(sizeof(appid_t));
    assert(self);

    // store the application identity
    self->identity = strdup(identity);

    // find the site, if any
    char* sep = strrchr(self->identity, DIR_SEPARATOR);
    if (sep) {
        // make sure this isn't just a trailing separator
        if (*(sep + 1)) {
            // store the site
            self->site = strdup(self->identity);
            self->site[sep - self->identity] = '\0';
        }
        else {
            // trailing separator - trash it
            *sep = '\0';
        }
    }

    // return the new object
    return self;
}

// destructor
void
appid_destroy(
    appid_t** p_self
){
    appid_t* self = *p_self;
    if (self) {
        // free the identity
        zstr_free(&self->identity);

        // free the site ID
        zstr_free(&self->site);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the identity
const char*
appid_identity(
    appid_t* self
){
    return self->identity;
}

// access the site ID
const char*
appid_site(
    appid_t* self
){
    return self->site;
}
