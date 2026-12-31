#pragma once

#include "common/FlightSignal.hpp"

#include <cstdint>

#include <windows.h>

struct FlightSignalSnapshot {
    uint64_t flightId = 0;
    uint64_t started = 0;
    uint64_t ended = 0;
};

// Read-only view of Local\FlightSignal.v1. Holding the view keeps the counters alive
// between calibrate runs, so a reader that opened once sees every later flight.
class FlightSignalReader {
public:
    FlightSignalReader() = default;
    ~FlightSignalReader();

    FlightSignalReader(const FlightSignalReader&) = delete;
    FlightSignalReader& operator=(const FlightSignalReader&) = delete;

    // False while no calibrate has created the mapping yet.
    bool read(FlightSignalSnapshot& out);
    void close();

private:
    bool open();

    HANDLE mapping_ = nullptr;
    const FlightSignalMapping* header_ = nullptr;
};
