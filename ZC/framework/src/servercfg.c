/**
 * servercfg.c  Server configuration.
 *
 *  Created on: 04-Jan-2017
 *      Author: procters
 */

#include "zcphase2.h"

#include "appid.h"
#include "servercfg.h"


/****
  Constants
 */

#define KEY_VALUE_SEPARATOR     '='

#define CFG_CFGFILE             "cfgfile"
#define CFG_PORT                "port"
#define CFG_TIMEOUT             "timeout"
#define CFG_REMOTE_REPO         "remoterepo"

#define ENV_REMOTE_REPO         "REMOTE_REPO"

#define DEFAULT_CFGFILE         "cfg"   // default config filename
#define DEFAULT_PORT            9000    // default server port
#define DEFAULT_TIMEOUT         5000    // default inter-app timeout

#define KEEPALIVE_INTVL         10      // keepalive probe interval, sec
#define KEEPALIVE_CNT           3       // max unacked probes


/****
  Data structures
 */

// the class definition
struct _servercfg {
    appid_t*        id;                 // the application ID
    char*           path;               // the path to the config file
    int             timeout;            // the inter-app timeout
    char*           remoteRepo;         // the remote repository URL
    char*           endpoints;          // the server endpoints
    char*           stateEndpoints;     // the state endpoints
    char*           parent;             // the parent endpoint
};


/****
  Implementation
 */

// constructor
servercfg_t*
servercfg_new(
    char* argv[]
){
    // allocate space
    servercfg_t* self = zmalloc(sizeof(servercfg_t));
    assert(self);

    // create the application ID
    self->id = appid_new(argv[1]);

    // set the default inter-application timeout
    self->timeout = DEFAULT_TIMEOUT;

    // get the remote repo URL from the environment, if specified
    const char* remote_repo = getenv(ENV_REMOTE_REPO);
    if (remote_repo)
        self->remoteRepo = strdup(remote_repo);

    // process the rest of the arguments
    int port = 0;
    char** arg = &argv[2];
    bool headless = false;
    while (*arg) {
        // check for headless
        if (streq(*arg, "headless")) {
            // set the headless flag and move to the next argument
            headless = true;
        }
        else {
            // copy the argument and find the key/value separator
            char* key = strdup(*arg);
            char* sep = strchr(key, KEY_VALUE_SEPARATOR);
            if (sep) {
                // separate key and value
                *sep = '\0';

                // check for config file name
                if (streq(key, CFG_CFGFILE)) {
                    // create the path
                    self->path = zsys_sprintf("%s/%s",
                          appid_identity(self->id), sep + 1);
                }
                // else check for port number
                else if (streq(key, CFG_PORT)) {
                    // make sure we have an integer
                    port = atoi(sep + 1);
                    if (port <= 0) {
                        zsys_warning("Invalid port number %s", sep + 1);
                        servercfg_destroy(&self);
                        return NULL;
                    }
                }
                // else check for timeout
                else if (streq(key, CFG_TIMEOUT)) {
                    // make sure we have an integer
                    self->timeout = atoi(sep + 1);
                    if (self->timeout <= 0) {
                        zsys_warning("Invalid timeout %s", sep + 1);
                        servercfg_destroy(&self);
                        return NULL;
                    }
                }
                // else check for remote repository URL
                else if (streq(key, CFG_REMOTE_REPO)) {
                    // update the remote repo URL
                    free(self->remoteRepo);
                    self->remoteRepo = strdup(sep + 1);
                }
                else {
                    zsys_warning("Unrecognised parameter: %s", key);
                }
            }
            else {
                zsys_warning("Bad argument: %s", key);
            }

            // free the copy
            free(key);
        }

        // move to the next argument
        ++arg;
    }

    // if a config file name was not specified
    if (!self->path) {
        // create the path
        self->path = zsys_sprintf("%s/%s", appid_identity(self->id),
              DEFAULT_CFGFILE);
    }

    // create the IPC endpoint
    char* ipc = zsys_sprintf("ipc://@/%s", appid_identity(self->id));
    if (appid_site(self->id)) {
        // if not headless, set the parent endpoint
        if (!headless)
            self->parent = zsys_sprintf("%s/parent", ipc);
    }
    else if (!port) {
        // non-site-specific but no port, so use the default port
        port = DEFAULT_PORT;
    }

    // store the server endpoints
    if (port) {
        // we have a TCP port, so set IPC and TCP endpoints
        self->endpoints = zsys_sprintf("%s,tcp://*:%d", ipc, port);
        self->stateEndpoints = zsys_sprintf("%s/state,tcp://*:%d",
              ipc, port + 1);
    }
    else {
        // no TCP port, so use IPC endpoints only
        self->endpoints = zsys_sprintf("%s", ipc);
        self->stateEndpoints = zsys_sprintf("%s/state", ipc);
    }
 
    // free the IPC endpoint
    zstr_free(&ipc);

    // return the new object
    return self;
}

// destructor
void
servercfg_destroy(
    servercfg_t** p_self
){
    servercfg_t* self = *p_self;
    if (self) {
        // free the server, state, and parent endpoints
        zstr_free(&self->endpoints);
        zstr_free(&self->stateEndpoints);
        zstr_free(&self->parent);

        // free the config file path
        zstr_free(&self->path);

        // free the remote repository URL
        zstr_free(&self->remoteRepo);

        // destroy the application ID
        appid_destroy(&self->id);

        // free the storage
        free(self);
        *p_self = NULL;
    }
}

// access the config file path
const char*
servercfg_path(
    servercfg_t* self
){
    return self->path;
}

// access the identity
const char*
servercfg_identity(
    servercfg_t* self
){
    return appid_identity(self->id);
}

// access the site ID
const char*
servercfg_site(
    servercfg_t* self
){
    return appid_site(self->id);
}

// access the inter-application timeout
int
servercfg_timeout(
    servercfg_t* self
){
    return self->timeout;
}

// access the remote repository URL
const char*
servercfg_remote_repo(
    servercfg_t* self
){
    return self->remoteRepo;
}

// access the server endpoints
const char*
servercfg_endpoints(
    servercfg_t* self
){
    return self->endpoints;
}

// access the state endpoints
const char*
servercfg_state_endpoints(
    servercfg_t* self
){
    return self->stateEndpoints;
}

// access the parent endpoint
const char*
servercfg_parent(
    servercfg_t* self
){
    return self->parent;
}

// access the socket keepalive interval
int
servercfg_keepalive_intvl(
    servercfg_t* self
){
    // unused parameters
    (void)self;

    // return the keepalive interval
    return KEEPALIVE_INTVL;
}

// access the socket keepalive count
int
servercfg_keepalive_cnt(
    servercfg_t* self
){
    // unused parameters
    (void)self;

    // return the keepalive cnt
    return KEEPALIVE_CNT;
}
