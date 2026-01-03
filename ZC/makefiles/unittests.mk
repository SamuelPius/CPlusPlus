
# Commands
VALGRIND := valgrind --quiet --leak-check=full --show-leak-kinds=all \
  --errors-for-leak-kinds=all --track-fds=yes --error-exitcode=1 \
  --child-silent-after-fork=yes
AWK      := awk
GCOV     := gcov

# Environment for test executables
ENV      := LD_LIBRARY_PATH=.:/usr/local/lib
ASANOPTS := strict_string_checks=1:detect_stack_use_after_return=1:check_initialization_order=1:strict_init_order=1
ASANENV  := $(ENV) ASAN_OPTIONS=$(ASANOPTS)

# Compilation flags for Address Sanitizer tests
ASANFLAGS:= --coverage -fsanitize=address

# Add dependencies for executables
DEPS     += $(TESTS:%=test_%.d) $(TESTS:%=test_asan_%.d)

# Add test executables and gcov-related stuff to cleanup
CLEAN_EXTRAS += $(TESTS:%=test_%) $(TESTS:%=test_asan_%) \
  $(TESTS:%=%.c.gcov) unittest.c.gcov *.gcno *.gcda

# Test executable build rule
$(TESTS:%=test_%): test_%: ../$(if $(SRCDIR),$(SRCDIR)/,)%.c \
  $(BASEDIR)/unittest.c
	@echo 'Building test target: $@'
	@echo 'Invoking: GCC C Compiler/Linker'
	$(CC) $(CFLAGS) $(INCFLAGS) -I.. -fmessage-length=0 \
	   -MMD -MP -MF"$(@:%=%.d)" $(LDFLAGS) -DTESTNAME=$* -o $@ \
	   $< $(BASEDIR)/unittest.c $(LIBDIRS) $(LIBFLAGS) -lcmocka \
	   $($(@:test_%=WRAPFNS_%):%=-Wl,--wrap=%)
	@echo 'Finished building test target: $@'
	@echo ''

# Address Sanitizer test executable build rule
$(TESTS:%=test_asan_%): test_asan_%: ../$(if $(SRCDIR),$(SRCDIR)/,)%.c \
  $(BASEDIR)/unittest.c
	@echo 'Building Address Sanitizer test target: $@'
	@echo 'Invoking: GCC C Compiler/Linker'
	$(CC) $(CFLAGS) $(ASANFLAGS) $(INCFLAGS) -I.. -fmessage-length=0 \
	   -MMD -MP -MF"$(@:%=%.d)" $(LDFLAGS) -DTESTNAME=$* -o $@ \
	   $< $(BASEDIR)/unittest.c $(LIBDIRS) $(LIBFLAGS) -lcmocka \
	   $($(@:test_asan_%=WRAPFNS_%):%=-Wl,--wrap=%)
	@echo 'Finished building Address Sanitizer test target: $@'
	@echo ''

# Rule to run all tests
run_tests: $(TESTS:%=run_test_%) $(TESTS:%=run_test_asan_%)

# Rule to run a test
$(TESTS:%=run_test_%): run_test_%: $(TESTS:%=test_%)
	@echo 'Executing $(@:run_%=%)'
	@$(ENV) $(VALGRIND) $(@:run_%=./%) 2>&1
	@echo ''

# Rule to run an Address Sanitizer test
$(TESTS:%=run_test_asan_%): run_test_asan_%: $(TESTS:%=test_asan_%)
	@echo 'Executing $(@:run_%=%)'
	@$(ASANENV) $(@:run_%=./%) 2>&1
	@echo ''

# Rule to compute coverage for all tests
coverage: $(TESTS:%=coverage_%)

# Rule to compute coverage for a test
$(TESTS:%=coverage_%): coverage_%:
	@$(GCOV) -r -s ../src $(@:coverage_%=test_asan_%)-$(@:coverage_%=%.c) > /dev/null
	@echo -n $(@:coverage_%=%.c):
	@$(AWK) '/va_end/{next} /^ *([1-9]|-: *[0-9]*:} *$$)/{print} /Self-test/{exit}' $(@:coverage_%=%.c.gcov) | wc -l

