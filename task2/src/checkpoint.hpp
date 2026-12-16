#pragma once

struct CheckpointData
{
    double *rows;
    int N, startrow, nrow, itmax, block, myrank;
};

bool checkpoint_fits(int max_rows, int N, int myrank);
void checkpoint(const CheckpointData &data, int iteration, double eps, double elapsed);
int restore(const CheckpointData &data, double &eps, double &elapsed);
