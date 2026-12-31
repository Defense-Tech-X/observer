#include "FlightSignalReader.hpp"

#include "AcquireLoad.hpp"

FlightSignalReader::~FlightSignalReader() {
    close();
}

void FlightSignalReader::close() {
    if (header_) {
        UnmapViewOfFile(header_);
        header_ = nullptr;
    }
    if (mapping_) {
        CloseHandle(mapping_);
        mapping_ = nullptr;
    }
}

bool FlightSignalReader::open() {
    close();
    mapping_ = OpenFileMappingW(FILE_MAP_READ, FALSE, kFlightSignalMappingName);
    if (!mapping_) {
        return false;
    }
    header_ = static_cast<const FlightSignalMapping*>(
        MapViewOfFile(mapping_, FILE_MAP_READ, 0, 0, sizeof(FlightSignalMapping)));
    if (!header_) {
        close();
        return false;
    }
    return true;
}

bool FlightSignalReader::read(FlightSignalSnapshot& out) {
    if (!header_ && !open()) {
        return false;
    }
    if (ReadAcquire(header_->magic) != kFlightSignalMagic || ReadAcquire(header_->version) != kFlightSignalVersion) {
        return false;
    }
    out.started = ReadAcquire64(header_->started);
    out.ended = ReadAcquire64(header_->ended);
    out.flightId = ReadAcquire64(header_->flightId);
    return true;
}
