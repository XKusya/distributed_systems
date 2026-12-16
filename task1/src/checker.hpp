#pragma once
#include <mpi.h>

struct CSInterval
{
    int rank;
    double start;
    double end;
};

class PassiveChecker
{
public:
    explicit PassiveChecker(int rank);
    void calibrate(MPI_Comm communicator);
    void on_enter_cs();
    void on_exit_cs();
    bool verify(MPI_Comm communicator) const;
private:
    double _offset = 0.0;
    CSInterval _interval;
};
