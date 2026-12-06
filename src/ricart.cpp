#include "ricart.hpp"

#include <algorithm>
#include <cstddef>

int cs_duration(int rank)
{
    return 20 + (rank % 4) * 10;
}

RicartContext::RicartContext(int rank, int process_count)
    : rank_(rank),
      clock_(rank == 7 ? 100 : 0),
      state_(State::Released),
      _my_timestamp{0, rank_},
      waiting_(process_count, false),
      deferred_(process_count, false)
{
}

void RicartContext::request_cs()
{
    state_ = State::Wanted;
    _my_timestamp.timestamp = clock_;
    ++clock_;

    for (std::size_t peer = 0; peer < waiting_.size(); ++peer) {
        if (peer != static_cast<std::size_t>(rank_)) {
            waiting_[peer] = true;
            deferred_[peer] = false;
        }
    }
}

bool RicartContext::on_request(int sender_rank, std::uint64_t sender_timestamp)
{
    clock_ = std::max(clock_, sender_timestamp) + 1;

    const bool own_request_has_priority = _my_timestamp < CSRequestKey{sender_timestamp, sender_rank} ||
        (_my_timestamp == CSRequestKey{sender_timestamp, sender_rank} && rank_ < sender_rank);
    const bool should_defer = state_ == State::Held ||
        (state_ == State::Wanted && own_request_has_priority);

    deferred_[sender_rank] = should_defer;
    return should_defer;
}

void RicartContext::on_reply(int sender_rank)
{
    ++clock_;
    waiting_[sender_rank] = false;
}

std::uint64_t RicartContext::clock() const
{
    return clock_;
}

bool RicartContext::waiting_for_reply(int peer_rank) const
{
    return waiting_[peer_rank];
}
