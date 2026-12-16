MPICXX ?= mpicxx
CXXFLAGS ?= -O3

sources := src/main.cpp src/protocol.cpp src/transport.cpp src/checker.cpp
headers := src/protocol.hpp src/transport.hpp src/checker.hpp

main: $(sources) $(headers) Makefile
	$(MPICXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++11 $(LDFLAGS) $(sources) $(LDLIBS) -o $@
