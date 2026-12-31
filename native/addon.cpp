#include "FlightSignalReader.hpp"
#include "FrameSnapshotReader.hpp"
#include "PointsSnapshotReader.hpp"

#include <node_api.h>

namespace {

FrameSnapshotReader gFrame;
PointsSnapshotReader gPoints;
FlightSignalReader gFlight;

bool setUint32(napi_env env, napi_value object, const char* name, uint32_t value) {
    napi_value out = nullptr;
    if (napi_create_uint32(env, value, &out) != napi_ok) {
        return false;
    }
    return napi_set_named_property(env, object, name, out) == napi_ok;
}

bool setDouble(napi_env env, napi_value object, const char* name, double value) {
    napi_value out = nullptr;
    if (napi_create_double(env, value, &out) != napi_ok) {
        return false;
    }
    return napi_set_named_property(env, object, name, out) == napi_ok;
}

napi_value makeStatus(napi_env env, SnapshotStatus status) {
    napi_value object = nullptr;
    if (napi_create_object(env, &object) != napi_ok) {
        napi_throw_error(env, nullptr, "create status object failed");
        return nullptr;
    }
    napi_value text = nullptr;
    if (napi_create_string_utf8(env, snapshotStatusName(status), NAPI_AUTO_LENGTH, &text) != napi_ok ||
        napi_set_named_property(env, object, "status", text) != napi_ok) {
        napi_throw_error(env, nullptr, "set status failed");
        return nullptr;
    }
    return object;
}

napi_value readFrame(napi_env env, napi_callback_info) {
    FrameSnapshot snapshot;
    const SnapshotStatus status = gFrame.read(snapshot);
    napi_value object = makeStatus(env, status);
    if (object == nullptr || status != SnapshotStatus::Ok) {
        return object;
    }

    napi_value pixels = nullptr;
    if (napi_create_buffer_copy(env, snapshot.pixels.size(), snapshot.pixels.data(), nullptr, &pixels) != napi_ok) {
        napi_throw_error(env, nullptr, "copy frame pixels failed");
        return nullptr;
    }
    if (!setDouble(env, object, "sequence", static_cast<double>(snapshot.sequence)) ||
        !setDouble(env, object, "captureTimestampUs", static_cast<double>(snapshot.captureTimestampUs)) ||
        !setUint32(env, object, "width", snapshot.width) ||
        !setUint32(env, object, "height", snapshot.height) ||
        !setUint32(env, object, "stride", snapshot.stride) ||
        napi_set_named_property(env, object, "pixels", pixels) != napi_ok) {
        napi_throw_error(env, nullptr, "set frame snapshot failed");
        return nullptr;
    }
    return object;
}

napi_value readPoints(napi_env env, napi_callback_info) {
    PointsSnapshot snapshot;
    const SnapshotStatus status = gPoints.read(snapshot);
    napi_value object = makeStatus(env, status);
    if (object == nullptr || status != SnapshotStatus::Ok) {
        return object;
    }

    const size_t bytes = snapshot.points.size() * sizeof(TrackedPoint);
    const TrackedPoint empty{};
    const void* data = bytes == 0 ? static_cast<const void*>(&empty) : snapshot.points.data();
    napi_value coordinates = nullptr;
    if (napi_create_buffer_copy(env, bytes, data, nullptr, &coordinates) != napi_ok) {
        napi_throw_error(env, nullptr, "copy point coordinates failed");
        return nullptr;
    }
    if (!setDouble(env, object, "sequence", static_cast<double>(snapshot.sequence)) ||
        !setDouble(env, object, "captureTimestampUs", static_cast<double>(snapshot.captureTimestampUs)) ||
        !setUint32(env, object, "count", snapshot.count) ||
        !setUint32(env, object, "matrixWidth", snapshot.matrixWidth) ||
        !setUint32(env, object, "matrixHeight", snapshot.matrixHeight) ||
        napi_set_named_property(env, object, "points", coordinates) != napi_ok) {
        napi_throw_error(env, nullptr, "set points snapshot failed");
        return nullptr;
    }
    return object;
}

napi_value readFlightSignal(napi_env env, napi_callback_info) {
    FlightSignalSnapshot snapshot;
    const SnapshotStatus status = gFlight.read(snapshot) ? SnapshotStatus::Ok : SnapshotStatus::Unavailable;
    napi_value object = makeStatus(env, status);
    if (object == nullptr || status != SnapshotStatus::Ok) {
        return object;
    }
    if (!setDouble(env, object, "flightId", static_cast<double>(snapshot.flightId)) ||
        !setDouble(env, object, "started", static_cast<double>(snapshot.started)) ||
        !setDouble(env, object, "ended", static_cast<double>(snapshot.ended))) {
        napi_throw_error(env, nullptr, "set flight signal failed");
        return nullptr;
    }
    return object;
}

napi_value closeReaders(napi_env env, napi_callback_info) {
    gFrame.close();
    gPoints.close();
    gFlight.close();
    napi_value undefinedValue = nullptr;
    napi_get_undefined(env, &undefinedValue);
    return undefinedValue;
}

void cleanup(void*) {
    gFrame.close();
    gPoints.close();
    gFlight.close();
}

napi_value exportFunction(napi_env env, napi_value exports, const char* name, napi_callback callback) {
    napi_value fn = nullptr;
    if (napi_create_function(env, name, NAPI_AUTO_LENGTH, callback, nullptr, &fn) != napi_ok ||
        napi_set_named_property(env, exports, name, fn) != napi_ok) {
        napi_throw_error(env, nullptr, "export function failed");
        return nullptr;
    }
    return exports;
}

}  // namespace

napi_value init(napi_env env, napi_value exports) {
    napi_add_env_cleanup_hook(env, cleanup, nullptr);
    if (exportFunction(env, exports, "readFrame", readFrame) == nullptr) {
        return nullptr;
    }
    if (exportFunction(env, exports, "readPoints", readPoints) == nullptr) {
        return nullptr;
    }
    if (exportFunction(env, exports, "readFlightSignal", readFlightSignal) == nullptr) {
        return nullptr;
    }
    if (exportFunction(env, exports, "close", closeReaders) == nullptr) {
        return nullptr;
    }
    return exports;
}

NAPI_MODULE(NODE_GYP_MODULE_NAME, init)
