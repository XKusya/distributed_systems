MPICXX ?= mpicxx
MPICC ?= mpicc
OPT ?= -O3
CXXFLAGS ?= -Wall -Wextra

.PHONY: all
all: main var810_mpi

var810_mpi: orig/var810_mpi.cpp Makefile
	$(MPICXX) $(CXXFLAGS) $(OPT) -std=c++11 $< -o $@

main: src/main.cpp src/communicators.cpp src/checkpoint.cpp src/communicators.hpp src/checkpoint.hpp src/matrix.hpp Makefile
	$(MPICXX) $(CXXFLAGS) $(OPT) -std=c++11 $(filter %.cpp,$^) -o $@

var810_mpi_old: orig/var810_mpi.c Makefile
	$(MPICC) $(CFLAGS) $(OPT) -std=c11 $< -lm -o $@
