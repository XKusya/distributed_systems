#pragma once

#include <mpi.h>

extern MPI_Comm global, workers;
extern int world_rank, workers_count, myrank, ranksize;
extern int N, startrow, nrow, last_step;

void init_communicators();
bool recover_communicators();
