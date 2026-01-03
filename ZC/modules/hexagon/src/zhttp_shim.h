/**
 * zhttp_shim.h         Shim local implementations of zhttp_ classes.
 *
 *  Created on: 01-Jun-2023
 *      Author: procters
 */

#ifndef ZHTTP_SHIM_H_
#define ZHTTP_SHIM_H_

#define CZMQ_BUILD_DRAFT_API
#define HAVE_LIBCURL


// forward declarations
typedef struct _zhttp_client_t zhttp_client_t;
#define ZHTTP_CLIENT_T_DEFINED
typedef struct _zhttp_request_t zhttp_request_t;
#define ZHTTP_REQUEST_T_DEFINED
typedef struct _zhttp_response_t zhttp_response_t;
#define ZHTTP_RESPONSE_T_DEFINED

// include zhttp_* class definitions
#include "zhttp_client.h"
#include "zhttp_request.h"
#include "zhttp_response.h"

// type for CURL init function
typedef void (zhttp_curl_init_fn)(CURL* curl, void* arg);

// set init function for request
CZMQ_EXPORT void
    zhttp_request_set_init (zhttp_request_t *self,
          zhttp_curl_init_fn init, void* initarg);


#endif // ZHTTP_SHIM_H_
