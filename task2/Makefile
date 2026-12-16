MPICXX ?= mpicxx
MPICC ?= mpicc
OPT ?= -O3
CXXFLAGS ?= -Wall -Wextra

.PHONY: all
all: var810_mpi var810_mpi_fl_a

var810_mpi: src/var810_mpi.cpp Makefile
	$(MPICXX) $(CXXFLAGS) $(OPT) -std=c++11 $< -o $@

var810_mpi_fl_a: src/var810_mpi_fl_a.cpp src/checkpoint.cpp src/checkpoint.hpp Makefile
	$(MPICXX) $(CXXFLAGS) $(OPT) -std=c++11 $(filter %.cpp,$^) -o $@

var810_mpi_old: src/var810_mpi.c Makefile
	$(MPICC) $(CFLAGS) $(OPT) -std=c11 $< -lm -o $@
