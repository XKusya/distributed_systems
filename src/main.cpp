#include "checker.hpp"
#include "protocol.hpp"
#include "transport.hpp"

#include <chrono>
#include <iostream>
#include <mpi.h>
#include <thread>

void
do_some_work(int rank)
{
    std::cout << "Process " << rank << " is doing some work." << std::endl;
    int duration = cs_duration(rank);
    double start_time = MPI_Wtime();

    std::this_thread::sleep_for(std::chrono::milliseconds(duration));

    double end_time = MPI_Wtime();
    std::cout << "Process " << rank << " finished work after " << (end_time - start_time) * 1000
              << " ms. Expected duration: " << duration << " ms." << std::endl;
}

int
main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank;
    int process_count;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &process_count);

    PassiveChecker checker(rank);
    checker.calibrate(MPI_COMM_WORLD);
    RAProtocol protocol(rank, process_count);
    MPITransport transport(MPI_COMM_WORLD);
    const auto request_key = protocol.request_cs();
    MPI_Barrier(MPI_COMM_WORLD);

    for (int peer = 0; peer < process_count; ++peer) {
        if (peer != rank) {
            transport.send_request(peer, request_key);
        }
    }

    int requests_remaining = process_count - 1;
    bool finished_work = false;
    while (!finished_work || requests_remaining > 0) {
        if (protocol.can_enter_cs()) {
            protocol.enter_cs();
            checker.on_enter_cs();
            do_some_work(rank);
            checker.on_exit_cs();
            for (int rank : protocol.exit_cs()) {
                transport.send_reply(rank);
            }
            finished_work = true;
        }

        if (finished_work && requests_remaining == 0) {
            break;
        }

        const auto message = transport.receive_message();
        if (message.type == MessageType::REQUEST) {
            const CSRequestKey sender_key{ message.counter, message.source };
            --requests_remaining;
            if (protocol.on_request(sender_key) == ReplyAction::SEND_REPLY) {
                transport.send_reply(message.source);
            }
        } else {
            protocol.on_reply(message.source);
        }
    }

    transport.flush();
    const bool valid = checker.verify(MPI_COMM_WORLD);

    MPI_Finalize();
    return valid ? 0 : 1;
}
