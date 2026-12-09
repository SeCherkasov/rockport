#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/car/powertrain/enginetraffic.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::math {
float InverseLerp_401ae0(float value, float low, float high);;
using InverseLerp_401ae0Fn = float(float value, float low, float high);;
float AbsoluteValue(float value);;
using AbsoluteValueFn = float(float value);;
float Smaller(float left, float right);;
using SmallerFn = float(float left, float right);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
long double Physics_Info_Torque(void* holder, float at);
}  // namespace nfs::attrib
namespace nfs::math {
float Clamp_401d70(float value, float low, float high);
}  // namespace nfs::math
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// Acquire, Cache, DoHit, Fill and others, zPhysicsBehaviors.obj.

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
// 0x006A4070, 66 bytes. Caches a value from the vehicle: +0x98 is cleared,
// the COM list at [+0x34]+0x4 is searched for the interface 0x004040D0
// (_IList::Find 0x005D59F0, thiscall, `ret 0x4`); a found interface's
// slot +0x4 gives an object, whose slot +0x4 gives a second one, whose
// slot +0x70 (all thiscall, no stack words) answers the word kept at
// +0x98. Thiscall, bare `ret`.
using Cache6a4070Fn = void* NFS_THISCALL(void* self);
using Cache6a4070ValueFn = unsigned NFS_THISCALL(void* self);
using Cache6a4070FindFn = void* NFS_THISCALL(void* list, unsigned id);

void NFS_THISCALL Cache_6a4070(void* self) {
    At<unsigned>(self, 0x98) = 0u;
    void* const found = ::nfs::Named<Cache6a4070FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(At<void*>(self, 0x34), 0x4), CodeAddress(0x004040d0u));
    if (found == nullptr) {
        return;
    }
    void* const first = Slot<Cache6a4070Fn>(found, 0x4)(found);
    if (first == nullptr) {
        return;
    }
    void* const second = Slot<Cache6a4070Fn>(first, 0x4)(first);
    At<unsigned>(self, 0x98) =
        Slot<Cache6a4070ValueFn>(second, 0x70)(second);
}

}  // namespace nfs::car


namespace nfs::car {
// 0x006A6CD0, 75 bytes. Heap pop over 48-byte elements: the first element
// is copied to the third argument, then the heap is re-adjusted from hole 0
// over last - first elements with the 48-byte value passed by value
// (0x006A6C00, cdecl, fifteen words). Cdecl, `ret`.
struct Element6a6cd0 {
    unsigned words[12];
};

using PopHeap6a6cd0AdjustFn = void(Element6a6cd0* first, int hole,
                                   int count, Element6a6cd0 value);

void PopHeap_6a6cd0(Element6a6cd0* first, Element6a6cd0* last,
                    Element6a6cd0* dest, Element6a6cd0 value) {
    *dest = *first;
    const int bytes =
        static_cast<int>(reinterpret_cast<unsigned char*>(last) -
                         reinterpret_cast<unsigned char*>(first));
    const int count = bytes / 48;
    ::nfs::CodeAt<PopHeap6a6cd0AdjustFn>(0x006a6c00u)(first, 0, count, value);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006a4070, nfs::car::Cache_6a4070);
NFS_DIAGNOSTIC_CODE(0x006a4070, nfs::car::Cache_6a4070);
NFS_BIND_CODE(0x006a6cd0, nfs::car::PopHeap_6a6cd0);
NFS_DIAGNOSTIC_CODE(0x006a6cd0, nfs::car::PopHeap_6a6cd0);
