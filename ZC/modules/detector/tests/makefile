
BASEDIR     := ../../..
SRCDIR      := src
MODULE      := detector
TESTS       := check lane params scanner
EXTLIBS     := czmq config zmq
INCLIBS     := os zmqextras

CFLAGS      += -DMODULE=$(MODULE) -include "$(MODULE).h"

WRAPFNS_check := \
params_max_scanner_failures params_scanner_fail_time scanner_id \
scanner_name scanner_set_check zloop_timer zloop_timer_end zsys_info

WRAPFNS_lane := \
params_ls_locks_fast params_pre_sov_in_trip params_rs_locks_slow \
params_timed_presence zloop_timer zloop_timer_end zsock_send zstr_sendf \
zstr_sendfm zstr_sendm zsys_info

WRAPFNS_params := \
config_setting_lookup_bool config_setting_lookup_int

WRAPFNS_scanner := \
check_destroy check_evaluate check_new check_update lane_process_state \
params_stuck_high_field_checks zloop_ticket zloop_ticket_delete \
zstr_sendf zstr_sendfm zstr_sendm zsock_send zsys_warning

-include $(BASEDIR)/makefiles/common.mk

-include $(BASEDIR)/makefiles/unittests.mk

