#pragma once

#include "game/world/parameters/parameteraccessor.h"

namespace nfs::world {

struct WeatherBlendSlot {
    ParameterAccessor parameters;
    void* field1c;
    int field20;
    float field24;
    float field28;
    unsigned field2c;
};

// SceneView indices 1 and 2 select the two player records in each bank.
struct WeatherParameterStorage {
    WeatherBlendSlot wind[2];
    WeatherBlendSlot normalFog[2];
    WeatherBlendSlot rainFog[2];
    ParameterAccessor fogBlendDistance[2];
};

static_assert(sizeof(ParameterAccessor) == 0x1c);
static_assert(sizeof(WeatherBlendSlot) == 0x30);
static_assert(offsetof(WeatherBlendSlot, parameters) == 0);
static_assert(offsetof(WeatherBlendSlot, field1c) == 0x1c);
static_assert(offsetof(WeatherBlendSlot, field2c) == 0x2c);
static_assert(offsetof(WeatherParameterStorage, wind) == 0);
static_assert(offsetof(WeatherParameterStorage, normalFog) == 0x60);
static_assert(offsetof(WeatherParameterStorage, rainFog) == 0xc0);
static_assert(offsetof(WeatherParameterStorage, fogBlendDistance) == 0x120);
static_assert(sizeof(WeatherParameterStorage) == 0x158);
static_assert(alignof(WeatherParameterStorage) == 4);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern WeatherParameterStorage weatherParameterStorage;
#endif

inline WeatherParameterStorage& WeatherParameterSlots() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return weatherParameterStorage;
#else
    return *reinterpret_cast<WeatherParameterStorage*>(0x00905800u);
#endif
}

}  // namespace nfs::world
