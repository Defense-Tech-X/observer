#include "FrameSnapshotReader.hpp"

#include "AcquireLoad.hpp"

#include <cstddef>
#include <cstring>

static_assert(offsetof(SharedFrameHeader, latestSequence) % alignof(uint64_t) == 0);
static_assert(offsetof(SharedFrameHeader, latestSlot) % alignof(uint32_t) == 0);
static_assert(offsetof(FrameSlotHeader, seqlock) % alignof(uint64_t) == 0);
static_assert(offsetof(FrameSlotHeader, sequence) % alignof(uint64_t) == 0);

namespace {

constexpr uint32_t kMaxFramePayloadBytes = 16u * 1024u * 1024u;

}

FrameSnapshotReader::~FrameSnapshotReader() {
    close();
}

void FrameSnapshotReader::close() {
    if (header_) {
        UnmapViewOfFile(header_);
        header_ = nullptr;
    }
    if (mapping_) {
        CloseHandle(mapping_);
        mapping_ = nullptr;
    }
    width_ = 0;
    height_ = 0;
    stride_ = 0;
    payloadBytes_ = 0;
    viewBytes_ = 0;
}

bool FrameSnapshotReader::open() {
    close();

    mapping_ = OpenFileMappingW(FILE_MAP_READ, FALSE, kFrameMappingName);
    if (!mapping_) {
        return false;
    }

    void* view = MapViewOfFile(mapping_, FILE_MAP_READ, 0, 0, 0);
    if (!view) {
        close();
        return false;
    }
    header_ = static_cast<const SharedFrameHeader*>(view);

    MEMORY_BASIC_INFORMATION info{};
    if (VirtualQuery(header_, &info, sizeof(info)) != sizeof(info) || info.RegionSize < sizeof(SharedFrameHeader)) {
        close();
        return false;
    }
    viewBytes_ = info.RegionSize;

    if (!acceptHeader()) {
        close();
        return false;
    }
    return true;
}

bool FrameSnapshotReader::acceptHeader() {
    const uint32_t magic = ReadAcquire(header_->magic);
    const uint32_t version = ReadAcquire(header_->version);
    const uint32_t width = ReadAcquire(header_->width);
    const uint32_t height = ReadAcquire(header_->height);
    const uint32_t stride = ReadAcquire(header_->stride);
    const uint32_t payloadBytes = ReadAcquire(header_->payloadBytes);

    if (magic != kSharedFrameMagic || version != kSharedFrameVersion) {
        return false;
    }
    if (width == 0 || height == 0 || stride != width) {
        return false;
    }
    if (width > kMaxFramePayloadBytes || height > kMaxFramePayloadBytes) {
        return false;
    }
    const uint64_t product = static_cast<uint64_t>(width) * static_cast<uint64_t>(height);
    if (product != payloadBytes || payloadBytes > kMaxFramePayloadBytes) {
        return false;
    }
    if (frameMappingBytes(payloadBytes) > viewBytes_) {
        return false;
    }

    width_ = width;
    height_ = height;
    stride_ = stride;
    payloadBytes_ = payloadBytes;
    return true;
}

const FrameSlotHeader* FrameSnapshotReader::slotAt(uint32_t index) const {
    const auto* base = reinterpret_cast<const uint8_t*>(header_) + sizeof(SharedFrameHeader);
    return reinterpret_cast<const FrameSlotHeader*>(
        base + static_cast<size_t>(index) * frameSlotStride(payloadBytes_));
}

bool FrameSnapshotReader::slotInView(uint32_t index) const {
    const size_t offset = sizeof(SharedFrameHeader) + static_cast<size_t>(index) * frameSlotStride(payloadBytes_);
    const size_t end = offset + sizeof(FrameSlotHeader) + payloadBytes_;
    return end <= viewBytes_;
}

SnapshotStatus FrameSnapshotReader::read(FrameSnapshot& out) {
    if (!header_ && !open()) {
        return SnapshotStatus::Unavailable;
    }

    for (int attempt = 0; attempt < kMaxSnapshotAttempts; ++attempt) {
        const uint64_t seqA = ReadAcquire64(header_->latestSequence);
        if (seqA == 0 || seqA == lastSequence_) {
            return SnapshotStatus::Unchanged;
        }
        const uint32_t slotIndex = ReadAcquire(header_->latestSlot);
        const uint64_t seqB = ReadAcquire64(header_->latestSequence);
        if (seqA != seqB) {
            continue;
        }
        if (slotIndex >= kFrameSlotCount || !slotInView(slotIndex)) {
            continue;
        }

        const FrameSlotHeader* slot = slotAt(slotIndex);
        const uint64_t lock1 = ReadAcquire64(slot->seqlock);
        if ((lock1 & 1ull) != 0) {
            continue;
        }

        const uint64_t sequence = ReadAcquire64(slot->sequence);
        const uint64_t timestamp = ReadAcquire64(slot->captureTimestampUs);
        if (scratch_.size() != payloadBytes_) {
            scratch_.resize(payloadBytes_);
        }
        std::memcpy(scratch_.data(), reinterpret_cast<const uint8_t*>(slot) + sizeof(FrameSlotHeader), payloadBytes_);

        const uint64_t lock2 = ReadAcquire64(slot->seqlock);
        const uint64_t seqC = ReadAcquire64(header_->latestSequence);
        if (lock1 != lock2 || sequence != seqA || seqC != seqA) {
            continue;
        }

        out.sequence = sequence;
        out.captureTimestampUs = timestamp;
        out.width = width_;
        out.height = height_;
        out.stride = stride_;
        out.pixels.swap(scratch_);
        lastSequence_ = sequence;
        return SnapshotStatus::Ok;
    }

    return SnapshotStatus::Busy;
}
