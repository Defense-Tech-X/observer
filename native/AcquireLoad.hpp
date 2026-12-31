#pragma once

#include <atomic>
#include <cstdint>

// Windows x64 / MSVC: an acquire load of a naturally aligned field.
// This is a plain load plus an acquire barrier, not a compare-exchange.
// A seqlock payload copy bracketed by these loads is a platform guarantee, not portable ISO C++.

inline uint32_t ReadAcquire(const uint32_t& location) {
    return std::atomic_ref<uint32_t>(const_cast<uint32_t&>(location)).load(std::memory_order_acquire);
}

inline uint64_t ReadAcquire64(const uint64_t& location) {
    return std::atomic_ref<uint64_t>(const_cast<uint64_t&>(location)).load(std::memory_order_acquire);
}
