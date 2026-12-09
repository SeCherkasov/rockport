#include "game/memory/runtime_memory.h"
#include "game/array/element_lifetime.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned char NFS_THISCALL VisitRowsUntilRefused_5b1560(void* self, void* visitor);
void NFS_THISCALL Resize_5b6f20(void* self, unsigned count);
}  // namespace nfs::frontend


// 0x005B71B0, 335 bytes, thiscall -- `this` in ecx (`mov esi,ecx` at
// 0x005B71CD), bare `ret`, no stack words. No caller in the image, so nothing
// reads eax; on return it still holds whatever the last free left, and the
// body is written `void`.
//
// It carries an SEH frame -- `push -1; push 0x873EEB; mov fs:0,esp` at
// 0x005B71B0 -- with two try levels, written into the byte at the return
// address minus four: 1 at 0x005B71F8, 2 at 0x005B724D once the block is
// allocated, back to 1 at 0x005B727A. Both levels exist to destroy the two
// stack visitors and free the fresh block if an exception escapes. The module
// is built `-fno-exceptions`, so the frame is documented and not reproduced;
// the precedent is src/game/attrib/legacy/create.cpp.
//
// The object keeps a table of 0x10-byte rows: the rows at self+0x70 and their
// count at self+0x6C. The block underneath the rows carries the count in the
// word below them, the MSVC array-new cookie, which is why the old table is
// freed from `rows - 4` (`lea edi,[eax-0x4]` at 0x005B7202) and the new one is
// `count * 0x10 + 4` bytes with the rows starting four bytes in.
//
// The frame holds two visitor objects, adjacent and both destroyed inline at
// the bottom. The five-word one at the return address minus 0x20 carries the
// table 0x008A2C68; the three-word one at minus 0x2C carries 0x008A2C70, which
// is that same table advanced by two slots. Their inlined destructors re-stamp
// the first word -- 0x008A2C68 over the five-word one at 0x005B72D3 and
// 0x0089B064 over the three-word one at 0x005B72CB -- after the last read of
// either, so those two stores are dead and are not written here.
//
// What the body does, in order:
//
//   1. If self+0x70 is not null, the CRT's array-destruct helper at 0x007C8F50
//      walks it backwards -- 0x10 bytes an element, the count from the cookie,
//      the destructor 0x005AD810 -- and the block underneath is freed. The four
//      words pushed at 0x005B7205..0x005B720D are cleaned by the callee, which
//      is what makes that helper `ret 0x10`: only the `push edi` for the free
//      is taken back, by `add esp,0x4` at 0x005B7219.
//   2. self+0x70 and self+0x6C go to zero and the five-word visitor is walked
//      over the object's rows by 0x005B1560. `push ebp` at 0x005B721C is not an
//      argument: ebp is saved late because the body uses it as the count from
//      0x005B7236 until `pop ebp` at 0x005B727F.
//   3. The count the walk left in the visitor's +0xC becomes self+0x6C, and a
//      block of `count * 0x10 + 4` comes from 0x00652AD0. On success the cookie
//      takes the count and 0x007C90A0 constructs the rows with 0x005AD800; five
//      words are pushed at 0x005B7254..0x005B7264 and none taken back, so that
//      helper is `ret 0x14`. On failure the rows pointer is the zero from
//      `xor edi,edi` at 0x005B726E, and the loop below reads through it exactly
//      as the original does -- a null the branch proves, so it takes the
//      barrier from opaque.h.
//   4. For each row the walk collected: its first word comes from the visitor's
//      +0x4 array and 0x005B6F20 is given the matching word of the +0x8 array
//      with the row as `this`. Both self+0x70 and self+0x6C are re-read on
//      every turn (0x005B7289, 0x005B7297, 0x005B72A1).
//   5. The three-word visitor, carrying the finished rows and their count, is
//      walked over the same list, and the two collected arrays are freed.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The five-word visitor at the return address minus 0x20. The walk fills the
// two arrays and the count; the last word stays as it was zeroed.
struct CollectVisitor {
    unsigned table;
    unsigned* first;
    unsigned* second;
    unsigned count;
    unsigned spare;
};

