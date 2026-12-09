#pragma once

#include <cstddef>

namespace nfs::runtime {

struct DaylightBoundary {
    int year;
    int yearDay;
    int millisecond;
};

struct LocalTimeZoneData {
    int offsetSeconds;
    int observesDaylight;
    int daylightBiasSeconds;
    unsigned reserved;
    char standardName[64];
    char daylightName[64];
    char* names[2];
    DaylightBoundary start;
    DaylightBoundary end;
};

static_assert(sizeof(DaylightBoundary) == 0xc);
static_assert(offsetof(LocalTimeZoneData, offsetSeconds) == 0x00);
static_assert(offsetof(LocalTimeZoneData, observesDaylight) == 0x04);
static_assert(offsetof(LocalTimeZoneData, daylightBiasSeconds) == 0x08);
static_assert(offsetof(LocalTimeZoneData, standardName) == 0x10);
static_assert(offsetof(LocalTimeZoneData, daylightName) == 0x50);
static_assert(offsetof(LocalTimeZoneData, names) == 0x90);
static_assert(offsetof(LocalTimeZoneData, start) == 0x98);
static_assert(offsetof(LocalTimeZoneData, end) == 0xa4);
static_assert(sizeof(LocalTimeZoneData) == 0xb0);
static_assert(alignof(LocalTimeZoneData) == 4);

namespace time_zone_data {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern LocalTimeZoneData storage;
#endif
}

inline LocalTimeZoneData& LocalTimeZoneStorage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return time_zone_data::storage;
#else
    return *reinterpret_cast<LocalTimeZoneData*>(0x009070b0u);
#endif
}

inline const volatile LocalTimeZoneData& ReadLocalTimeZoneStorage() {
    return LocalTimeZoneStorage();
}

}  // namespace nfs::runtime
