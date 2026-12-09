#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/suspension/suspensionracer.h"
#include "core/original_data/shared/objects.h"

// Wheel ride height, including the optional owner-part adjustment.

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

// 0x0068E530, 61 bytes. SuspensionRacer ride height of a wheel: the
// float at +0x18 of the table [this+0x2C], indexed by wheel/2 (`shr`),
// times the factor at 0x008A9388, rounded into the argument slot
// (`fstp` at 0x0068E548); the owner object at this-4 is asked through
// its vtable slot +0xCC (thiscall, no stack words) for a part, and when
// there is one its +0xC times the same factor is added to the rounded
// height, left wide in st(0). Thiscall, `ret 0x4` (vtable 0x008ABAC0
// slot 27).
using Height68e530PartFn = void* NFS_THISCALL(void* self);

long double NFS_THISCALL SuspensionRacer::RideHeight(void* self, unsigned wheel) {
    // `self` is the part at +0x4C of the ::nfs::car::SuspensionRacer.
    auto* const racer = reinterpret_cast<::nfs::car::SuspensionRacer*>(
        static_cast<unsigned char*>(self) - 0x4c);
    const float* const table = racer->field_78;
    volatile float height = static_cast<long double>(table[(wheel >> 1) + 6]) *
                            NFS_OBJ(rdata_008A9388);
    void* const owner = racer->field_48;
    void* const part = Slot<Height68e530PartFn>(owner, 0xcc)(owner);
    if (part == nullptr) {
        return height;
    }
    return static_cast<long double>(At<float>(part, 0xc)) *
               NFS_OBJ(rdata_008A9388) +
           height;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0068e530, nfs::car::SuspensionRacer::RideHeight);
NFS_DIAGNOSTIC_CODE(0x0068e530, nfs::car::SuspensionRacer::RideHeight);
