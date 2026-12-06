#pragma once

#include <cstdint>
#include <vector>

int cs_duration(int rank);

struct CSRequestKey {
    std::uint64_t timestamp;
    int rank;

    bool operator<(const CSRequestKey& other) const
    {
        return timestamp < other.timestamp || (timestamp == other.timestamp && rank < other.rank);
    }
};

class RicartContext
{
public:
    RicartContext(int rank, int process_count);

    void request_cs();
    bool on_request(int sender_rank, std::uint64_t sender_timestamp);
    void on_reply(int sender_rank);
    bool can_enter_cs() const;
    void enter_cs();
    void exit_cs();

    std::uint64_t clock() const;
    bool waiting_for_reply(int peer_rank) const;

private:
    enum class State { RELEASED, WANTED, HELD };

    int _rank;
    std::uint64_t _clock;
    State _state;
    CSRequestKey _my_timestamp;
    std::vector<bool> _waiting;
    std::vector<bool> _deferred;
};
