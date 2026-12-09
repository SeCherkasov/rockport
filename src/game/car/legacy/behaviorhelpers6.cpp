#include "game/car/suspension/chassis_state.h"
#include "game/car/suspension/chassis_rest.h"
#include "game/car/suspension/chassis_balance.h"
#include <bit>
#include "game/car/suspension/chassis_aerodynamics.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/suspension/chassis.h"
#include "core/x87.h"
#include "game/car/powertrain/engineracer.h"
#include "game/car/legacy/class_008abd88.h"
#include "game/car/legacy/class_008ac210.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedRemoveValue8(void* self, const void* value);
}  // namespace nfs::stl
namespace nfs::sweep47 {
}  // namespace nfs::sweep47



// ClearNodes, Destroy, Heapify, Simulate and others, zPhysicsBehaviors.obj.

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

// The word `back` bytes below `base`: the body is entered on a subobject.
void* Below(void* base, unsigned back) {
    return *reinterpret_cast<void**>(static_cast<unsigned char*>(base) -
                                     back);
}

}  // namespace

}  // namespace nfs::car



namespace nfs::car {
// 0x006B0F60, 63 bytes. Builds a span around a centre: 0x006A6130
// (thiscall, `ret 0xC`: owner, the second argument, a float) sets the
// lower end at +0x0 from centre - half and the upper end at +0x18 from
// centre + half, both rounded into their argument slot (`fstp` at
// 0x006B0F6F and 0x006B0F87), this object being the owner of both; the
// first argument goes to +0x30 and this is answered. Thiscall, `ret 0x10`.
using Span6b0f60Fn = void NFS_THISCALL(void* self, void* owner, void* shape,
                                       float at);

void* NFS_THISCALL Span_6b0f60(void* self, unsigned tag, void* shape,
                               float centre, float half) {
    unsigned char* const at = static_cast<unsigned char*>(self);
    const float low = static_cast<long double>(centre) - half;
    ::nfs::CodeAt<Span6b0f60Fn>(0x006a6130u)(at, at, shape, low);
    const float high = static_cast<long double>(centre) + half;
    ::nfs::CodeAt<Span6b0f60Fn>(0x006a6130u)(at + 0x18, at, shape, high);
    At<unsigned>(at, 0x30) = tag;
    return self;
}

}  // namespace nfs::car

namespace nfs::car {


}  // namespace nfs::car

namespace nfs::car {
// 0x006B5470, 53 bytes. Heapify of 48-byte elements: with more than one
// element in [first, last) (`imul 0x2AAAAAAB; sar 3`), calls make_heap
// 0x006B1770 (cdecl, `add esp,0x10`) with (first, last, 0, 0). Cdecl,
// bare `ret`.
using Heap6b5470Fn = void(void* first, void* last, int a, int b);

void Heapify_6b5470(unsigned char* first, unsigned char* last) {
    if ((last - first) / 48 > 1) {
        ::nfs::CodeAt<Heap6b5470Fn>(0x006b1770u)(first, last, 0, 0);
    }
}

}  // namespace nfs::car

NFS_BIND_CODE(0x006b0f60, nfs::car::Span_6b0f60);
NFS_DIAGNOSTIC_CODE(0x006b0f60, nfs::car::Span_6b0f60);
NFS_BIND_CODE(0x006b5470, nfs::car::Heapify_6b5470);
NFS_DIAGNOSTIC_CODE(0x006b5470, nfs::car::Heapify_6b5470);
