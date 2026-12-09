#pragma once
#include "game/input/replay/joylog_buffer.h"
#include "game/time/counter_calibration.h"

namespace nfs::replay {
struct RecordingWindow {
    unsigned byteCounts[2], timestamps[2], half;
};
struct RecordingIO {
    virtual unsigned Ticker() = 0;
    virtual void Yield() = 0;
    virtual void Write(const char*, const unsigned char*, int) = 0;
};
int RecordJoylogData(JoylogBuffer&, RecordingWindow&, time::CounterCalibration&,
                     RecordingIO&, bool bench, unsigned value, int bits, unsigned channel);
}
