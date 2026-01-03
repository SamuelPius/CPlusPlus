/**
 * servercfg.h  Server configuration.
 *
 *  Created on: 04-Jan-2017
 *      Author: procters
 */

#ifndef SERVERCFG_H_
#define SERVERCFG_H_


/****
  Data structures
 */

// the class
typedef struct _servercfg servercfg_t;


/****
  Interface
 */

// constructor
servercfg_t*
servercfg_new(
    char* argv[]
);

// destructor
void
servercfg_destroy(
    servercfg_t** p_self
);

// access the config file path
const char*
servercfg_path(
    servercfg_t* self
);

// access the identity
const char*
servercfg_identity(
    servercfg_t* self
);

// access the site ID
const char*
servercfg_site(
    servercfg_t* self
);

// access the inter-application timeout
int
servercfg_timeout(
    servercfg_t* self
);

// access the remote repository URL
const char*
servercfg_remote_repo(
    servercfg_t* self
);

// access the server endpoints
const char*
servercfg_endpoints(
    servercfg_t* self
);

// access the state endpoints
const char*
servercfg_state_endpoints(
    servercfg_t* self
);

// access the parent endpoint
const char*
servercfg_parent(
    servercfg_t* self
);

// access the socket keepalive interval
int
servercfg_keepalive_intvl(
    servercfg_t* self
);

// access the socket keepalive count
int
servercfg_keepalive_cnt(
    servercfg_t* self
);

#endif // SERVERCFG_H_
