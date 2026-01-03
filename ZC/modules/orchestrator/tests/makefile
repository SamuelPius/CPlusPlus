
BASEDIR     := ../../..
SRCDIR      := src
MODULE      := orchestrator
TESTS       := cameras correlator devices lane params trxn
EXTLIBS     := czmq zmq
REFLIBS     := jai
INCLIBS     := zmqextras io

CFLAGS      += -DMODULE=$(MODULE) -include "$(MODULE).h"

WRAPFNS_cameras := \
params_camera_lockout zsock_send

WRAPFNS_correlator := \
cameras_destroy cameras_new lane_destroy lane_eov lane_intra_trip_trigger \
lane_new lane_pre_sov_trigger lane_sov lane_tag params_correlation_timeout \
params_front_capture_mode zclock_sleep

WRAPFNS_lane := \
cameras_capture cameras_populate orchestrator_send \
params_correlation_timeout params_front_capture_mode \
params_intra_trip_distance params_max_pre_sov_time params_min_pre_sov_time \
params_pre_sov_distance params_rear_capture_mode params_speed_mode \
trxn_destroy trxn_dup zloop_set_ticket_delay zloop_ticket zsys_warning

WRAPFNS_params := \
config_setting_lookup_int


-include $(BASEDIR)/makefiles/common.mk

-include $(BASEDIR)/makefiles/unittests.mk

