#pragma once

#include "SnapshotStatus.hpp"
#include "common/SharedFrame.hpp"

#include <cstdint>
#include <vector>

#include <windows.h>

struct FrameSnapshot {
    uint64_t sequence = 0;
    uint64_t captureTimestampUs = 0;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t stride = 0;
    std::vector<uint8_t> pixels;
};

class FrameSnapshotReader {
public:
    FrameSnapshotReader() = default;
    ~FrameSnapshotReader();

    FrameSnapshotReader(const FrameSnapshotReader&) = delete;
    FrameSnapshotReader& operator=(const FrameSnapshotReader&) = delete;

    SnapshotStatus read(FrameSnapshot& out);
    void close();

private:
    bool open();
    bool acceptHeader();
    const FrameSlotHeader* slotAt(uint32_t index) const;
    bool slotInView(uint32_t index) const;

    HANDLE mapping_ = nullptr;
    const SharedFrameHeader* header_ = nullptr;
    uint32_t width_ = 0;
    uint32_t height_ = 0;
    uint32_t stride_ = 0;
    uint32_t payloadBytes_ = 0;
    size_t viewBytes_ = 0;
    uint64_t lastSequence_ = 0;
    std::vector<uint8_t> scratch_;
};
