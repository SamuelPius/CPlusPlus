/**
 * ticker.h     Ticker - generates ticks which can be combined with a
 *              timestamp in order to produce a unique ID.
 *
 *  Created on: 03-Jul-2017
 *      Author: procters
 */

#ifndef TICKER_H_
#define TICKER_H_

#include <time.h>


/****
  Data structures
 */

// the class
typedef struct _ticker ticker_t;


/****
  Interface
 */

// constructor
ticker_t*
ticker_new(
    void
);

// destructor
void
ticker_destroy(
    ticker_t** p_self
);

// get the next tick
int
ticker_tick(
    ticker_t* self,
    time_t timestamp
);

#endif // TICKER_H_
