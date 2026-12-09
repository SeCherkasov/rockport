#pragma once

#include <cstddef>

namespace nfs::runtime {

struct SystemTimeZoneDate {
    unsigned short year;
    unsigned short month;
    unsigned short weekday;
    unsigned short day;
    unsigned short hour;
    unsigned short minute;
    unsigned short second;
    unsigned short millisecond;
};

// The platform writes this record through GetTimeZoneInformation.
struct SystemTimeZoneInformation {
    unsigned bias;
    unsigned short standardName[32];
    SystemTimeZoneDate standardDate;
    unsigned standardBias;
    unsigned short daylightName[32];
    SystemTimeZoneDate daylightDate;
    unsigned daylightBias;
};

struct SystemTimeZoneState {
    SystemTimeZoneInformation information;
    volatile unsigned hasRules;
};

static_assert(sizeof(SystemTimeZoneDate) == 0x10);
static_assert(offsetof(SystemTimeZoneDate, month) == 0x02);
static_assert(offsetof(SystemTimeZoneDate, millisecond) == 0x0e);
static_assert(offsetof(SystemTimeZoneInformation, standardName) == 0x04);
static_assert(offsetof(SystemTimeZoneInformation, standardDate) == 0x44);
static_assert(offsetof(SystemTimeZoneInformation, standardBias) == 0x54);
static_assert(offsetof(SystemTimeZoneInformation, daylightName) == 0x58);
static_assert(offsetof(SystemTimeZoneInformation, daylightDate) == 0x98);
static_assert(offsetof(SystemTimeZoneInformation, daylightBias) == 0xa8);
static_assert(sizeof(SystemTimeZoneInformation) == 0xac);
static_assert(alignof(SystemTimeZoneInformation) == 4);
static_assert(offsetof(SystemTimeZoneState, hasRules) == 0xac);
static_assert(sizeof(SystemTimeZoneState) == 0xb0);

SystemTimeZoneState& SystemTimeZoneStorage();

} // namespace nfs::runtime
