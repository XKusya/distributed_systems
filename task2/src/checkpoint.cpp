#include "checkpoint.hpp"

#include <climits>
#include <cstdio>
#include <string>
#include <mpi.h>
#include <sys/stat.h>

static const int CHECKPOINT_INTERVAL = 10;
static const int CHECKPOINT_VERSION = 2;

struct CheckpointHeader
{
    int version, size, iteration, limit, width, interval;
    double eps, elapsed;
};

bool
checkpoint_fits(int max_rows, int N, int myrank)
{
    if (static_cast<long long>(max_rows) * N <= INT_MAX) {
        return true;
    }
    if (myrank == 0) {
        std::fprintf(stderr, "Too many elements per process for MPI-IO. Increase -np or reduce N.\n");
    }
    return false;
}

static std::string
checkpoint_name(int N, int iteration)
{
    return "checkpoint_" + std::to_string(N) + "_" + std::to_string(iteration) + ".bin";
}

static bool
all_ok(MPI_Comm workers, bool success)
{
    int ok = success;
    return MPI_Allreduce(MPI_IN_PLACE, &ok, 1, MPI_INT, MPI_LAND, workers) == MPI_SUCCESS && ok;
}

static bool
transfer_rows(MPI_File file, const CheckpointData &data, bool write)
{
    const MPI_Offset offset =
            sizeof(CheckpointHeader) + static_cast<MPI_Offset>(data.startrow - 1) * data.N * sizeof(double);
    const int count = data.nrow * data.N;
    MPI_Status status;
    int result;
    if (write) {
        result = MPI_File_write_at_all(file, offset, data.rows, count, MPI_DOUBLE, &status);
    } else {
        result = MPI_File_read_at_all(file, offset, data.rows, count, MPI_DOUBLE, &status);
    }

    int actual = 0;
    return all_ok(
            data.workers,
            result == MPI_SUCCESS && MPI_Get_count(&status, MPI_DOUBLE, &actual) == MPI_SUCCESS && actual == count);
}

bool
checkpoint(const CheckpointData &data, int iteration, double eps, double elapsed)
{
    if (iteration % CHECKPOINT_INTERVAL != 0) {
        return true;
    }

    std::string name = checkpoint_name(data.N, iteration);
    std::string temp = name + ".tmp";
    MPI_File file;
    int mode = MPI_MODE_CREATE | MPI_MODE_WRONLY;
    if (MPI_File_open(data.workers, temp.c_str(), mode, MPI_INFO_NULL, &file) != MPI_SUCCESS) {
        if (data.myrank == 0) {
            std::fprintf(stderr, "Cannot open %s\n", temp.c_str());
        }
        return false;
    }

    CheckpointHeader header = { CHECKPOINT_VERSION, data.N, iteration, data.itmax, data.block, CHECKPOINT_INTERVAL, eps,
        0 };
    bool ok = MPI_Reduce(&elapsed, &header.elapsed, 1, MPI_DOUBLE, MPI_MAX, 0, data.workers) == MPI_SUCCESS;
    ok = all_ok(data.workers, MPI_File_set_size(file, 0) == MPI_SUCCESS && ok);
    if (ok) {
        ok = transfer_rows(file, data, true);
    }
    if (ok) {
        ok = all_ok(data.workers, MPI_File_sync(file) == MPI_SUCCESS);
    }

    if (ok && data.myrank == 0) {
        MPI_Status status;
        int actual = 0;
        ok = MPI_File_write_at(file, 0, &header, sizeof(header), MPI_BYTE, &status) == MPI_SUCCESS
                && MPI_Get_count(&status, MPI_BYTE, &actual) == MPI_SUCCESS && actual == sizeof(header);
    }
    ok = all_ok(data.workers, ok);
    if (ok) {
        ok = MPI_File_sync(file) == MPI_SUCCESS;
    }
    ok = all_ok(data.workers, MPI_File_close(&file) == MPI_SUCCESS && ok);
    if (data.myrank == 0 && (!ok || std::rename(temp.c_str(), name.c_str()) != 0)) {
        std::fprintf(stderr, "Cannot save %s\n", name.c_str());
        ok = false;
    }
    return all_ok(data.workers, ok);
}

int
restore(const CheckpointData &data, int last_step, double &eps, double &elapsed)
{
    const MPI_Offset bytes = sizeof(CheckpointHeader) + static_cast<MPI_Offset>(data.N - 2) * data.N * sizeof(double);
    int it = last_step - last_step % CHECKPOINT_INTERVAL;
    while (it > 0) {
        if (data.myrank == 0) {
            struct stat info;
            while (it > 0 && stat(checkpoint_name(data.N, it).c_str(), &info) != 0) {
                it -= CHECKPOINT_INTERVAL;
            }
        }
        if (MPI_Bcast(&it, 1, MPI_INT, 0, data.workers) != MPI_SUCCESS) {
            return -1;
        }
        if (it == 0) {
            break;
        }

        std::string name = checkpoint_name(data.N, it);
        MPI_File file;
        if (MPI_File_open(data.workers, name.c_str(), MPI_MODE_RDONLY, MPI_INFO_NULL, &file) == MPI_SUCCESS) {
            MPI_Offset size;
            CheckpointHeader header = {};
            bool ok = all_ok(data.workers, MPI_File_get_size(file, &size) == MPI_SUCCESS && size == bytes);
            if (ok) {
                int result = MPI_File_read_at_all(file, 0, &header, sizeof(header), MPI_BYTE, MPI_STATUS_IGNORE);
                ok =
                        all_ok(data.workers,
                                result == MPI_SUCCESS && header.version == CHECKPOINT_VERSION && header.size == data.N
                                        && header.iteration == it);
            }
            if (ok) {
                ok = transfer_rows(file, data, false);
            }
            if (all_ok(data.workers, MPI_File_close(&file) == MPI_SUCCESS && ok)) {
                eps = header.eps;
                elapsed = header.elapsed;
                if (data.myrank == 0) {
                    std::fprintf(stderr, "Restored %s\n", name.c_str());
                }
                return it;
            }
        }
        it -= CHECKPOINT_INTERVAL;
    }
    return 0;
}
