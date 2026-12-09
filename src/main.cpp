#include "ricart.hpp"
#include "transport.hpp"

#include <chrono>
#include <iostream>
#include <thread>
#include <mpi.h>

void do_some_work(int rank)
{
    std::cout << "Process " << rank << " is doing some work." << std::endl;
    int duration = cs_duration(rank);
    std::this_thread::sleep_for(std::chrono::milliseconds(duration));
}

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank;
    int process_count;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &process_count);

    RicartAgrawala ricart_agrawala(rank, process_count);
    MPITransport transport(MPI_COMM_WORLD);
    const auto request_key = ricart_agrawala.request_cs();
    MPI_Barrier(MPI_COMM_WORLD);

    for (int peer = 0; peer < process_count; ++peer) {
        if (peer != rank) {
            transport.send_request(peer, request_key);
        }
    }

    int requests_remaining = process_count - 1;
    bool finished_work = false;
    while (!finished_work || requests_remaining > 0) {
        if (ricart_agrawala.can_enter_cs()) {
            ricart_agrawala.enter_cs();
            do_some_work(rank);
            for (int rank : ricart_agrawala.exit_cs()) {
                transport.send_reply(rank, request_key);
            }
            finished_work = true;
        }

        if (finished_work && requests_remaining == 0) {
            break;
        }

        const auto message = transport.receive_message();
        const CSRequestKey sender_key{message.counter, message.source};
        if (message.type == MessageType::REQUEST) {
            --requests_remaining;
            if (ricart_agrawala.on_request(sender_key) == ReplyAction::SEND_REPLY) {
                transport.send_reply(message.source, request_key);
            }
        } else {
            ricart_agrawala.on_reply(sender_key);
        }
    }

    transport.flush();
    MPI_Finalize();
}
