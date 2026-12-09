#pragma once
#include "game/race/parameters/packed_race_record.h"

namespace nfs::race {
struct RaceTypeAttributes {
    virtual ~RaceTypeAttributes() = default;
    virtual const char* ReadName() = 0;
};
struct RaceTypeView {
    const PackedRaceRecord* record;
    RaceTypeAttributes* attributes;
    int RaceType() const;
};
} // namespace nfs::race
