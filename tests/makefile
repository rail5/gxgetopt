CXX ?= g++
CXXFLAGS ?= -std=c++23 -Wall -Wextra -Wpedantic -O2

.PHONY: all test compile-fail-test clean

all: test_gxgetopt

test_gxgetopt: test_gxgetopt.cpp ../gxgetopt.h
	$(CXX) $(CXXFLAGS) test_gxgetopt.cpp -o test_gxgetopt

compile-fail-test:
	@if $(CXX) $(CXXFLAGS) -fsyntax-only ambiguous_grammar.cpp >/tmp/gxgetopt-ambiguous.log 2>&1; then \
		cat /tmp/gxgetopt-ambiguous.log; \
		echo "FAIL: ambiguous grammar unexpectedly compiled"; \
		exit 1; \
	else \
		grep -q "Ambiguous option definitions detected" /tmp/gxgetopt-ambiguous.log || cat /tmp/gxgetopt-ambiguous.log; \
		echo "PASS: ambiguous grammar rejected at compile time"; \
	fi

test: test_gxgetopt compile-fail-test
	./test_gxgetopt

clean:
	rm -f test_gxgetopt
