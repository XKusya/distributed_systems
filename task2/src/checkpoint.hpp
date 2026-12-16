#pragma once

#include <mpi.h>

struct CheckpointData
{
    MPI_Comm workers;
    double *rows;
    int N, startrow, nrow, itmax, block, myrank;
};

bool checkpoint_fits(int max_rows, int N, int myrank);
bool checkpoint(const CheckpointData &data, int iteration, double eps, double elapsed);
int restore(const CheckpointData &data, int last_step, double &eps, double &elapsed);
