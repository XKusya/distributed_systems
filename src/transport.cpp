#include "transport.hpp"

MPITransport::MPITransport(MPI_Comm communicator)
    : _communicator(communicator)
{
}

void
MPITransport::send_request(int dest_rank, CSRequestKey request_key)
{
    send(dest_rank, MessageType::REQUEST, request_key.counter);
}

void
MPITransport::send_reply(int dest_rank)
{
    send(dest_rank, MessageType::REPLY, 0);
}

Message
MPITransport::receive_message(int source, MessageType type)
{
    std::uint64_t counter = 0;
    const int count = type == MessageType::REQUEST ? 1 : 0;
    MPI_Status status;
    MPI_Recv(&counter, count, MPI_UINT64_T, source, static_cast<int>(type),
             _communicator, &status);
    return Message{static_cast<MessageType>(status.MPI_TAG), status.MPI_SOURCE, counter};
}

void
MPITransport::send(int dest_rank, MessageType type, std::uint64_t counter)
{
    // Keep each buffer alive and at a stable address until the send completes.
    _pending_sends.push_back({counter, MPI_REQUEST_NULL});
    auto& pending = _pending_sends.back();
    const int count = type == MessageType::REQUEST ? 1 : 0;
    MPI_Isend(&pending.counter, count, MPI_UINT64_T, dest_rank, static_cast<int>(type),
              _communicator, &pending.request);
}

void
MPITransport::flush()
{
    for (auto& pending : _pending_sends) {
        MPI_Wait(&pending.request, MPI_STATUS_IGNORE);
    }
    _pending_sends.clear();
}
