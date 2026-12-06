#include "ricart.hpp"

#include <algorithm>
#include <cstddef>

int cs_duration(int rank)
{
    return 20 + (rank % 4) * 10;
}

RicartContext::RicartContext(int rank, int process_count)
    : _rank(rank),
      _clock(rank == 7 ? 100 : 0),
      _state(State::Released),
      _my_timestamp{0, _rank},
      _waiting(process_count, false),
      _deferred(process_count, false)
{
}

void RicartContext::request_cs()
{
    _state = State::Wanted;
    _my_timestamp.timestamp = _clock;
    ++_clock;

    for (std::size_t peer = 0; peer < _waiting.size(); ++peer) {
        if (peer != static_cast<std::size_t>(_rank)) {
            _waiting[peer] = true;
            _deferred[peer] = false;
        }
    }
}

bool RicartContext::on_request(int sender_rank, std::uint64_t sender_timestamp)
{
    _clock = std::max(_clock, sender_timestamp) + 1;

    const bool own_request_has_priority = _my_timestamp < CSRequestKey{sender_timestamp, sender_rank} ||
        (_my_timestamp == CSRequestKey{sender_timestamp, sender_rank} && _rank < sender_rank);
    const bool should_defer = _state == State::Held ||
        (_state == State::Wanted && own_request_has_priority);

    _deferred[sender_rank] = should_defer;
    return should_defer;
}

void RicartContext::on_reply(int sender_rank)
{
    ++_clock;
    _waiting[sender_rank] = false;
}

std::uint64_t RicartContext::clock() const
{
    return _clock;
}

bool RicartContext::waiting_for_reply(int peer_rank) const
{
    return _waiting[peer_rank];
}
