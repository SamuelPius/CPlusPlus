
# Commands
VALGRIND := valgrind --quiet --leak-check=full --show-leak-kinds=all \
  --errors-for-leak-kinds=all --track-fds=yes --error-exitcode=1 \
  --child-silent-after-fork=yes
AWK      := awk
GCOV     := gcov

# Environment for test executables
ENV      := LD_LIBRARY_PATH=.:/usr/local/lib

# Add flags for coverage
CFLAGS   += --coverage

# Add dependencies for executables
DEPS     += $(TESTS:%=test_%.d)

# Add gcov-related stuff to cleanup
CLEAN_EXTRAS += $(TESTS:%=test_%) $(TESTS:%=test_%.d) \
  $(C_SRCS:%.c=%.gcno) $(TESTS:%=%.gcda) $(TESTS:%=%.c.gcov) \
  testmain.gcno testmain.gcda testmain.c.gcov

# Test executable build rule
$(TESTS:%=test_%): test_%: ../$(if $(SRCDIR),$(SRCDIR)/,)%.c \
  $(BASEDIR)/testmain.c $(SOTARGET) $(ARCTARGET)
	@echo 'Building test target: $@'
	@echo 'Invoking: GCC C Compiler/Linker'
	$(CC) $(CFLAGS) $(INCFLAGS) -I.. -fmessage-length=0 \
	   -MMD -MP -MF"$(@:%=%.d)" $(LDFLAGS) -DCLASSNAME=$* -o $@ \
	   $(BASEDIR)/testmain.c \
	   $(if $(ARCHIVE),-l$(ARCHIVE),) $(if $(SHAREDLIB),-l$(SHAREDLIB),) \
	   -L. $(LIBDIRS) $(LIBFLAGS)
	@echo 'Finished building test target: $@'
	@echo ''

# Rule to run all tests
run_tests: $(TESTS:%=run_test_%)

# Rule to run a test
$(TESTS:%=run_test_%): run_test_%: $(TESTS:%=test_%)
	@echo 'Executing $(@:run_%=%)'
	@$(ENV) $(VALGRIND) $(@:run_%=./%) 2>&1 | awk '/FILE DESCRIPTORS: 0 open at exit/ { getline; next; } { print; }'
	@echo ''

# Rule to compute coverage for all tests
coverage: $(TESTS:%=coverage_%)

# Rule to compute coverage for a test
$(TESTS:%=coverage_%): coverage_%:
	@$(GCOV) -r -s ../src $(@:coverage_%=%.c) > /dev/null
	@echo -n $(@:coverage_%=%.c):
	@$(AWK) '/^ *[1-9]/{print} /Self-test/{exit}' $(@:coverage_%=%.c.gcov) | wc -l

