#include "communicators.hpp"

#include <cstdio>
#include <mpi-ext.h>

void
init_communicators()
{
    int rank;
    MPI_Comm_rank(global, &rank);
    MPI_Comm_set_errhandler(global, MPI_ERRORS_RETURN);
    int color = rank < workers_count ? 0 : MPI_UNDEFINED;
    MPI_Comm_split(global, color, rank, &workers);
    if (workers != MPI_COMM_NULL) {
        MPI_Comm_set_errhandler(workers, MPI_ERRORS_RETURN);
        MPI_Comm_rank(workers, &myrank);
        MPI_Comm_size(workers, &ranksize);
    }
}

bool
recover_communicators()
{
    MPI_Comm survivors;
    if (MPIX_Comm_shrink(global, &survivors) != MPI_SUCCESS) {
        std::fprintf(stderr, "P%d failed to rebuild communicator\n", world_rank);
        return false;
    }
    bool was_spare = workers == MPI_COMM_NULL;
    if (!was_spare) {
        MPI_Comm_free(&workers);
    }
    MPI_Comm_free(&global);
    global = survivors;

    int rank, size;
    MPI_Comm_rank(global, &rank);
    MPI_Comm_size(global, &size);
    if (size < workers_count) {
        if (rank == 0) {
            std::fprintf(stderr, "Reserve exhausted: %d survivors, %d workers required\n", size, workers_count);
        }
        return false;
    }

    // Новый рабочий процесс узнаёт, до какого шага дошли остальные.
    int completed = was_spare ? 0 : last_step;
    if (MPI_Allreduce(&completed, &last_step, 1, MPI_INT, MPI_MAX, global) != MPI_SUCCESS) {
        return false;
    }
    init_communicators();
    if (was_spare && workers != MPI_COMM_NULL) {
        std::fprintf(
                stderr, "Spare P%d joined as worker %d, %d spares left\n", world_rank, myrank, size - workers_count);
    }
    return true;
}
