
BASEDIR     := ../../..
SRCDIR      := src
MODULE      := clustermgr
TESTS       := cluster
EXTLIBS     := czmq config zmq
INCLIBS     := os zmqextras

CFLAGS      += -DMODULE=$(MODULE) -include "$(MODULE).h"

WRAPFNS_cluster := \
clustermgr_interval clustermgr_send config_setting_get_string \
config_setting_get_string_elem config_setting_is_scalar \
config_setting_length config_setting_lookup config_setting_lookup_int \
config_setting_lookup_string zloop_timer zloop_timer_end zmsg_addstr \
zsys_info zsys_warning

-include $(BASEDIR)/makefiles/common.mk

-include $(BASEDIR)/makefiles/unittests.mk

