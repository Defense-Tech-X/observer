#include "PointsSnapshotReader.hpp"

#include "AcquireLoad.hpp"

#include <cstddef>
#include <cstring>

static_assert(offsetof(SharedPointsHeader, latestSequence) % alignof(uint64_t) == 0);
static_assert(offsetof(SharedPointsHeader, latestSlot) % alignof(uint32_t) == 0);
static_assert(offsetof(SharedPointsHeader, slots) % alignof(uint64_t) == 0);
static_assert(offsetof(PointSlot, seqlock) % alignof(uint64_t) == 0);
static_assert(offsetof(PointSlot, sequence) % alignof(uint64_t) == 0);
static_assert(offsetof(PointSlot, count) % alignof(uint32_t) == 0);

PointsSnapshotReader::~PointsSnapshotReader() {
    close();
}

void PointsSnapshotReader::close() {
    if (header_) {
        UnmapViewOfFile(header_);
        header_ = nullptr;
    }
    if (mapping_) {
        CloseHandle(mapping_);
        mapping_ = nullptr;
    }
    viewBytes_ = 0;
}

bool PointsSnapshotReader::open() {
    close();

    mapping_ = OpenFileMappingW(FILE_MAP_READ, FALSE, kPointsMappingName);
    if (!mapping_) {
        return false;
    }

    void* view = MapViewOfFile(mapping_, FILE_MAP_READ, 0, 0, 0);
    if (!view) {
        close();
        return false;
    }
    header_ = static_cast<const SharedPointsHeader*>(view);

    MEMORY_BASIC_INFORMATION info{};
    if (VirtualQuery(header_, &info, sizeof(info)) != sizeof(info) ||
        info.RegionSize < sizeof(SharedPointsHeader)) {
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

bool PointsSnapshotReader::acceptHeader() {
    const uint32_t magic = ReadAcquire(header_->magic);
    const uint32_t version = ReadAcquire(header_->version);
    const uint32_t maxPoints = ReadAcquire(header_->maxPoints);
    if (magic != kSharedPointsMagic || version != kSharedPointsVersion) {
        return false;
    }
    if (maxPoints != kMaxTrackedPoints) {
        return false;
    }
    return viewBytes_ >= sizeof(SharedPointsHeader);
}

SnapshotStatus PointsSnapshotReader::read(PointsSnapshot& out) {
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
        if (slotIndex >= kPointSlotCount) {
            continue;
        }

        const PointSlot& slot = header_->slots[slotIndex];
        const uint64_t lock1 = ReadAcquire64(slot.seqlock);
        if ((lock1 & 1ull) != 0) {
            continue;
        }

        const uint64_t sequence = ReadAcquire64(slot.sequence);
        const uint64_t timestamp = ReadAcquire64(slot.captureTimestampUs);
        const uint32_t count = ReadAcquire(slot.count);
        if (count > kMaxTrackedPoints) {
            continue;
        }
        scratch_.resize(count);
        if (count > 0) {
            std::memcpy(scratch_.data(), slot.points, sizeof(TrackedPoint) * count);
        }

        const uint64_t lock2 = ReadAcquire64(slot.seqlock);
        const uint64_t seqC = ReadAcquire64(header_->latestSequence);
        if (lock1 != lock2 || sequence != seqA || seqC != seqA) {
            continue;
        }

        out.sequence = sequence;
        out.captureTimestampUs = timestamp;
        out.count = count;
        out.matrixWidth = ReadAcquire(header_->matrixWidth);
        out.matrixHeight = ReadAcquire(header_->matrixHeight);
        out.points.swap(scratch_);
        lastSequence_ = sequence;
        return SnapshotStatus::Ok;
    }

    return SnapshotStatus::Busy;
}
