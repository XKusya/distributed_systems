#pragma once

#include <cstdint>
#include <vector>

int cs_duration(int rank);

struct CSRequestKey {
    std::uint64_t counter;
    int rank;

    bool operator<(const CSRequestKey& other) const
    {
        return counter < other.counter || (counter == other.counter && rank < other.rank);
    }

    bool operator==(const CSRequestKey& other) const
    {
        return counter == other.counter && rank == other.rank;
    }
};

enum class ReplyAction {
    SEND_REPLY,
    DEFER_REPLY
};

class RicartAgrawala
{
public:
    RicartAgrawala(int rank, int process_count);
    
    CSRequestKey request_cs();
    ReplyAction on_request(CSRequestKey sender_key);
    void on_reply(CSRequestKey sender_key);
    void enter_cs();
    std::vector<int> exit_cs(); // возвращает ранги процесов, которым нужно отправить REPLY

    // Геттеры    
    std::uint64_t clock() const;
    bool can_enter_cs() const;
    bool waiting_for_reply(CSRequestKey sender_key) const;
    CSRequestKey request_key() const;
    const std::vector<bool>& waiting() const;
    const std::vector<bool>& deferred() const;

private:
    enum class State {
        RELEASED,
        WANTED,
        HELD
    };

    int _rank;
    State _state;

    std::uint64_t _max_request_counter;
    CSRequestKey _this_request_key;

    std::vector<bool> _waiting;
    std::vector<bool> _deferred;
};