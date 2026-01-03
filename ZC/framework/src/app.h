/**
 * app.h        An application composed of modules.
 *
 *  Created on: 22-Sep-2016
 *      Author: procters
 */

#ifndef APP_H_
#define APP_H_

// the class
typedef struct _app app_t;

// constructor
app_t*
app_new(
    char* argv[]
);

// destructor
void
app_destroy(
    app_t** p_self
);

// run the application
void
app_run(
    app_t* self
);

#endif // APP_H_
