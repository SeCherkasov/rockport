#include "game/file/archives/streaming_metrics.h"
#include "game/math/precision_arithmetic.h"
#include "game/time/ticker_span.h"
#include <cstring>
namespace nfs::file {
namespace {
math::Calculation Load(float value) {
    volatile math::Calculation loaded = value;
    return loaded;
}
template<class Real>
math::Calculation Sum(math::Calculation a, math::Calculation b) {
    const auto result = math::RoundCalculation<Real>(a + b);
#if defined(__x86_64__)
    const auto bitsA = std::bit_cast<std::uint64_t>(a);
    const auto bitsB = std::bit_cast<std::uint64_t>(b);
    if ((bitsA & 0x7fffffffffffffffull) > 0x7ff0000000000000ull &&
        (bitsB & 0x7fffffffffffffffull) > 0x7ff0000000000000ull) {
        const auto payloadA = bitsA & 0x000fffffffffffffull;
        const auto payloadB = bitsB & 0x000fffffffffffffull;
        auto selected = payloadA > payloadB ? bitsA : bitsB;
        if (payloadA == payloadB) selected = bitsA < bitsB ? bitsA : bitsB;
        return std::bit_cast<double>(selected | 0x0008000000000000ull);
    }
#endif
    return result;
}
template<class Real>
math::Calculation AddBytes(int value, float total) {
#if defined(__x86_64__)
    if constexpr (std::is_same_v<Real, float>) {
        const unsigned bits = std::bit_cast<unsigned>(total);
        const unsigned encoded = (bits >> 23) & 255u;
        const int exponent = encoded ? int(encoded) - 150 : -149;
        std::int64_t significand = (bits & 0x7fffffu) | (encoded ? 0x800000u : 0u);
        if (bits >> 31) significand = -significand;
        if (encoded != 255 && significand != 0) {
            std::int64_t exact;
            bool combined = false;
            if (exponent >= 0 && exponent <= 32) {
                exact = std::int64_t(value) + significand * (std::int64_t(1) << exponent);
                combined = true;
            } else if (exponent < 0) {
                const auto magnitude = static_cast<unsigned>(value < 0 ? -std::int64_t(value) : value);
                if (-exponent <= 62 - int(std::bit_width(magnitude))) {
                    exact = std::int64_t(value) * (std::int64_t(1) << -exponent) + significand;
                    combined = true;
                }
            }
            if (combined && exact != 0) {
                // FILD preserves all 32 bits until FADD. Convert the exact
                // integer sum once; binary64 first can create a PC24 tie.
                volatile float rounded = static_cast<float>(exact);
                return exponent < 0 ? math::NativeLdexp(double(rounded), exponent) : double(rounded);
            }
            if (!combined && exponent < 0 && value != 0 && (_mm_getcsr() & 0x6000u) == 0) {
                const float nearest = static_cast<float>(value);
                const auto integer = static_cast<std::int64_t>(nearest);
                if (integer != value) {
                    const unsigned word = std::bit_cast<unsigned>(nearest);
                    const bool upward = value > integer;
                    const unsigned adjacent = word + (upward == (nearest > 0) ? 1u : ~0u);
                    const auto other = static_cast<std::int64_t>(std::bit_cast<float>(adjacent));
                    if ((std::int64_t(value) - integer) * 2 == other - integer) {
                        // A nonzero tiny addend decides an exact integer tie.
                        return ((total > 0) == upward) ? std::bit_cast<float>(adjacent) : nearest;
                    }
                }
            }
        }
    }
#endif
    return math::RoundCalculation<Real>(math::Calculation(value) + total);
}
}
void RecordSolidLookup(volatile float& total, math::Calculation elapsed) {
    using Word = unsigned __attribute__((may_alias));
    const unsigned bits = *reinterpret_cast<const volatile Word*>(&total);
    math::WithPrecision([&]<class Real>() {
        auto sum = Sum<Real>(elapsed, Load(std::bit_cast<float>(bits)));
        // 5019B1 adds a memory operand to the already loaded elapsed value.
        // A memory SNaN loses to that quiet register NaN.
        if ((bits & 0x7fffffffu) > 0x7f800000u && !(bits & 0x400000u) && elapsed != elapsed)
            sum = elapsed;
        total = math::StoreCalculation32(sum);
    });
}
void RecordSolidOperation(SolidOperationMetrics metrics, math::Calculation elapsed, bool detach) {
    math::WithPrecision([&]<class Real>() {
        const float peak = metrics.peak;
        const auto selected = peak > elapsed ? math::Calculation(detach ? metrics.peak : peak) : elapsed;
        const unsigned count = metrics.calls;
        metrics.peak = math::StoreCalculation32(selected);
        const auto sum = Sum<Real>(Load(metrics.total), elapsed);
        metrics.calls = count + 1;
        metrics.total = math::StoreCalculation32(sum);
        const math::Calculation left = Load(metrics.otherTotal);
        const math::Calculation right = Load(metrics.total);
        metrics.combined = math::StoreCalculation32(Sum<Real>(left, right));
    });
}
void RecordChunkRelocation(volatile float& totalSeconds, volatile float& totalBytes,
                           math::Calculation seconds, const volatile int& bytes) {
    math::WithPrecision([&]<class Real>() {
        totalSeconds = math::StoreCalculation32(Sum<Real>(Load(totalSeconds), seconds));
        const int count = bytes;
        const float previous = totalBytes;
        totalBytes = math::StoreCalculation32(AddBytes<Real>(count, previous));
    });
}
void RelocateStreamedChunks(unsigned char* chunks, const volatile int& bytes,
    const volatile int& distance, unsigned context, volatile float& totalSeconds,
    volatile float& totalBytes, ChunkRelocationServices& services) {
    const int heldBytes = bytes;
    services.Unload(chunks, static_cast<unsigned>(heldBytes), context);
    const unsigned started = services.Now();
    auto* const moved = chunks + distance;
    std::memmove(moved, chunks, static_cast<unsigned>(heldBytes));
    const unsigned ended = services.Now();
    math::Calculation seconds = 0;
    if (services.Scale() == 0) services.Initialize();
    else seconds = math::WithPrecision([&]<class Real>() {
        return time::ScaledTickerSpan<Real>(started, ended, services.Scale());
    });
    RecordChunkRelocation(totalSeconds, totalBytes, seconds, bytes);
    services.Load(moved, static_cast<unsigned>(heldBytes), context);
}
}
