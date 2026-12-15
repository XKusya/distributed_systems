#pragma once

#include "ricart.hpp"

#include <list>
#include <mpi.h>

enum class MessageType
{
    REQUEST,
    REPLY
};

struct Message
{
    MessageType type;      // MPI_Status.MPI_TAG
    int source;            // MPI_Status.MPI_SOURCE
    std::uint64_t counter; // CSRequestKey.counter
};

class MPITransport
{
public:
    explicit MPITransport(MPI_Comm communicator);
    MPITransport(const MPITransport &) = delete;
    MPITransport &operator=(const MPITransport &) = delete;

    void send_request(int dest_rank, CSRequestKey request_key);
    void send_reply(int dest_rank);
    Message receive_message(int source, MessageType type);
    void flush();

private:
    struct PendingSend
    {
        std::uint64_t counter;
        MPI_Request request;
    };

    void send(int dest_rank, MessageType type, std::uint64_t counter);

    MPI_Comm _communicator;
    std::list<PendingSend> _pending_sends;
};
