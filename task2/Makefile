MPICXX ?= mpicxx
MPICC ?= mpicc
OPT ?= -O3
CXXFLAGS ?= -Wall -Wextra

.PHONY: all
all: main var810_mpi

var810_mpi: orig/var810_mpi.cpp Makefile
	$(MPICXX) $(CXXFLAGS) $(OPT) -std=c++11 $< -o $@

main: src/main.cpp src/checkpoint.cpp src/checkpoint.hpp Makefile
	$(MPICXX) $(CXXFLAGS) $(OPT) -std=c++11 $(filter %.cpp,$^) -o $@

var810_mpi_old: orig/var810_mpi.c Makefile
	$(MPICC) $(CFLAGS) $(OPT) -std=c11 $< -lm -o $@
