#pragma once

#include "bus.hpp"

enum class EventType
{
    DELIVER,
    ENTER_CS,
    EXIT_CS
};

struct ModelEvent
{
    ModelTime time;
    EventType type;
    int rank;
    Transfer transfer;
};

std::vector<ModelEvent> build_schedule(SharedBus &bus, int process_count);
