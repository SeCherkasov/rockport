#include "game/audio/legacy/cstate_base.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::leaf18 {
}  // namespace nfs::leaf18



// EAXSound_GetSndBase_Object, zEAXSound.obj.

namespace nfs::audio {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x004D9680 and 0x004D92A0 -- the first two steps of the handle
// walk. All thiscall, one stack argument, `ret 4`.
using StepHandleFn = void* NFS_THISCALL(void* self, unsigned index);

}  // namespace

// ---------------------------------------------------------------------------
// 0x004AEB10 -- resolve a packed handle into the object it names. cdecl, one
// stack argument, bare `ret`, answer in eax.
//
// The handle is cut into four fields:
//
//     bits 16..23   the bank, an index into the table of pointers at
//                   0x00911F60
//     bits 11..15   the middle index, handed to 0x004D9680
//     bits 4..10    the leaf index, handed to the last step
//     bits 29..31   the kind, and only two kinds resolve to anything
//
// The two shifts are arithmetic in the original -- `sar` -- and the masks that
// follow make the sign irrelevant, so they are written as they are read.
//
// The pairing of pushes and pops in the second and third branches is worth
// spelling out, because it looks like a stack error and is not. MSVC pushes
// both arguments at once and then makes two calls: 0x004D9680 takes the four
// bytes esi occupies, and the step after it takes the four edi occupies. Each
// callee ends `ret 4`, so the stack comes out level; written in C++ the two
// calls simply each take their own argument.
//
// The first call is made once to decide whether the handle resolves at all,
// and then made again inside whichever branch runs. The repeat is in the
// original and is kept: 0x004D9680 is not pure -- it answers out of a table
// the first call may itself have filled.
// ---------------------------------------------------------------------------
void* EAXSound_GetSndBase_Object(unsigned handle) {
    const unsigned bank = (handle >> 16) & 0xffu;
    void* const table = Global<void*>(NFS_AT(bss_00911F60) + bank * 4u);
    void* result = nullptr;
    if (table == nullptr) {
        return result;
    }

    const unsigned middle = (handle >> 11) & 0x1fu;
    const unsigned leaf = (handle >> 4) & 0x7fu;

    if (::nfs::CodeAt<StepHandleFn>(0x004d9680u)(table, middle) == nullptr) {
        return result;
    }

    const unsigned kind = handle & 0xe0000000u;
    if (kind == 0x40000000u) {
        void* const node =
            ::nfs::CodeAt<StepHandleFn>(0x004d9680u)(table, middle);
        result = ::nfs::CodeAt<StepHandleFn>(0x004d92a0u)(node, leaf);
    }
    if (kind == 0x60000000u) {
        void* const node =
            ::nfs::CodeAt<StepHandleFn>(0x004d9680u)(table, middle);
        result = CSTATE_Base::FindByKind(static_cast<CSTATE_Base*>(node), static_cast<int>(leaf));
    }
    return result;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004aeb10, nfs::audio::EAXSound_GetSndBase_Object);
NFS_DIAGNOSTIC_CODE(0x004aeb10, nfs::audio::EAXSound_GetSndBase_Object);
