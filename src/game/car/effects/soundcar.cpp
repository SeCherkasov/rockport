#include "game/sim/cinematic_storage.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/effects/soundcar.h"
#include "core/original_data/shared/objects.h"


// SoundCar, zPhysicsBehaviors.obj.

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

}  // namespace nfs::car

namespace nfs::car {
// 0x006A4040, 45 bytes. While the word at 0x009885C8 is zero, the first
// argument matches +0x5C and the byte at +0x2D is clear, hands the second
// argument to slot +0x28 (thiscall, one word) and answers 1; otherwise 0.
// thiscall, `ret 0x8`.
using Service6a4040Fn = void NFS_THISCALL(void* self, void* argument);

bool NFS_THISCALL Service_6a4040(void* self, int task, void* argument) {
    auto* const soundCar = static_cast<::nfs::car::SoundCar*>(self);
    if (Global<int>(::nfs::sim::CinematicDirectorAddress()) != 0) {
        return false;
    }
    if (task != At<int>(self, 0x5c)) {
        return false;
    }
    if (soundCar->field_2d != 0) {
        return false;
    }
    Slot<Service6a4040Fn>(self, 0x28)(self, argument);
    return true;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a4040, nfs::car::Service_6a4040);
NFS_DIAGNOSTIC_CODE(0x006a4040, nfs::car::Service_6a4040);
