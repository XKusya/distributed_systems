#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include <mpi.h>

#include "checkpoint.hpp"

static const double maxeps = 1e-8;
static const int DEFAULT_BLOCK_SIZE = 256;

enum Tag
{
    OLD_ROW,
    NEW_BLOCK
};

class Matrix
{
    // у векторов есть проблема с тем, что если сделать вложенный вектор,
    // то i-ая строка-вектор необязательно будет идти перед i + 1
    // поэтому, чтобы всё же использовать вектор, легче просто перегрузить []
public:
    Matrix() = default;

    Matrix(int rows, int cols)
    {
        resize(rows, cols);
    }

    void
    resize(int rows, int cols)
    {
        _data.resize(static_cast<std::size_t>(rows) * cols);
        _rows = rows;
        _cols = cols;
    }

    double *
    operator[](int i)
    {
        return _data.data() + static_cast<std::size_t>(i) * _cols;
    }

    const double *
    operator[](int i) const
    {
        return _data.data() + static_cast<std::size_t>(i) * _cols;
    }

    int
    rows() const
    {
        return _rows;
    }
    int
    cols() const
    {
        return _cols;
    }
private:
    int _rows = 0;
    int _cols = 0;
    std::vector<double> _data;
};

Matrix A;
double eps;
int N, itmax, block;
int myrank, ranksize;
int startrow, nrow;

void launch_gauss_seidel(bool resume);
void init();
void relax();
double verify();

int
main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Comm_size(MPI_COMM_WORLD, &ranksize);

    N = argc > 1 ? std::stoi(argv[1]) : 66;
    itmax = argc > 2 ? std::stoi(argv[2]) : 100;

    const int base = (N - 2) / ranksize;
    const int extra = (N - 2) % ranksize;
    startrow = 1 + myrank * base + std::min(myrank, extra);
    nrow = base + (myrank < extra);
    block = argc > 3 ? std::stoi(argv[3]) : DEFAULT_BLOCK_SIZE;

    const int max_rows = base + (extra > 0);
    if (!checkpoint_fits(max_rows, N, myrank)) {
        MPI_Finalize();
        return 1;
    }

    A.resize(nrow + 2, N);
    launch_gauss_seidel(argc > 4 && std::string(argv[4]) == "--resume");

    MPI_Finalize();
    return 0;
}

void
launch_gauss_seidel(bool resume)
{
    MPI_Barrier(MPI_COMM_WORLD);
    double start = MPI_Wtime();
    double elapsed = 0.0;
    const CheckpointData data = { A[1], N, startrow, nrow, itmax, block, myrank };
    int it = resume ? restore(data, eps, elapsed) : 0;
    if (it == 0) {
        init();
    }

    while (it < itmax && (it == 0 || eps >= maxeps)) {
        relax();
        ++it;
        checkpoint(data, it, eps, elapsed + (MPI_Wtime() - start));
    }

    double S = verify();
    double delta = elapsed + (MPI_Wtime() - start);
    double seconds;
    MPI_Reduce(&delta, &seconds, 1, MPI_DOUBLE, MPI_MAX, 0, MPI_COMM_WORLD);
    if (myrank == 0) {
        std::printf("mpi,%d,%d,%d,%d,%.17g,%.17g,%.17g\n", N, ranksize, it, block, seconds, eps, S);
    }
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

void
relax()
{
    const int up = myrank == 0 ? MPI_PROC_NULL : myrank - 1;
    const int down = myrank == ranksize - 1 ? MPI_PROC_NULL : myrank + 1;

    // Перед началом прохода сохраняем старую строку нижнего соседа.
    MPI_Sendrecv(
            &A[1][1], N - 2, MPI_DOUBLE, up, OLD_ROW,          // send
            &A[nrow + 1][1], N - 2, MPI_DOUBLE, down, OLD_ROW, // recv
            MPI_COMM_WORLD, MPI_STATUS_IGNORE);

    double local_eps = 0.0;
    MPI_Request request = MPI_REQUEST_NULL;
    for (int j0 = 1; j0 <= N - 2;) {
        const int count = ranksize == 1 ? N - 2 : std::min(block, N - 1 - j0);
        MPI_Recv(&A[0][j0], count, MPI_DOUBLE, up, NEW_BLOCK, MPI_COMM_WORLD, MPI_STATUS_IGNORE);

        for (int i = 1; i <= nrow; ++i) {
            for (int j = j0; j < j0 + count; ++j) {
                double e = A[i][j];
                A[i][j] = (2.0 * A[i - 1][j] + A[i + 1][j] + 2.0 * A[i][j - 1] + A[i][j + 1]) / 6.0;
                local_eps = std::max(local_eps, std::abs(e - A[i][j]));
            }
        }

        MPI_Wait(&request, MPI_STATUS_IGNORE);
        MPI_Isend(&A[nrow][j0], count, MPI_DOUBLE, down, NEW_BLOCK, MPI_COMM_WORLD, &request);
        j0 += count;
    }
    MPI_Wait(&request, MPI_STATUS_IGNORE);
    MPI_Allreduce(&local_eps, &eps, 1, MPI_DOUBLE, MPI_MAX, MPI_COMM_WORLD);
}

double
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

    double global_s = 0.0;
    MPI_Reduce(&s, &global_s, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    return global_s;
}
