#include "game/physics/broadphase/sweep.h"
#include "game/car/physics/body_registry.h"
#include "game/car/render/draw_car_factories.h"
#include "game/input/player/input_player.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/car/physics/rbvehicle.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/attrib/instances/attrib.h"
#include "game/car/damage/damagevehicle.h"
#include "game/car/physics/rigidbody.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sim {
}  // namespace nfs::sim


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
void NFS_THISCALL ClearNodes_6b0b80(void* self);
}  // namespace nfs::car
namespace nfs::stl {
void NFS_THISCALL ClearDestroying_6b0b00(void* self);
void NFS_THISCALL ListClear_6a62a0(void* self);
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::world {
void WCollider_Destroy(void* record);
}  // namespace nfs::world


// Assign, Construct, Destroy, Destruct and others, zPhysicsBehaviors.obj.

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

}  // namespace

// 0x006B6390, 52 bytes. Length of the vector slot +0x24 returns:
// (x*x + y*y) + z*z rounded to float (fstp at 0x006B63AE) and handed to
// 0x005C5E80 (cdecl `fld; fsqrt; ret`), whose st(0) is the answer.
// thiscall, bare `ret`, wide return.
using Speed6b6390VectorFn = const float* NFS_THISCALL(void* self);
using Speed6b6390SqrtFn = long double(float value);

long double NFS_THISCALL Speed_6b6390(void* self) {
    const float* const v = Slot<Speed6b6390VectorFn>(self, 0x24)(self);
    const long double z = v[2];
    const long double y = v[1];
    const long double x = v[0];
    volatile float slot = static_cast<float>(x * x + y * y + z * z);
    return ::nfs::Named<::nfs::math::SquareRootRawFn>(&::nfs::math::SquareRootRaw)(slot);
}

}  // namespace nfs::car


namespace nfs::car {
// 0x006B69B0, 46 bytes. Constructor: the base 0x006B6790 (thiscall,
// `ret 0x4`) with the argument, then the four vtables 0x008AC754 (+0x0),
// 0x008AC74C (+0x8), 0x008AC708 (+0x48) and 0x008AC6F0 (+0x74).
// thiscall, `ret 0x4`, answers this.


}  // namespace nfs::car

namespace nfs::car {
// 0x006B7470, 39 bytes. Services the performance car
// (DrawPerformanceCarStorage::Service 0x006B7360, thiscall on this, `ret 0x4`),
// then, with an object at +0xC4, stores its slot 0x4 answer (thiscall, no
// words, a byte) at +0x72 of the argument. thiscall, `ret 0x4`.
using Service6b7470SlotFn = unsigned char NFS_THISCALL(void* self);

void NFS_THISCALL Service_6b7470(void* self, void* out) {
    DrawPerformanceCarStorage::Service(
        static_cast<DrawPerformanceCarStorage*>(self),
        static_cast<CarServicePacket*>(out));
    void* const object = At<void*>(self, 0xc4);
    if (object != nullptr) {
        At<unsigned char>(out, 0x72) =
            Slot<Service6b7470SlotFn>(object, 0x4)(object);
    }
}

}  // namespace nfs::car

namespace nfs::car {
// 0x006B7FE0, 76 bytes. Stores the two words at +0x44/+0x48; before that,
// when +0x74 is set and the object at +0x64 answers slot +0x10 true, the
// interface 0x004039E0 found in [[+0x74]+0x4] (_IList::Find 0x005D59F0,
// thiscall, `ret 0x4`) is told both words through its slot +0x10.
// thiscall, `ret 0x8`.
using Assign6b7fe0ReadyFn = bool NFS_THISCALL(void* self);
using Assign6b7fe0FindFn = void* NFS_THISCALL(void* list, unsigned id);
using Assign6b7fe0NotifyFn = void NFS_THISCALL(void* self, unsigned first,
                                               unsigned second);

void NFS_THISCALL Assign_6b7fe0(void* self, unsigned first,
                                unsigned second) {
    if (At<void*>(self, 0x74) != nullptr) {
        void* const owner = static_cast<unsigned char*>(self) + 0x64;
        if (Slot<Assign6b7fe0ReadyFn>(owner, 0x10)(owner)) {
            void* const found = ::nfs::Named<Assign6b7fe0FindFn>(&::nfs::stl::SortedFindValue8)(
                At<void*>(At<void*>(self, 0x74),
                          0x4), CodeAddress(0x004039e0u));
            if (found != nullptr) {
                Slot<Assign6b7fe0NotifyFn>(found, 0x10)(found, first,
                                                        second);
            }
        }
    }
    At<unsigned>(self, 0x44) = first;
    At<unsigned>(self, 0x48) = second;
}

}  // namespace nfs::car

namespace nfs::car {
namespace {

}  // namespace
using VectorFreeFn = void NFS_THISCALL(void* self, void* block,
                                       unsigned size, const char* name);

}  // namespace nfs::car

namespace nfs::car {


}  // namespace nfs::car

namespace nfs::car {

}  // namespace nfs::car

namespace nfs::car {


}  // namespace nfs::car

NFS_BIND_CODE(0x006b6390, nfs::car::Speed_6b6390);
NFS_DIAGNOSTIC_CODE(0x006b6390, nfs::car::Speed_6b6390);


NFS_BIND_CODE(0x006b7470, nfs::car::Service_6b7470);
NFS_DIAGNOSTIC_CODE(0x006b7470, nfs::car::Service_6b7470);
NFS_BIND_CODE(0x006b7fe0, nfs::car::Assign_6b7fe0);
NFS_DIAGNOSTIC_CODE(0x006b7fe0, nfs::car::Assign_6b7fe0);