// The three-word visitor at the return address minus 0x2C.
struct PublishVisitor {
    unsigned table;
    void* rows;
    unsigned count;
};

// 0x007C8F50 and 0x007C90A0 are the CRT's array-destruct and array-construct
// helpers: stdcall, `ret 0x10` and `ret 0x14`, each calling the element
// function with the element in ecx. Neither is ours.
using VecDtorFn = void NFS_STDCALL(void* rows, unsigned size, int count,
                                   void* destructor);

// 0x00652AD0 and 0x00652B10: cdecl, bare `ret`, one stack word -- five-byte
// relays onto the CRT's allocate and free. The row table uses the named
// memory::runtime::Allocate and memory::runtime::Release operations.

// 0x005B1560: thiscall, `ret 0x4`. Ours as
// nfs::frontend::VisitRowsUntilRefused_5b1560.
using VisitFn = unsigned char NFS_THISCALL(void* self, void* visitor);

// 0x005B6F20: thiscall, `ret 0x4`. Ours as nfs::frontend::Resize_5b6f20.
using ResizeFn = void NFS_THISCALL(void* row, unsigned wanted);

}  // namespace

void NFS_THISCALL RebuildRowTable_5b71b0(void* self) {
    void* const previous = At<void*>(self, 0x70);
    if (previous != nullptr) {
        unsigned char* const raw = static_cast<unsigned char*>(previous) - 4;
        ::nfs::array::DestroyElements(
            previous, 0x10u, At<int>(raw, 0x0),
            reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(CodeAddress<void*>(0x005ad810u)));
        ::nfs::memory::runtime::Release(raw);
    }

    CollectVisitor collect;
    collect.table = NFS_AT(rdata_008A2C68);
    collect.first = nullptr;
    collect.second = nullptr;
    collect.count = 0u;
    collect.spare = 0u;

    At<void*>(self, 0x70) = nullptr;
    At<unsigned>(self, 0x6c) = 0u;
    ::nfs::Named<VisitFn>(&::nfs::frontend::VisitRowsUntilRefused_5b1560)(self, &collect);

    const unsigned count = collect.count;
    At<unsigned>(self, 0x6c) = count;

    void* const block =
        ::nfs::memory::runtime::Allocate(count * 0x10u + 4u);
    unsigned char* rows = nullptr;
    if (block != nullptr) {
        At<unsigned>(block, 0x0) = count;
        rows = static_cast<unsigned char*>(block) + 4;
        ::nfs::array::ConstructElements(
            rows, 0x10u, static_cast<int>(count),
            CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005ad800u),
            CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005ad810u));
    }
    At<void*>(self, 0x70) = ::nfs::Opaque(static_cast<void*>(rows));

    for (unsigned index = 0u; index < At<unsigned>(self, 0x6c); ++index) {
        At<unsigned>(At<void*>(self, 0x70), index * 0x10u) =
            collect.first[index];
        ::nfs::Named<ResizeFn>(&::nfs::frontend::Resize_5b6f20)(
            static_cast<unsigned char*>(At<void*>(self, 0x70)) + index * 0x10u,
            collect.second[index]);
    }

    PublishVisitor publish;
    publish.table = NFS_AT(rdata_008A2C68, 0x8);
    publish.rows = At<void*>(self, 0x70);
    publish.count = At<unsigned>(self, 0x6c);
    ::nfs::Named<VisitFn>(&::nfs::frontend::VisitRowsUntilRefused_5b1560)(self, &publish);

    ::nfs::memory::runtime::Release(collect.first);
    ::nfs::memory::runtime::Release(collect.second);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b71b0, nfs::frontend::RebuildRowTable_5b71b0);
NFS_DIAGNOSTIC_CODE(0x005b71b0, nfs::frontend::RebuildRowTable_5b71b0);
