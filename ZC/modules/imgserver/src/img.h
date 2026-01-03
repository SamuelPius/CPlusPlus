/**
 * img.h        An image.
 *
 *  Created on: 23-Jul-2017
 *      Author: procters
 */

#ifndef IMG_H_
#define IMG_H_


/****
  Data structures
 */

// the class
typedef zframe_t img_t;


/****
  Interface
 */

// constructor
img_t*
img_new(
    const char* filename
);

// destructor
void
img_destroy(
    img_t** p_self
);

#endif // IMG_H_
