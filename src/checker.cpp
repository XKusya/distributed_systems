#include "checker.hpp"

#include <algorithm>
#include <iostream>
#include <limits>
#include <vector>

PassiveChecker::PassiveChecker(int rank) : _interval{ rank, -1.0, -1.0 }
{
}

// Есть проблема. MPI_Wtime() возвращает время относительно начала работы MPI,
// но не гарантирует синхронизацию между процессами. Поэтому нужно калибровать
// смещение времени между процессами, чтобы корректно сравнивать интервалы
// критической секции
void
PassiveChecker::calibrate(MPI_Comm communicator)
{
    int rank, size;
    MPI_Comm_rank(communicator, &rank);
    MPI_Comm_size(communicator, &size);
    const int samples = 10;

    if (rank == 0) {
        for (int peer = 1; peer < size; ++peer) {
            for (int i = 0; i < samples; ++i) {
                MPI_Recv(nullptr, 0, MPI_BYTE, peer, 0, communicator, MPI_STATUS_IGNORE);
                double timestamp = MPI_Wtime();
                MPI_Send(&timestamp, 1, MPI_DOUBLE, peer, 0, communicator);
            }
        }
        return;
    }

    double best = std::numeric_limits<double>::max();
    for (int i = 0; i < samples; ++i) {
        double root_time;
        const double start = MPI_Wtime();
        MPI_Send(nullptr, 0, MPI_BYTE, 0, 0, communicator);
        MPI_Recv(&root_time, 1, MPI_DOUBLE, 0, 0, communicator, MPI_STATUS_IGNORE);
        const double elapsed = MPI_Wtime() - start;
        if (elapsed < best) {
            best = elapsed;
            _offset = root_time - (start + elapsed / 2);
        }
    }
}

void
PassiveChecker::on_enter_cs()
{
    _interval.start = MPI_Wtime() + _offset;
}

void
PassiveChecker::on_exit_cs()
{
    _interval.end = MPI_Wtime() + _offset;
}

bool
PassiveChecker::verify(MPI_Comm communicator) const
{
    int rank, size;
    MPI_Comm_rank(communicator, &rank);
    MPI_Comm_size(communicator, &size);

    std::vector<CSInterval> intervals(rank == 0 ? size : 0);
    MPI_Gather(
            &_interval, sizeof(CSInterval), MPI_BYTE, intervals.data(), sizeof(CSInterval), MPI_BYTE, 0, communicator);

    int valid = 1;
    if (rank == 0) {
        std::sort(intervals.begin(), intervals.end(), [](const CSInterval &a, const CSInterval &b) {
            return a.start < b.start;
        });

        for (int i = 0; i < size; ++i) {
            const auto &current = intervals[i];
            if (current.start < 0 || current.end <= current.start) {
                std::cerr << "Invalid CS interval for rank " << current.rank << '\n';
                valid = 0;
                break;
            }
            if (i > 0 && current.start < intervals[i - 1].end) {
                std::cerr << "CS overlap between ranks " << intervals[i - 1].rank << " and " << current.rank << '\n';
                valid = 0;
                break;
            }
        }
        if (valid) {
            std::cout << "No CS overlaps. Entry order:";
            for (const auto &interval : intervals) {
                std::cout << ' ' << interval.rank;
            }
            std::cout << std::endl;
        }
    }

    MPI_Bcast(&valid, 1, MPI_INT, 0, communicator);
    return valid != 0;
}
