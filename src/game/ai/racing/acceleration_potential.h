#pragma once
#include "game/math/calculation.h"

namespace nfs::ai {
union __attribute__((may_alias)) RacePotentialWord {
    unsigned bits;
    float value;
};
struct __attribute__((may_alias)) RaceNosArguments {
    float speed;
    RacePotentialWord shape;
    float skill;
};
struct __attribute__((may_alias)) RaceAccelerationArguments {
    RacePotentialWord sample;
    float curve;
    RacePotentialWord range;
    RacePotentialWord boost;
};

struct RaceNosSource {
    const volatile float& speedLimit;
    const volatile float& range;
    const volatile float& ratio;
    const volatile float& capacity;
    void* const volatile& engine;
    math::Calculation (*engineCapacity)(void*);
};

math::Calculation PotentialRaceNos(volatile RaceNosArguments& arguments, const RaceNosSource& source);

struct RaceAccelerationSource {
    void* action;
    const volatile float& catchup;
    const volatile float& nosRange;
    math::Calculation (*sample)(void*, unsigned key);
    void** (*players)(void*);
    void** (*playersEnd)(void*, void** begin);
    unsigned (*strengthBits)(void*);
    bool (*raceEnhanced)(void*);
    bool (*driverEnhanced)(void*);
    bool (*hasBody)(void*);
    bool (*bodyActive)(void*);
    void (*acceleration)(void*, float* values);
    bool (*boostKey)(void*, float& key);
    math::Calculation (*boostValue)(void*, float key);
};

math::Calculation PotentialRaceAcceleration(volatile RaceAccelerationArguments& arguments,
                                            const RaceAccelerationSource& source);
} // namespace nfs::ai
