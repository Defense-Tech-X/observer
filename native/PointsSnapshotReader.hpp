#pragma once

#include "SnapshotStatus.hpp"
#include "common/SharedPoints.hpp"

#include <cstdint>
#include <vector>

#include <windows.h>

struct PointsSnapshot {
    uint64_t sequence = 0;
    uint64_t captureTimestampUs = 0;
    uint32_t count = 0;
    uint32_t matrixWidth = 0;
    uint32_t matrixHeight = 0;
    std::vector<TrackedPoint> points;
};

class PointsSnapshotReader {
public:
    PointsSnapshotReader() = default;
    ~PointsSnapshotReader();

    PointsSnapshotReader(const PointsSnapshotReader&) = delete;
    PointsSnapshotReader& operator=(const PointsSnapshotReader&) = delete;

    SnapshotStatus read(PointsSnapshot& out);
    void close();

private:
    bool open();
    bool acceptHeader();

    HANDLE mapping_ = nullptr;
    const SharedPointsHeader* header_ = nullptr;
    size_t viewBytes_ = 0;
    uint64_t lastSequence_ = 0;
    std::vector<TrackedPoint> scratch_;
};
