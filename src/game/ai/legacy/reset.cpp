#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::ai {
void NFS_THISCALL Construct_409e60(void* self);
}  // namespace nfs::ai
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep13 {
void NFS_THISCALL WRoadNav_CancelPathFinding(void* self);
}  // namespace nfs::sweep13



namespace nfs::ai {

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

// 0x00416900, 176 bytes. Vtable 0x0089223C slot 225 / 0x0089293C slot 13,
// reached through a base at +0x790 of the full object (ecx is that base;
// the interface at -0x778 is used as the object). The part from slot +0x8
// is told slot +0x2C(0); the interface 0x00403F80 found in the list of the
// owner at -0x790 (0x005D59F0, thiscall, `ret 0x4`) gets slot +0x4(0);
// the target from slot +0x64 is cleared (0x00409E60, thiscall, bare
// `ret`); the interface 0x004039E0 gets slot +0x10(0, 0) and slot
// +0xC(1); the road navigator from slot +0x48 gets +0x78 = 2, +0x80 = 0,
// +0x51 = 0 and its path finding cancelled (0x00770060, thiscall, bare
// `ret`), then slot +0x50(2). Thiscall, bare `ret`.
using Reset416900GetFn = void* NFS_THISCALL(void* self);
using Reset416900ArgFn = void NFS_THISCALL(void* self, unsigned value);
using Reset416900PairFn = void NFS_THISCALL(void* self, unsigned first,
                                            unsigned second);
using Reset416900FindFn = void* NFS_THISCALL(void* list, unsigned key);
using Reset416900PlainFn = void NFS_THISCALL(void* self);

void NFS_THISCALL Reset_416900(void* self) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    void* const face = base - 0x778;
    void* const part = Slot<Reset416900GetFn>(face, 0x8)(face);
    Slot<Reset416900ArgFn>(part, 0x2c)(part, 0u);
    void* const found = ::nfs::Named<Reset416900FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(At<void*>(base - 0x790, 0), 0x4), CodeAddress(0x00403f80u));
    if (found != nullptr) {
        Slot<Reset416900ArgFn>(found, 0x4)(found, 0u);
    }
    void* const target = Slot<Reset416900GetFn>(face, 0x64)(face);
    if (target != nullptr) {
        ::nfs::Named<Reset416900PlainFn>(&::nfs::ai::Construct_409e60)(target);
    }
    void* const other = ::nfs::Named<Reset416900FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(At<void*>(base - 0x790, 0), 0x4), CodeAddress(0x004039e0u));
    if (other != nullptr) {
        Slot<Reset416900PairFn>(other, 0x10)(other, 0u, 0u);
        Slot<Reset416900ArgFn>(other, 0xc)(other, 1u);
    }
    void* const nav = Slot<Reset416900GetFn>(face, 0x48)(face);
    if (nav != nullptr) {
        At<unsigned>(nav, 0x78) = 2u;
        At<unsigned>(nav, 0x80) = 0u;
        At<unsigned char>(nav, 0x51) = 0;
        ::nfs::Named<Reset416900PlainFn>(&::nfs::sweep13::WRoadNav_CancelPathFinding)(nav);
        Slot<Reset416900ArgFn>(face, 0x50)(face, 2u);
    }
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00416900, nfs::ai::Reset_416900);
NFS_DIAGNOSTIC_CODE(0x00416900, nfs::ai::Reset_416900);
