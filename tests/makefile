ifeq ($(filter -j%,$(MAKEFLAGS)),)
	MAKEFLAGS += -j
endif

CXX ?= g++
CXXFLAGS ?= -Wall -Wextra -Wpedantic -O2

.PHONY: all test-all clean

all: test-all

test-all: run-test.v20 run-test.v23

run-test.v%: test_gxgetopt.v% compile-fail-test.v%
	@echo "Running tests for C++$*"
	@./test_gxgetopt.v$*

test_gxgetopt.v%: test_gxgetopt.cpp ../gxgetopt.h
	$(CXX) -std=c++$* $(CXXFLAGS) test_gxgetopt.cpp -o test_gxgetopt.v$*

compile-fail-test.v%: ambiguous_grammar.cpp ../gxgetopt.h
	@if $(CXX) -std=c++$* $(CXXFLAGS) -fsyntax-only ambiguous_grammar.cpp >/dev/null 2>&1; then \
		echo "FAIL: ambiguous grammar unexpectedly compiled using C++$*"; \
		exit 1; \
	else \
		echo "PASS: ambiguous grammar rejected at compile time using C++$*"; \
	fi

clean:
	rm -f test_gxgetopt
