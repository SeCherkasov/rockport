#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// ApplyScaled, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0069AAA0, 96 bytes. When bit 3 of byte +0x1E of the record behind
// +0x18 is set, divides the vector argument by the answer of slot +0x18
// (1.0 over it, wide, then three rounded products) and hands it with the
// time step (0x006E8DA0) to slot +0x9C (thiscall, vector and float).
// Thiscall, `ret 0x4`.
using Impulse69aaa0MassFn = long double NFS_THISCALL(void* self);
using Impulse69aaa0ApplyFn = void NFS_THISCALL(void* self, float* vector,
                                               float step);

void NFS_THISCALL ApplyScaled_69aaa0(void* self, const float* vector) {
    if ((At<unsigned char>(At<void*>(At<void*>(self, 0x18), 0), 0x1e) &
         8u) == 0) {
        return;
    }
    const long double inverse =
        static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) /
        Slot<Impulse69aaa0MassFn>(self, 0x18)(self);
    float scaled[3];
    scaled[0] = static_cast<float>(inverse * vector[0]);
    scaled[1] = static_cast<float>(inverse * vector[1]);
    scaled[2] = static_cast<float>(inverse * vector[2]);
    const float step = sim::SimulationClock::StepSeconds();
    Slot<Impulse69aaa0ApplyFn>(self, 0x9c)(self, scaled, step);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0069aaa0, nfs::car::ApplyScaled_69aaa0);
NFS_DIAGNOSTIC_CODE(0x0069aaa0, nfs::car::ApplyScaled_69aaa0);
