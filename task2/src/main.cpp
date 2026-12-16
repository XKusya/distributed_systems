#include <algorithm>
#include <cmath>
#include <csignal>
#include <cstdio>
#include <string>
#include <mpi.h>
#include <mpi-ext.h>

#include "checkpoint.hpp"
#include "communicators.hpp"
#include "matrix.hpp"

static const double maxeps = 1e-8;
static const int DEFAULT_BLOCK_SIZE = 256;

enum Tag
{
    OLD_ROW,
    NEW_BLOCK
};

Matrix A;
double eps;
int N, itmax, block;
int myrank, ranksize;
int startrow, nrow;

MPI_Comm global = MPI_COMM_NULL;
MPI_Comm workers = MPI_COMM_NULL;
int world_rank, workers_count, reserves;
int fail_step = 0;
int last_step = 0;
double seconds, S;

bool launch_gauss_seidel(bool resume);
void init();
bool relax();
bool verify();

int
main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);
    int size;
    MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    N = argc > 1 ? std::stoi(argv[1]) : 66;
    itmax = argc > 2 ? std::stoi(argv[2]) : 100;
    block = argc > 3 ? std::stoi(argv[3]) : DEFAULT_BLOCK_SIZE;
    int arg = 4;
    if (arg < argc && argv[arg][0] != '-') {
        reserves = std::stoi(argv[arg++]);
    }
    workers_count = size - reserves;
    bool resume = false;
    bool valid = workers_count > 0 && workers_count <= N - 2 && block > 0;
    while (arg < argc && valid) {
        std::string option = argv[arg++];
        if (option == "--resume") {
            resume = true;
        } else if (option == "--fail" && arg < argc) {
            int rank, step;
            valid = std::sscanf(argv[arg++], "%d:%d", &rank, &step) == 2 && rank >= 0 && rank < size && step > 0;
            if (valid && world_rank == rank) {
                fail_step = step;
            }
        } else {
            valid = false;
        }
    }
    if (!valid || !checkpoint_fits(1 + (N - 3) / workers_count, N, world_rank)) {
        if (world_rank == 0) {
            std::fprintf(stderr, "Usage: main N itmax block [reserves] [--resume] [--fail rank:step ...]\n");
        }
        MPI_Finalize();
        return 1;
    }

    MPI_Comm_dup(MPI_COMM_WORLD, &global);
    init_communicators();
    last_step = resume ? itmax : 0;
    int exit_code = 0;
    bool finished = false;
    while (!finished && exit_code == 0) {
        int done = 1;
        if (workers != MPI_COMM_NULL) {
            const int base = (N - 2) / ranksize;
            const int extra = (N - 2) % ranksize;
            startrow = 1 + myrank * base + std::min(myrank, extra);
            nrow = base + (myrank < extra);

            A.resize(nrow + 2, N);
            if (!launch_gauss_seidel(resume)) {
                MPIX_Comm_revoke(workers);
                done = 0;
            }
        }

        // Резерв ожидает здесь, пока рабочие процессы считают.
        int result = MPIX_Comm_agree(global, &done);
        if (result == MPI_SUCCESS && done) {
            finished = true;
        } else if (result == MPIX_ERR_PROC_FAILED && recover_communicators()) {
            resume = true;
        } else {
            exit_code = 1;
        }
    }

    if (finished && workers != MPI_COMM_NULL && myrank == 0) {
        std::printf("mpi,%d,%d,%d,%d,%.17g,%.17g,%.17g\n", N, ranksize, last_step, block, seconds, eps, S);
    }
    if (workers != MPI_COMM_NULL) {
        MPI_Comm_free(&workers);
    }
    MPI_Comm_free(&global);
    MPI_Finalize();
    return exit_code;
}

