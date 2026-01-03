
# Don't try to run tests in the doc or debug directories
NO_TESTS := doc debug

# Don't count lines of code in the doc, cs, m6drv, or tests directories
NO_COUNT := doc cs m6drv tests

# Main target for build
all: $(SUBDIRS)

# Main target for clean
clean: $(SUBDIRS:%=%_clean) $(CLEANDIRS)

# Main target for running tests
run_tests: $(patsubst %, %_run_tests, $(filter-out $(NO_TESTS),$(SUBDIRS)))

# Main target for computing test coverage
coverage: $(patsubst %, %_coverage, $(filter-out $(NO_TESTS),$(SUBDIRS)))

# Main target for counting lines of code
count_loc: $(patsubst %, %_count_loc, $(filter-out $(NO_COUNT),$(SUBDIRS)))

# Target to build each subdirectory
$(SUBDIRS):
	$(MAKE) -C $@

# Target to clean additional directories
$(CLEANDIRS):
	$(RM) $@/*

# Target to clean each subdirectory
$(SUBDIRS:%=%_clean): %_clean:
	$(MAKE) -C $(@:%_clean=%) clean

# Target to run tests in each subdirectory
$(SUBDIRS:%=%_run_tests): %_run_tests:
	@$(MAKE) -s --no-print-directory --keep-going -C $(@:%_run_tests=%) run_tests

# Target to compute test coverage in each subdirectory
$(SUBDIRS:%=%_coverage): %_coverage:
	@$(MAKE) -s --no-print-directory -C $(@:%_coverage=%) coverage

# Target to count lines of code in each subdirectory
$(SUBDIRS:%=%_count_loc): %_count_loc:
	@$(MAKE) -s --no-print-directory -C $(@:%_count_loc=%) count_loc

# Phony targets
.PHONY: subdirs $(SUBDIRS) $(CLEANDIRS)

