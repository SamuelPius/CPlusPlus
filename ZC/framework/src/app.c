/**
 * app.c        An application.
 *
 *  Created on: 22-Sep-2016
 *      Author: procters
 */

#include "zcphase2.h"

#include "app.h"
#include "server.h"
#include "servercfg.h"


/****
  Data structures
 */

// the class definition
struct _app {
    servercfg_t*        cfg;            // the server configuration
    server_t*           server;         // the server
};


/****
  Implementation
 */

// constructor
app_t*
app_new(
    char* argv[]
){
    // open the system log
    openlog(NULL, LOG_PID, LOG_USER);

    // log the version and build timestamp
    syslog(LOG_NOTICE, "Version " GIT_VERSION ", built at " __TIME__
          " on " __DATE__);

    // make sure a configuration file was specified
    if (!argv[1]) {
        syslog(LOG_WARNING, "No config file specified");
        return NULL;
    }

    // allocate space for the structure
    app_t* self = zmalloc(sizeof(app_t));
    if (!self) {
        syslog(LOG_ERR, "Initialisation failed: %m");
        return NULL;
    }

    // initialise CURL
    int rc = curl_global_init(CURL_GLOBAL_DEFAULT);
    if (rc) {
        syslog(LOG_ERR, "CURL initialisation failed with code %d", rc);
        app_destroy(&self);
        return NULL;
    }

    // initialise the CZMQ subsystem
    zsys_init();

    // create the server configuration
    self->cfg = servercfg_new(argv);
    if (!self->cfg) {
        app_destroy(&self);
        return NULL;
    }

    // open the system logger with the identity name
    zsys_set_logident(servercfg_identity(self->cfg));
    zsys_set_logstream(NULL);
    zsys_set_logsystem(true);

    // create the server
    self->server = server_new(self->cfg);
    if (!self->server) {
        app_destroy(&self);
        return NULL;
    }

    // return the new object
    return self;
}

// destructor
void
app_destroy(
    app_t** p_self
){
    app_t* self = *p_self;
    if (self) {
        // destroy the server
        server_destroy(&self->server);

        // destroy the configuration
        servercfg_destroy(&self->cfg);

        // free the storage
        free(self);
        *p_self = NULL;
    }

    // shutdown the CZMQ subsystem
    zsys_shutdown();

    // cleanup CURL
    curl_global_cleanup();

    // log termination
    syslog(LOG_NOTICE, "Terminated");
    closelog();

    // close the streams
    fclose(stdin);
    fclose(stdout);
    fclose(stderr);
}

// run the application
void
app_run(
    app_t* self
){
    // run the server
    server_run(self->server);
}


/****
  Entry function
 */

// main function
int
main(
    int argc,
    char* argv[]
){
    // unused parameters
    (void)argc;

    // set stdout and stderr to line buffered
    setvbuf(stdout, NULL, _IOLBF, 0);
    setvbuf(stderr, NULL, _IOLBF, 0);

    // ignore broken pipe signals
    struct sigaction ignore;
    memset(&ignore, 0, sizeof ignore);
    ignore.sa_handler = SIG_IGN;
    sigaction(SIGPIPE, &ignore, NULL);

    // create the application
    app_t* app = app_new(argv);
    if (!app)
        return -1;

    // run the application
    app_run(app);

    // destroy the application
    app_destroy(&app);

    // return
    return 0;
}
