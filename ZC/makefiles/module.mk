
# Define the module name
CFLAGS      += -DMODULE=$(SHAREDLIB) -include "$(SHAREDLIB).h"

# Add entrypoints.c to C sources
C_SRCS      += entrypoints.c

# Add entrypoints.c to clean list
CLEAN_EXTRAS+= ../$(if $(SRCDIR),$(SRCDIR)/,)entrypoints.c

# Don't count lines of code for entrypoints.o or the main module class
NO_COUNT += entrypoints.o $(SHAREDLIB).o

-include $(BASEDIR)/makefiles/common.mk

# Rule to create symlink to entrypoints.c
../$(if $(SRCDIR),$(SRCDIR)/,)entrypoints.c:
	-$(LN) $(if $(SRCDIR),-t ../$(SRCDIR),) -f ../../shared/entrypoints.c

