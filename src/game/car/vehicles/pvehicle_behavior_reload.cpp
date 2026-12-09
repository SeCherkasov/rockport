#include "game/car/vehicles/pvehicle.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::hash {
void NFS_THISCALL Step_685240(void* self, void* first, void* second);
}  // namespace nfs::hash

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using ReloadGetFn = void* NFS_THISCALL(void* self);
using ReloadPointFn = const unsigned* NFS_THISCALL(void* self);
using ReloadMatrixFn = void NFS_THISCALL(void* self, void* out);
using ReloadStepFn = void NFS_THISCALL(void* self, void* first,
                                       void* second);

}  // namespace

// Requery the body after copying its position; it may change during the callback.
void PVehicle::CaptureBehaviorPose(void* face, unsigned (&position)[3],
                                   unsigned (&matrix)[16]) {
    void* body = Slot<ReloadGetFn>(face, 0x54)(face);
    const unsigned* const source = Slot<ReloadPointFn>(body, 0x20)(body);
    position[0] = source[0];
    position[1] = source[1];
    position[2] = source[2];
    body = Slot<ReloadGetFn>(face, 0x54)(face);
    Slot<ReloadMatrixFn>(body, 0x40)(body, matrix);
}

// Both raw pose buffers stay in this invocation through behavior publication.
void NFS_THISCALL PVehicle::ReloadBehaviors(void* self) {
    void* const face = static_cast<unsigned char*>(self) + 0x2c;
    unsigned position[3];
    unsigned matrix[0x10];
    CaptureBehaviorPose(face, position, matrix);
    ::nfs::Named<ReloadStepFn>(&::nfs::hash::Step_685240)(self, position, matrix);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006863b0, nfs::car::PVehicle::ReloadBehaviors);
NFS_DIAGNOSTIC_CODE(0x006863b0, nfs::car::PVehicle::ReloadBehaviors);
