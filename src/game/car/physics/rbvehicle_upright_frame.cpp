#include "game/car/physics/rbvehicle.h"
#include "game/car/physics/rigidbody_frame.h"
#include "core/hook.h"

namespace nfs::car {
namespace {

template <class Fn>
Fn InterfaceSlot(void* object, unsigned offset) {
    void* const* const table = *reinterpret_cast<void* const* const*>(object);
    return reinterpret_cast<Fn>(table[offset / 4]);
}

using Flag = unsigned char NFS_THISCALL (*)(void*);
using QueryVector = const unsigned* NFS_THISCALL (*)(void*);
using StoreVector = void NFS_THISCALL (*)(void*, unsigned*);
using TransformVector = void NFS_THISCALL (*)(void*, unsigned*, int);

void ReadVector(void* body, unsigned slot, unsigned (&words)[3]) {
    const unsigned* const source = InterfaceSlot<QueryVector>(body, slot)(body);
    words[0] = source[0];
    words[1] = source[1];
    words[2] = source[2];
}

}  // namespace

void NFS_THISCALL RBVehicle::BeginFrameWithUprightPose(RBVehicle* self,
                                                       unsigned integrationWord) {
    void* const firstGate = self->field_138;
    if (InterfaceSlot<Flag>(firstGate, 0x20)(firstGate) == 0) {
        Advance_6a7050(self, integrationWord);
        return;
    }
    void* const link = &self->field_50;
    if (InterfaceSlot<Flag>(link, 0x1c)(link) == 0) {
        Advance_6a7050(self, integrationWord);
        return;
    }
    void* const secondGate = self->field_138;
    if (InterfaceSlot<Flag>(secondGate, 0xbc)(secondGate) != 0) {
        Advance_6a7050(self, integrationWord);
        return;
    }

    void* const body = &self->field_48;
    // Keep the pre-step X/Z, then take the updated height and basis vectors.
    unsigned position[3];
    ReadVector(body, 0x20, position);
    Advance_6a7050(self, integrationWord);

    unsigned forward[3];
    unsigned up[3];
    ReadVector(body, 0x28, forward);
    ReadVector(body, 0x24, up);
    InterfaceSlot<TransformVector>(body, 0xa4)(body, up, 0);
    InterfaceSlot<TransformVector>(body, 0xa4)(body, forward, 0);

    up[0] = 0;
    up[2] = 0;
    forward[1] = 0;
    position[1] = InterfaceSlot<QueryVector>(body, 0x20)(body)[1];

    InterfaceSlot<TransformVector>(body, 0xa0)(body, up, 0);
    InterfaceSlot<TransformVector>(body, 0xa0)(body, forward, 0);
    InterfaceSlot<StoreVector>(body, 0x5c)(body, position);
    InterfaceSlot<StoreVector>(body, 0x64)(body, forward);
    InterfaceSlot<StoreVector>(body, 0x60)(body, up);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a7650, nfs::car::RBVehicle::BeginFrameWithUprightPose);
NFS_DIAGNOSTIC_CODE(0x006a7650, nfs::car::RBVehicle::BeginFrameWithUprightPose);
