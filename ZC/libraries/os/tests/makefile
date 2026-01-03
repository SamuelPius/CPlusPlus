
BASEDIR     := ../../..
SRCDIR      := src
TESTS       := dynlib logging process

WRAPFNS_dynlib  := dlclose dlerror dlopen dlsym

WRAPFNS_logging := setlogmask

WRAPFNS_process := \
abort execvp fork kill prctl waitpid

-include $(BASEDIR)/makefiles/common.mk

-include $(BASEDIR)/makefiles/unittests.mk

