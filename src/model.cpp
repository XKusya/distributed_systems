#include "model.hpp"

#include "ricart.hpp"
#include "transport.hpp"

#include <algorithm>
#include <functional>
#include <stdexcept>
#include <utility>

std::vector<ModelEvent> build_schedule(SharedBus &bus, int process_count)
{
    std::vector<RicartAgrawala> processes;
    processes.reserve(process_count);
    std::vector<std::uint64_t> next_number(process_count, 0);
    std::vector<ModelEvent> schedule;
    using CSExit = std::pair<ModelTime, int>;
    std::priority_queue<CSExit, std::vector<CSExit>, std::greater<CSExit>> exits;

    auto enqueue = [&](ModelTime now, int source, int destination, MessageType type)
    {
        const std::size_t bytes = type == MessageType::REQUEST ? 8 : 0;
        bus.enqueue({now, source, destination, static_cast<int>(type),
                     next_number[source]++, bytes});
    };

    auto try_enter = [&](ModelTime now, int rank)
    {
        auto &process = processes[rank];
        if (process.can_enter_cs())
        {
            process.enter_cs();
            schedule.push_back({now, EventType::ENTER_CS, rank, {}});
            exits.emplace(now + cs_duration(rank), rank);
        }
    };

    for (int rank = 0; rank < process_count; ++rank)
    {
        processes.emplace_back(rank, process_count);
        processes.back().request_cs();
        for (int peer = 0; peer < process_count; ++peer)
        {
            if (peer != rank)
            {
                enqueue(0, rank, peer, MessageType::REQUEST);
            }
        }
        try_enter(0, rank);
    }

    Delivery delivery{};
    bool in_flight = bus.try_start(0, delivery);
    int completed = 0;
    while (in_flight || !exits.empty())
    {
        ModelTime now = in_flight ? delivery.delivered_at : exits.top().first;
        if (in_flight && !exits.empty())
        {
            now = std::min(now, exits.top().first);
        }

        while (!exits.empty() && exits.top().first == now)
        {
            const int rank = exits.top().second;
            exits.pop();
            schedule.push_back({now, EventType::EXIT_CS, rank, {}});
            ++completed;
            for (int peer : processes[rank].exit_cs())
            {
                enqueue(now, rank, peer, MessageType::REPLY);
            }
        }

        if (in_flight && delivery.delivered_at == now)
        {
            const auto &transfer = delivery.transfer;
            const int rank = transfer.destination;
            auto &receiver = processes[rank];
            schedule.push_back({now, EventType::DELIVER, rank, transfer});

            if (transfer.tag == static_cast<int>(MessageType::REQUEST))
            {
                if (receiver.on_request(processes[transfer.source].request_key()) ==
                    ReplyAction::SEND_REPLY)
                {
                    enqueue(now, rank, transfer.source, MessageType::REPLY);
                }
            }
            else
            {
                receiver.on_reply({0, transfer.source});
                try_enter(now, rank);
            }
            in_flight = false;
        }

        if (!in_flight)
        {
            in_flight = bus.try_start(now, delivery);
        }
    }

    if (completed != process_count)
    {
        throw std::logic_error("The bus schedule ended before all processes exited");
    }
    return schedule;
}
