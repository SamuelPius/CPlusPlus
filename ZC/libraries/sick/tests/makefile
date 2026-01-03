
BASEDIR     := ../../..
SRCDIR      := src
TESTS       := commands fieldcfg scancfg io 
EXTLIBS     := czmq
INCLIBS     := io zmqextras

WRAPFNS_fieldcfg := config_setting_lookup_int

WRAPFNS_io       := \
  commands_destroy commands_get commands_new config_setting_lookup_int \
  framebuffer_destroy framebuffer_new framebuffer_process  \
  msghandler_destroy msghandler_handle msghandler_new  \
  sockaddr_destroy tcp_connect tcp_destroy tcp_disconnect  \
  tcp_is_connected tcp_new tcp_sendstr tcp_sendstr tcp_sock  \
  tcp_source zloop_poller zloop_poller_end zloop_timer  \
  zloop_timer_end zsock_send zstr_sendf zstr_sendm

WRAPFNS_scancfg := config_setting_lookup_int config_setting_lookup_float


-include $(BASEDIR)/makefiles/common.mk

-include $(BASEDIR)/makefiles/unittests.mk

