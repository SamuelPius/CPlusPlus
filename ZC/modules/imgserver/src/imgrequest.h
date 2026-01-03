/**
 * imgrequest.h         Image request message.
 *
 *  Created on: 12-Jan-2017
 *      Author: procters
 */

#ifndef IMGREQUEST_H_
#define IMGREQUEST_H_

#include "zcphase2.h"

#include "img.h"


/****
  Constants
 */

#define SOM             '['     // start-of-message character
#define EOM             ']'     // end-of-message character


/****
  Data structures
 */

// the class
typedef struct _imgrequest imgrequest_t;


/****
  Interface
 */

// constructor
imgrequest_t*
imgrequest_new(
    const char* request,
    zsock_t* src,
    zframe_t* identity,
    const char* ext
);

// destructor
void
imgrequest_destroy(
    imgrequest_t** p_self
);

// access the image path
const char*
imgrequest_path(
    imgrequest_t* self
);

// get the timer ID
int
imgrequest_timer(
    imgrequest_t* self
);

// set the timer ID
void
imgrequest_set_timer(
    imgrequest_t* self,
    int timer
);

// respond to the request
int
imgrequest_respond(
    imgrequest_t* self,
    img_t* img
);

#endif // IMGREQUEST_H_