bool
launch_gauss_seidel(bool resume)
{
    if (MPI_Barrier(workers) != MPI_SUCCESS) {
        return false;
    }
    double start = MPI_Wtime();
    double elapsed = 0.0;
    const CheckpointData data = { workers, A[1], N, startrow, nrow, itmax, block, myrank };
    int it = resume ? restore(data, last_step, eps, elapsed) : 0;

    if (it < 0) {
        return false;
    }

    if (it == 0) {
        init();
    }

    last_step = it;
    while (it < itmax && (it == 0 || eps >= maxeps)) {
        if (it + 1 == fail_step) {
            std::fprintf(stderr, "Failure P%d before iteration %d\n", world_rank, fail_step);
            std::raise(SIGKILL);
        }
        if (!relax()) {
            return false;
        }
        ++it;
        if (!checkpoint(data, it, eps, elapsed + (MPI_Wtime() - start))) {
            return false;
        }
        last_step = it;
    }

    if (!verify()) {
        return false;
    }
    double delta = elapsed + (MPI_Wtime() - start);
    return MPI_Reduce(&delta, &seconds, 1, MPI_DOUBLE, MPI_MAX, 0, workers) == MPI_SUCCESS;
}

void
init()
{
    for (int i = 1; i <= nrow; ++i) {
        A[i][0] = A[i][N - 1] = 0.0;
        int gi = startrow + i - 1;
        for (int j = 1; j <= N - 2; ++j) {
            A[i][j] = 2.0 + gi + j;
        }
    }
}

bool
relax()
{
    const int up = myrank == 0 ? MPI_PROC_NULL : myrank - 1;
    const int down = myrank == ranksize - 1 ? MPI_PROC_NULL : myrank + 1;

    // Перед началом прохода сохраняем старую строку нижнего соседа
    MPI_Status status;
    MPI_Request request = MPI_REQUEST_NULL;
    if (MPI_Isend(&A[1][1], N - 2, MPI_DOUBLE, up, OLD_ROW, workers, &request) != MPI_SUCCESS) {
        return false;
    }
    if (MPI_Recv(&A[nrow + 1][1], N - 2, MPI_DOUBLE, down, OLD_ROW, workers, &status) != MPI_SUCCESS) {
        MPIX_Comm_revoke(workers);
        MPI_Wait(&request, &status);
        return false;
    }
    if (MPI_Wait(&request, &status) != MPI_SUCCESS) {
        return false;
    }

    double local_eps = 0.0;
    for (int j0 = 1; j0 <= N - 2;) {
        const int count = ranksize == 1 ? N - 2 : std::min(block, N - 1 - j0);
        if (MPI_Recv(&A[0][j0], count, MPI_DOUBLE, up, NEW_BLOCK, workers, &status) != MPI_SUCCESS) {
            MPIX_Comm_revoke(workers);
            MPI_Wait(&request, &status);
            return false;
        }

        for (int i = 1; i <= nrow; ++i) {
            for (int j = j0; j < j0 + count; ++j) {
                double e = A[i][j];
                A[i][j] = (2.0 * A[i - 1][j] + A[i + 1][j] + 2.0 * A[i][j - 1] + A[i][j + 1]) / 6.0;
                local_eps = std::max(local_eps, std::abs(e - A[i][j]));
            }
        }

        if (MPI_Wait(&request, &status) != MPI_SUCCESS
                || MPI_Isend(&A[nrow][j0], count, MPI_DOUBLE, down, NEW_BLOCK, workers, &request) != MPI_SUCCESS) {
            return false;
        }
        j0 += count;
    }
    return MPI_Wait(&request, &status) == MPI_SUCCESS
            && MPI_Allreduce(&local_eps, &eps, 1, MPI_DOUBLE, MPI_MAX, workers) == MPI_SUCCESS;
}

bool
verify()
{
    double s = 0.0;
    double NN = static_cast<double>(N) * N;
    for (int i = 1; i <= nrow; ++i) {
        int gi = startrow + i - 1;
        for (int j = 1; j <= N - 2; ++j) {
            s += A[i][j] * (gi + 1) * (j + 1) / NN;
        }
    }

    return MPI_Reduce(&s, &S, 1, MPI_DOUBLE, MPI_SUM, 0, workers) == MPI_SUCCESS;
}
