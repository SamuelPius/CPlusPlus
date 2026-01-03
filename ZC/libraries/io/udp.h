/**
 * udp.h        UDP socket.
 *
 *  Created on: 27-Mar-2017
 *      Author: procters
 */

#ifndef UDP_H_
#define UDP_H_


/****
  Data structures
 */

// the class
typedef int udp_t;


/****
  Interface
 */

// constructor
udp_t*
udp_new(
    int port
);

// destructor
void
udp_destroy(
    udp_t** p_self
);

#endif // UDP_H_
