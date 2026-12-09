#pragma once

#include "game/car/parts/drawvehicle_part.h"

namespace nfs::car {

struct DrawVehicleTriggerCreationEntries;

// Borrowed interface at DrawVehicle_Part+0x94, installed by its constructor.
// The trigger at interface+0x0C aliases the part's pooledRecord at +0xA0.
// Only this readable prefix is described; it is not a separately allocated object.
struct __attribute__((may_alias)) DrawVehicle_Part::TriggerInterface final {
    unsigned char unk_00[0x0c];
    void* volatile trigger;

    static void NFS_THISCALL Create(TriggerInterface*, void* argument,
                                   unsigned char enabled);

private:
    friend struct DrawVehicleTriggerCreationEntries;
    void Build(void* argument);
    void DisableWhenRequested(const volatile unsigned char* enabled);
};

static_assert(offsetof(DrawVehicle_Part::TriggerInterface, trigger) == 0x0c);
static_assert(offsetof(DrawVehicle_Part, registrationTable) +
              offsetof(DrawVehicle_Part::TriggerInterface, trigger) ==
              offsetof(DrawVehicle_Part, pooledRecord));

}  // namespace nfs::car
