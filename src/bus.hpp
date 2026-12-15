#pragma once

#include <cstddef>
#include <cstdint>
#include <queue>
#include <vector>

using ModelTime = std::uint64_t;

struct Transfer {
    ModelTime ready_at;
    int source;
    int destination;
    int tag;
    std::uint64_t local_number;
    std::size_t bytes;
};

struct Delivery {
    Transfer transfer;
    ModelTime delivered_at;
};

class SharedBus {
public:
    void enqueue(Transfer transfer)
    {
        _pending.push(transfer);
    }

    bool try_start(ModelTime now, Delivery& delivery)
    {
        if (now < _busy_until || _pending.empty() ||
            _pending.top().ready_at > now) {
            return false;
        }

        const Transfer next = _pending.top();
        _pending.pop();
        _busy_until = now + 100 + next.bytes;
        delivery = {next, _busy_until};
        return true;
    }

private:
    struct Later {
        bool operator()(const Transfer& a, const Transfer& b) const
        {
            if (a.ready_at != b.ready_at)
                return a.ready_at > b.ready_at;
            if (a.source != b.source)
                return a.source > b.source;
            if (a.destination != b.destination)
                return a.destination > b.destination;
            if (a.tag != b.tag)
                return a.tag > b.tag;
            return a.local_number > b.local_number;
        }
    };

    std::priority_queue<Transfer, std::vector<Transfer>, Later> _pending;
    ModelTime _busy_until = 0;
};
