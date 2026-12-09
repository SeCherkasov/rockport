#pragma once

#include <cstddef>

namespace nfs::race {

// Only the bytes read by ApplySavedSettings56DD20 are represented here.
// This is a borrowed prefix of frontend settings records, not their full extent.
struct __attribute__((may_alias)) CustomRaceSettings {
    unsigned char unk_00[4];
    unsigned char lapCount;
    unsigned char reversed;
    unsigned char unk_06;
    unsigned char opponentCount;
    unsigned char difficulty;
    unsigned char unk_09;
    unsigned char trafficLevel;
    unsigned char catchUpEnabled;
    unsigned char copsEnabled;
};
static_assert(offsetof(CustomRaceSettings, lapCount) == 4);
static_assert(offsetof(CustomRaceSettings, reversed) == 5);
static_assert(offsetof(CustomRaceSettings, opponentCount) == 7);
static_assert(offsetof(CustomRaceSettings, difficulty) == 8);
static_assert(offsetof(CustomRaceSettings, unk_09) == 9);
static_assert(offsetof(CustomRaceSettings, trafficLevel) == 0xa);
static_assert(offsetof(CustomRaceSettings, catchUpEnabled) == 0xb);
static_assert(offsetof(CustomRaceSettings, copsEnabled) == 0xc);
static_assert(sizeof(CustomRaceSettings) == 0xd);

}  // namespace nfs::race
