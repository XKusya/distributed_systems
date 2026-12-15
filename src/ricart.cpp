#include "ricart.hpp"

#include <algorithm>
#include <cstddef>

int cs_duration(int rank)
{
    return 20 + (rank % 4) * 10;
}

RicartAgrawala::RicartAgrawala(int rank, int process_count)
    : _rank(rank),
      _state(State::RELEASED),
      _max_request_counter(rank == 7 ? 100 : 0),
      _this_request_key{0, _rank},
      _waiting(process_count, false),
      _deferred(process_count, false)
{
}

CSRequestKey
RicartAgrawala::request_cs()
{
    _state = State::WANTED;
    _this_request_key.counter = _max_request_counter;
    ++_max_request_counter;

    std::fill(_waiting.begin(), _waiting.end(), true);
    _waiting[_rank] = false;

    _deferred[_rank] = false;
    return _this_request_key;
}

ReplyAction
RicartAgrawala::on_request(CSRequestKey sender_key)
{
    _max_request_counter = std::max(_max_request_counter, sender_key.counter);

    bool should_defer = _state == State::HELD ||
                        (_state == State::WANTED && _this_request_key < sender_key);

    if (should_defer)
    {
        _deferred[sender_key.rank] = true;
        return ReplyAction::DEFER_REPLY;
    }

    return ReplyAction::SEND_REPLY;
}

void RicartAgrawala::on_reply(CSRequestKey sender_key)
{
    _waiting[sender_key.rank] = false;
}

void RicartAgrawala::enter_cs()
{
    if (can_enter_cs())
    {
        _state = State::HELD;
    }
}

std::vector<int>
RicartAgrawala::exit_cs()
{
    _state = State::RELEASED;

    std::vector<int> deferred_ranks;
    for (std::size_t i = 0; i < _deferred.size(); ++i)
    {
        if (_deferred[i])
        {
            deferred_ranks.push_back(static_cast<int>(i));
            _deferred[i] = false;
        }
    }
    return deferred_ranks;
}

std::uint64_t
RicartAgrawala::clock() const
{
    return _max_request_counter;
}

bool RicartAgrawala::waiting_for_reply(CSRequestKey sender_key) const
{
    return _waiting[sender_key.rank];
}

bool RicartAgrawala::can_enter_cs() const
{
    return _state == State::WANTED && std::none_of(_waiting.begin(), _waiting.end(), [](bool w)
                                                   { return w; });
}

CSRequestKey
RicartAgrawala::request_key() const
{
    return _this_request_key;
}

const std::vector<bool> &
RicartAgrawala::waiting() const
{
    return _waiting;
}

const std::vector<bool> &
RicartAgrawala::deferred() const
{
    return _deferred;
}