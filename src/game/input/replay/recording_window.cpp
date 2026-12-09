#include "game/input/replay/recording_window.h"
#include "game/time/native_counter.h"
#include <bit>

namespace nfs::replay {
int RecordJoylogData(JoylogBuffer& buffer, RecordingWindow& window,
                     time::CounterCalibration& clock, RecordingIO& io, bool bench,
                     unsigned value, int bits, unsigned channel) {
    const int bytes = std::bit_cast<int>(static_cast<unsigned>(bits) + 7u) >> 3;
    const unsigned half = window.half;
    if (!bench) {
        unsigned& count = window.byteCounts[half];
        count += static_cast<unsigned>(bytes);
        if (std::bit_cast<int>(count) > 0x800) {
            auto belowLimit = [&](unsigned stamp) {
                return time::PerformanceTickerDifference(clock, stamp, io.Ticker()) < 30.0;
            };
            if (belowLimit(window.timestamps[half]) && belowLimit(window.timestamps[window.half])) {
                do {
                    io.Yield();
                } while (belowLimit(window.timestamps[window.half]));
            }
            window.half ^= 1;
            window.byteCounts[window.half] = 0;
            const auto stamp = io.Ticker();
            window.timestamps[window.half] = stamp;
        }
    }
    const JoylogEntry entry{static_cast<int>(channel), bytes, value};
    const unsigned next = buffer.AddEntry(entry, buffer.position);
    const unsigned remaining = next - static_cast<unsigned>(buffer.windowBase);
    buffer.streamEnd = buffer.position = std::bit_cast<int>(next);
    buffer.pending = remaining;
    if (std::bit_cast<int>(0x4000u - remaining) < 0x100 && std::bit_cast<int>(remaining) > 0) {
        io.Write(buffer.path, buffer.data, std::bit_cast<int>(remaining));
        buffer.windowBase = buffer.position;
        buffer.pending = 0;
        return buffer.position;
    }
    return std::bit_cast<int>(next);
}
}
