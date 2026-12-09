#pragma once
#include <cstddef>

namespace nfs::runtime {
// The game timestamp layout is independent of the host C library's time types.
struct __attribute__((may_alias)) WallClockRecord {
    unsigned seconds;
    unsigned short milliseconds;
    short timezoneMinutes;
    short daylight;
};
static_assert(sizeof(WallClockRecord) == 12);
static_assert(offsetof(WallClockRecord, milliseconds) == 4);
static_assert(offsetof(WallClockRecord, timezoneMinutes) == 6);
static_assert(offsetof(WallClockRecord, daylight) == 8);

class WallClock final {
public:
    static void Read(WallClockRecord* output);
private:
    static void ReadIncoming(WallClockRecord* const volatile* outputCell);
};
} // namespace nfs::runtime
