#include "ricart.hpp"

#include <iostream>
#include <mpi.h>

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank;
    int process_count;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &process_count);

    const RicartContext context(rank, process_count);
    std::cout << "Process " << rank << " of " << process_count
              << " with initial clock " << context.clock() << '\n';

    MPI_Finalize();
}
