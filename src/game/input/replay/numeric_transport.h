#pragma once
#include "game/input/bindings/cursor_numeric.h"
#include <bit>

namespace nfs::replay {
// The bit stream owns its buffers and playback/recording state. Floating point
// replies pass through raw words so a discarded signaling NaN is never loaded.
struct NumericStream {
    virtual bool Playing() = 0;
    virtual bool Recording() = 0;
    virtual unsigned Read(unsigned bits, unsigned channel) = 0;
    virtual void Record(unsigned value, unsigned bits, unsigned channel) = 0;
};
class NumericTransport final : public input::CursorReplay {
public:
    explicit NumericTransport(NumericStream& stream) : stream_(stream) {}
    bool Playing() override { return stream_.Playing(); }
    unsigned Exchange(unsigned value, unsigned bits, unsigned channel) override {
        if (stream_.Playing()) value = stream_.Read(bits, channel);
        // The recording owner handles its inactive state, matching Exchange.
        stream_.Record(value, bits, channel);
        return value;
    }
    float ExchangeFloatBits(unsigned valueBits, unsigned channel) {
        if (stream_.Playing()) valueBits = stream_.Read(32, channel);
        if (stream_.Recording()) stream_.Record(valueBits, 32, channel);
        return std::bit_cast<float>(valueBits);
    }
private:
    NumericStream& stream_;
};
} // namespace nfs::replay
