# SPDX-License-Identifier: GPL-2.0
# These tests compile extracted kernel functions with a native host compiler.
HOSTCC ?= cc
PYTHON ?= python3
TESTS := test_process_madvise.py test_process_mrelease.py test_reclaim_advice.py \
	test_uclamp.py test_uclamp_accounting.py test_uclamp_walt.py

.PHONY: all run_tests
all: run_tests

run_tests:
	@set -e; for test in $(TESTS); do \
		PYTHONDONTWRITEBYTECODE=1 HOSTCC="$(HOSTCC)" $(PYTHON) $$test; \
	done