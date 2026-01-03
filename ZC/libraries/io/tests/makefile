
BASEDIR     := ../../..
SRCDIR      := src
TESTS       := datasource filecopy framebuffer msghandler sockaddr tcp udp

WRAPFNS_filecopy     := \
  close datasource_new fstat open posix_fallocate \
  read write

WRAPFNS_framebuffer := \
  datasource_read msghandler_handle msghandler_destroy

WRAPFNS_tcp := \
  close connect datasource_destroy datasource_new \
  getsockopt read select shutdown socket write

WRAPFNS_udp := \
  bind close socket


-include $(BASEDIR)/makefiles/common.mk

-include $(BASEDIR)/makefiles/unittests.mk

