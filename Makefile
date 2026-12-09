MPICXX ?= mpicxx
CXXFLAGS ?= -O3

sources := src/main.cpp src/ricart.cpp src/transport.cpp
headers := src/ricart.hpp src/transport.hpp

main: $(sources) $(headers) Makefile
	$(MPICXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++11 $(LDFLAGS) $(sources) $(LDLIBS) -o $@
