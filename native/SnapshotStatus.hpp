#pragma once

enum class SnapshotStatus {
    Unavailable,
    Busy,
    Unchanged,
    Ok,
};

inline constexpr int kMaxSnapshotAttempts = 8;

inline const char* snapshotStatusName(SnapshotStatus status) {
    switch (status) {
    case SnapshotStatus::Unavailable:
        return "unavailable";
    case SnapshotStatus::Busy:
        return "busy";
    case SnapshotStatus::Unchanged:
        return "unchanged";
    case SnapshotStatus::Ok:
        return "ok";
    }
    return "unavailable";
}
