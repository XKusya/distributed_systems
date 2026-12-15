#include "model.hpp"
#include "ricart.hpp"
#include "transport.hpp"

#include <chrono>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <mpi.h>

void do_some_work(int rank)
{
    std::cout << "Process " << rank << " is doing some work." << std::endl;
    int duration = cs_duration(rank);
    double start_time = MPI_Wtime();

    std::this_thread::sleep_for(std::chrono::milliseconds(duration));

    double end_time = MPI_Wtime();
    std::cout << "Process " << rank << " finished work after " << (end_time - start_time) * 1000 << " ms. Expected duration: " << duration << " ms." << std::endl;
}

namespace
{

    void replay_schedule(const std::vector<ModelEvent> &schedule, int rank, int process_count)
    {
        RicartAgrawala ricart(rank, process_count);
        MPITransport transport(MPI_COMM_WORLD);
        const auto request_key = ricart.request_cs();
        std::vector<bool> replies_ready(process_count, false);
        MPI_Barrier(MPI_COMM_WORLD);

        for (const auto &event : schedule)
        {
            if (event.type == EventType::DELIVER)
            {
                const auto &transfer = event.transfer;
                const auto type = static_cast<MessageType>(transfer.tag);
                if (transfer.source == rank)
                {
                    if (type == MessageType::REQUEST)
                    {
                        transport.send_request(transfer.destination, request_key);
                    }
                    else
                    {
                        if (!replies_ready[transfer.destination])
                        {
                            throw std::logic_error("A scheduled reply is not ready");
                        }
                        replies_ready[transfer.destination] = false;
                        transport.send_reply(transfer.destination);
                    }
                }
                else if (transfer.destination == rank)
                {
                    const auto message = transport.receive_message(transfer.source, type);
                    const CSRequestKey sender{message.counter, message.source};
                    if (message.type == MessageType::REQUEST)
                    {
                        replies_ready[message.source] =
                            ricart.on_request(sender) == ReplyAction::SEND_REPLY;
                    }
                    else
                    {
                        ricart.on_reply(sender);
                    }
                }
            }
            else if (event.rank == rank)
            {
                if (event.type == EventType::ENTER_CS)
                {
                    if (!ricart.can_enter_cs())
                    {
                        throw std::logic_error("A scheduled entry is missing replies");
                    }
                    ricart.enter_cs();
                    do_some_work(rank);
                }
                else // event.type == EventType::EXIT_CS
                {
                    for (int peer : ricart.exit_cs())
                    {
                        replies_ready[peer] = true;
                    }
                }
            }
        }

        transport.flush();
    }

    void print_model_results(const std::vector<ModelEvent> &schedule, int process_count)
    {
        std::vector<ModelTime> entered_at(process_count);
        ModelTime last_exit = 0;
        int requests = 0;
        int replies = 0;
        int remaining = 0;
        for (const auto &event : schedule)
        {
            if (event.type == EventType::ENTER_CS)
            {
                entered_at[event.rank] = event.time;
            }
            else if (event.type == EventType::EXIT_CS)
            {
                last_exit = event.time;
                remaining = 0;
                std::cout << "Rank " << event.rank << " CS [" << entered_at[event.rank]
                          << ", " << event.time << ")\n";
            }
            else
            {
                if (event.transfer.tag == static_cast<int>(MessageType::REQUEST))
                {
                    ++requests;
                }
                else
                {
                    ++replies;
                }
                ++remaining;
            }
        }
        std::cout << "REQUEST: " << requests << ", REPLY: " << replies << '\n'
                  << "Last CS exit: " << last_exit << " model units\n"
                  << "Deliveries after last CS exit: " << remaining << '\n';
    }

}

int main(int argc, char **argv)
{
    MPI_Init(&argc, &argv);

    int rank;
    int process_count;
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &process_count);

    std::vector<ModelEvent> schedule;
    try
    {
        SharedBus bus;
        schedule = build_schedule(bus, process_count);
        replay_schedule(schedule, rank, process_count);
    }
    catch (const std::exception &error)
    {
        std::cerr << "Rank " << rank << ": " << error.what() << '\n';
        MPI_Abort(MPI_COMM_WORLD, 1);
        return 1;
    }

    MPI_Finalize();
    if (rank == 0)
    {
        print_model_results(schedule, process_count);
    }
}
