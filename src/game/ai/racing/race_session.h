#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::ai {
struct AIVehicleRacecar;

// Only the race-setup fields observed by PrepareForRace are named here.
struct __attribute__((may_alias)) RaceSessionParameters {
    unsigned char unk_00[0x0c];
    unsigned driverSetting;
    unsigned char driverData[0x0c];
    float scale;
    unsigned char flags;
};
static_assert(offsetof(RaceSessionParameters,driverSetting)==0x0c);
static_assert(offsetof(RaceSessionParameters,driverData)==0x10);
static_assert(offsetof(RaceSessionParameters,scale)==0x1c);
static_assert(offsetof(RaceSessionParameters,flags)==0x20);

// A borrowed operation on the IRacer interface at vehicle+7C4. The mutable
// incoming word is shared with native callbacks and later reused for scale,
// goal, or the final tail-call flag; it is not a private argument copy.
class RaceSession {
public:
    RaceSession(AIVehicleRacecar& vehicle, volatile unsigned& incoming)
        : vehicle_(vehicle), incoming_(incoming) {}
    void* Prepare();
    unsigned Start();
private:
    void ResetAttachment();
    void PrepareDriver(void* driver, const volatile RaceSessionParameters& parameters);
    void PrepareComponents(const volatile RaceSessionParameters& parameters);
    void BeginGoal();
    void ResetComponents();
    unsigned StartNavigator(void* ports, unsigned heldMode);
    AIVehicleRacecar& vehicle_;
    volatile unsigned& incoming_;
};

unsigned NFS_THISCALL PrepareRaceSession(void* racer, void* parameters);
unsigned NFS_THISCALL StartRaceSession(void* racer, unsigned mode);
} // namespace nfs::ai
