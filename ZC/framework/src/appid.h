/**
 * appid.h      Application ID.
 *
 *  Created on: 21-Feb-2017
 *      Author: procters
 */

#ifndef APPID_H_
#define APPID_H_


/****
  Data structures
 */

// the class
typedef struct _appid appid_t;


/****
  Interface
 */

// constructor
appid_t*
appid_new(
    const char* identity
);

// destructor
void
appid_destroy(
    appid_t** p_self
);

// access the identity
const char*
appid_identity(
    appid_t* self
);

// access the site ID
const char*
appid_site(
    appid_t* self
);

#endif // APPID_H_
