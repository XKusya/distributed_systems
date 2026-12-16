#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>
#include <omp.h>

constexpr double maxeps = 1e-8;

std::vector<std::vector<double>> A;
double eps;
int N, itmax;

void launch_gauss_seidel();
void init();
void relax();
double verify();

int
main(int argc, char **argv)
{
    N = argc > 1 ? std::stoi(argv[1]) : 66;
    itmax = argc > 2 ? std::stoi(argv[2]) : 100;

    A.resize(N, std::vector<double>(N));
    launch_gauss_seidel();
    return 0;
}

void
launch_gauss_seidel()
{
    double start = omp_get_wtime();
    init();

    int it = 0;
    while (it < itmax) {
        relax();
        ++it;
        if (eps < maxeps) {
            break;
        }
    }

    double S = verify();
    double seconds = omp_get_wtime() - start;
    std::printf("opt,%d,1,%d,0,%.17g,%.17g,%.17g\n", N, it, seconds, eps, S);
}

void
init()
{
    for (int i = 1; i <= N - 2; ++i) {
        for (int j = 1; j <= N - 2; ++j) {
            A[i][j] = 2.0 + i + j;
        }
    }
}

void
relax()
{
    eps = 0.0;
    for (int i = 1; i <= N - 2; ++i) {
        for (int j = 1; j <= N - 2; ++j) {
            double e = A[i][j];
            A[i][j] = (2.0 * A[i - 1][j] + A[i + 1][j] + 2.0 * A[i][j - 1] + A[i][j + 1]) / 6.0;
            eps = std::max(eps, std::abs(e - A[i][j]));
        }
    }
}

double
verify()
{
    double s = 0.0;
    double NN = static_cast<double>(N) * N;
    for (int i = 1; i <= N - 2; ++i) {
        for (int j = 1; j <= N - 2; ++j) {
            s += A[i][j] * (i + 1) * (j + 1) / NN;
        }
    }
    return s;
}
