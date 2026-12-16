#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdint.h>
#include <mpi.h>

#define Max(a, b) ((a) > (b) ? (a) : (b))

typedef struct Config
{
    double maxeps;
    size_t itmax;
    size_t *Ns;
} Config;

#define NMAX 65538
static size_t Ns_arr[] = { 514, 2050, 16386, 65538 };

static Config config = { .maxeps = 0.1e-7, .itmax = 10, .Ns = Ns_arr };

#define TESTS (sizeof(Ns_arr) / sizeof(Ns_arr[0]))

double (*A)[NMAX] = NULL;
double eps;

int itmax;
int i, j, ll, shift;

int myrank, ranksize;
int startrow, lastrow, nrow;
size_t N;

MPI_Request req[4];
MPI_Status status[4];

void launch_gauss_seidel();
void init();
void relax();
double verify();

int
main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &myrank);
    MPI_Comm_size(MPI_COMM_WORLD, &ranksize);

    for (size_t idx = 0; idx < TESTS; idx++) {
        N = Ns_arr[idx];
        itmax = (int) config.itmax;
        startrow = (int) ((myrank * (long long) N) / ranksize);
        lastrow = (int) (((myrank + 1) * (long long) N) / ranksize) - 1;
        nrow = lastrow - startrow + 1;

        A = malloc((size_t) (nrow + 2) * (size_t) NMAX * sizeof(double));
        launch_gauss_seidel();

        free(A);
        A = NULL;
    }

    MPI_Finalize();
    return 0;
}

void
launch_gauss_seidel()
{
    double time = MPI_Wtime();

    init();

    int it;
    for (it = 1; it <= itmax; it++) {
        eps = 0.0;
        relax();
        if (eps < config.maxeps) {
            break;
        }
    }

    double S = verify();
    double delta = MPI_Wtime() - time;

    if (myrank == 0) {
        printf("mpi,Ofast,%zu,%d,%lf,%.12lf\n", N, ranksize, delta, S);
        fflush(stdout);
    }
}

void
init()
{
    for (j = 0; j < N; j++) {
        A[0][j] = 0.0;
        A[nrow + 1][j] = 0.0;
    }

    for (i = 1; i <= nrow; i++) {
        int gi = startrow + (i - 1);
        for (j = 0; j <= N - 1; j++) {
            if (gi == 0 || gi == N - 1 || j == 0 || j == N - 1) {
                A[i][j] = 0.0;
            } else {
                A[i][j] = 1.0 + (double) gi + (double) j;
            }
        }
    }
}

void
relax()
{
    ll = 0;

    if (myrank != 0) {
        MPI_Irecv(&A[0][0], N, MPI_DOUBLE, myrank - 1, 1, MPI_COMM_WORLD, &req[ll++]);
        MPI_Isend(&A[1][0], N, MPI_DOUBLE, myrank - 1, 2, MPI_COMM_WORLD, &req[ll++]);
    } else {
        for (j = 0; j < N; j++) {
            A[0][j] = 0.0;
        }
    }

    if (myrank != ranksize - 1) {
        MPI_Irecv(&A[nrow + 1][0], N, MPI_DOUBLE, myrank + 1, 2, MPI_COMM_WORLD, &req[ll++]);
        MPI_Isend(&A[nrow][0], N, MPI_DOUBLE, myrank + 1, 1, MPI_COMM_WORLD, &req[ll++]);
    } else {
        for (j = 0; j < N; j++) {
            A[nrow + 1][j] = 0.0;
        }
    }

    if (ll > 0) {
        MPI_Waitall(ll, req, status);
    }

    double local_eps = 0.0;

    for (i = 1; i <= nrow; i++) {
        int gi = startrow + (i - 1);
        if (gi == 0 || gi == N - 1) {
            continue;
        }

        for (j = 1; j <= N - 2; j++) {
            double e = A[i][j];

            A[i][j] = (2.0 * A[i - 1][j] + A[i + 1][j] + 2.0 * A[i][j - 1] + A[i][j + 1]) / 6.0;

            local_eps = Max(local_eps, fabs(e - A[i][j]));
        }
    }

    MPI_Allreduce(&local_eps, &eps, 1, MPI_DOUBLE, MPI_MAX, MPI_COMM_WORLD);
}

double
verify()
{
    double s = 0.0;
    double NN = (double) N * (double) N;

    for (i = 1; i <= nrow; i++) {
        int gi = startrow + (i - 1);
        for (j = 0; j <= N - 1; j++) {
            s += A[i][j] * (double) (gi + 1) * (double) (j + 1) / NN;
        }
    }

    double global_s = 0.0;
    MPI_Reduce(&s, &global_s, 1, MPI_DOUBLE, MPI_SUM, 0, MPI_COMM_WORLD);
    return global_s;
}
