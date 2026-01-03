
# Define commands
CC       := gcc
RM       := rm -rf
LN       := ln -s

# Add standard flags to CFLAGS
CFLAGS   := -std=gnu99 -O0 -g3 -fPIC -D_DEFAULT_SOURCE \
  -D'GIT_VERSION="$(shell git describe --always --tags --dirty 2> /dev/null)"' \
  -Werror -Wall -Wextra -Wpointer-arith -Wshadow -Wstrict-prototypes \
  -Wwrite-strings $(CFLAGS)

# Define object and dependency files
LIBOBJS  := $(C_SRCS:%.c=%.o)
LIBDEPS  := $(C_SRCS:%.c=%.d)
OBJS     := $(LIBOBJS) $(EXECUTABLES:%=%.o)
DEPS     := $(LIBDEPS) $(EXECUTABLES:%=%.d)
INCDIRS  := $(BASEDIR) $(REFLIBS:%=$(BASEDIR)/libraries/%) \
  $(INCLIBS:%=$(BASEDIR)/libraries/%)
INCFLAGS := $(INCDIRS:%=-I%) $(EXTINCDIRS:%=-I%)
LIBDIRS  := $(REFLIBS:%=-L$(BASEDIR)/libraries/%/debug) $(EXTLIBDIRS:%=-L%)
LIBS     := $(notdir $(REFLIBS)) $(EXTLIBS)
LIBFLAGS := $(LIBS:%=-l%)
ARCTARGET:= $(ARCHIVE:%=lib%.a)
SOTARGET := $(SHAREDLIB:%=lib%.so)

# All Target
all: $(ARCTARGET) $(SOTARGET) $(EXECUTABLES) $(TESTS:%=test_%) \
  $(TESTS:%=test_asan_%)

# Include dependencies
ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(DEPS)),)
-include $(DEPS)
endif
endif

# C source compile rule
$(OBJS): %.o: ../$(if $(SRCDIR),$(SRCDIR)/,)%.c makefile
	@echo 'Building file: $<'
	@echo 'Invoking: GCC C Compiler'
	$(CC) $(CFLAGS) -c $(INCFLAGS) -I.. -fmessage-length=0 \
	   -MMD -MP -MF"$(@:%.o=%.d)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ''

# Object archive rule
$(ARCTARGET): $(LIBOBJS)
	@echo 'Building target: $@'
	@echo 'Invoking: GCC Archiver'
	ar -r $@ $(LIBOBJS)
	@echo 'Finished building target: $@'
	@echo ''

# Shared Object library rule
$(SOTARGET): %: $(LIBOBJS)
	@echo 'Building target: $@'
	@echo 'Invoking: GCC C Linker'
	$(CC) -shared -fPIC $(CFLAGS) -o $@ $(LIBOBJS) $(LIBDIRS) $(LIBFLAGS)
	mkdir -p $(BASEDIR)/lib
	cp $@ $(BASEDIR)/lib
	@echo 'Finished building target: $@'
	@echo ''

# Executable build rule
$(EXECUTABLES): %: $(LIBOBJS) %.o
	@echo 'Building target: $@'
	@echo 'Invoking: GCC C Linker'
	$(CC) $(LDFLAGS) -o $@ $(@:%=%.o) $(LIBOBJS) $(LIBDIRS) $(LIBFLAGS)
	mkdir -p $(BASEDIR)/bin
	cp $@ $(BASEDIR)/bin
	@echo 'Finished building target: $@'
	@echo ''

# Target to count lines of code for all objects
count_loc: $(patsubst %.o, %_count_loc, $(filter-out $(NO_COUNT),$(OBJS)))

# Target to count lines of code for each object
$(OBJS:%.o=%_count_loc): %_count_loc: %.o
	$(eval MAXLINE != awk '/Self-test/ {print NR; f=1} END {if (!f) {print 999999}}' $(<:%.o=$(if $(SRCDIR),../$(SRCDIR)/,)%.c))
	@echo -n $(<:%.o=%.c):
	@objdump -dl $< | perl -ne 'print $$1, "\n" if /($(<:%.o=%.c):(\d+))/ && $$2 < $(MAXLINE)' | sort -u | wc -l

# Other Targets
clean:
	-$(RM) $(OBJS) $(DEPS) $(ARCHIVE:%=lib%.a) $(SHAREDLIB:%=lib%.so) \
	   $(EXECUTABLES) $(CLEAN_EXTRAS)
	-@echo ''

.PHONY: all clean dependents objs
.SECONDARY:

