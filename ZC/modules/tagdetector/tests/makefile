
BASEDIR     := ../../..
SRCDIR      := src
MODULE      := tagdetector
TESTS       := checker drivercfg
EXTLIBS     := czmq zmq
INCLIBS     := cs io os zmqextras

CFLAGS      += -DMODULE=$(MODULE) -include "$(MODULE).h"

WRAPFNS_drivercfg := \
sockaddr_destroy sockaddr_new


-include $(BASEDIR)/makefiles/common.mk

-include $(BASEDIR)/makefiles/unittests.mk

