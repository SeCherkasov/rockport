#include "game/runtime/integer_shifts.h"
#include "game/math/sampling/average_window.h"
#include "game/math/sampling/average.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/x87.h"
#include "game/car/legacy/class_008abd88.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
void NFS_THISCALL Reset_68df60(void* self);
}  // namespace nfs::car
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep38 {
}  // namespace nfs::sweep38
namespace nfs::sweep47 {
}  // namespace nfs::sweep47



// Collide, Construct, Forward, Inverse and others, zPhysicsBehaviors.obj.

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
// 0x0069BF90, 39 bytes. Finds the interface 0x00404FF0 in the COM list of
// the owner at +0x34 (_IList::Find 0x005D59F0, thiscall on [+0x34]+0x4,
// `ret 0x4`), takes its slot 0x10 (thiscall, no words) and, when that
// answers an object, tail-jumps to the object's slot 0x64 (thiscall, no
// words); 0 when either is missing. thiscall, bare `ret`.
using Forward69bf90FindFn = void* NFS_THISCALL(void* list, unsigned key);
using Forward69bf90GetFn = void* NFS_THISCALL(void* self);
using Forward69bf90CallFn = unsigned NFS_THISCALL(void* self);

unsigned NFS_THISCALL Forward_69bf90(void* self) {
    void* const iface = ::nfs::Named<Forward69bf90FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(At<void*>(self, 0x34), 0x4), CodeAddress(0x00404ff0u));
    if (iface == nullptr) {
        return 0;
    }
    void* const object = Slot<Forward69bf90GetFn>(iface, 0x10)(iface);
    if (object == nullptr) {
        return 0;
    }
    return Slot<Forward69bf90CallFn>(object, 0x64)(object);
}

}  // namespace nfs::car





namespace nfs::car {
// 0x006A1520, 61 bytes. Inverse of the value 0x006A1480 (thiscall,
// `ret 0x4`, wide answer) gives for the argument (passed through as a
// word): when that value equals the constant at 0x00890968 (`test ah,0x44`
// + `jp` at 0x006A153C: only "equal" falls through, unordered goes on to
// the division) the constant itself is answered; otherwise the constant
// at 0x0089096C divided by it (`fdivr`), times the float at +0x58 of the
// record [this+0xE0], left wide. Thiscall, `ret 0x4`.
using Inverse6a1520ValueFn = long double NFS_THISCALL(void* self,
                                                      unsigned argument);

long double NFS_THISCALL Inverse_6a1520(void* self, unsigned argument) {
    const long double value =
        ::nfs::CodeAt<Inverse6a1520ValueFn>(0x006a1480u)(self, argument);
    if (value == NFS_OBJ(sharedFloatZero)) {
        return NFS_OBJ(sharedFloatZero);
    }
    return NFS_OBJ(sharedUnitAndBaseInterface, .unity) / value *
           At<float>(At<void*>(self, 0xe0), 0x58);
}

}  // namespace nfs::car


NFS_BIND_CODE(0x0069bf90, nfs::car::Forward_69bf90);
NFS_DIAGNOSTIC_CODE(0x0069bf90, nfs::car::Forward_69bf90);
NFS_BIND_CODE(0x006a1520, nfs::car::Inverse_6a1520);
NFS_DIAGNOSTIC_CODE(0x006a1520, nfs::car::Inverse_6a1520);
