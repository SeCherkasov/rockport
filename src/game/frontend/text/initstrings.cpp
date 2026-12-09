#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "game/frontend/save/memory_card_publication.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void NFS_THISCALL Init_526660(void* self);
}  // namespace nfs::frontend


// InitStrings, zFe.obj.

namespace nfs::str {short* WidenCopy(short* destination, const char* source);
}  // namespace nfs::str

namespace nfs::frontend {
// Already ours (frontend/screens.cpp).
void* NFS_THISCALL Construct_517ff0(void* self);
}  // namespace nfs::frontend

namespace nfs::sweep18 {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Callee signatures, each taken from the operand of the original's `ret`.
using NoneFn = void NFS_THISCALL(void*);                          // ret
using AllocFn = void*(unsigned);

}  // namespace

// 0x005435D0. One-shot initialiser (cdecl, no arguments): allocate 0xD4
// bytes, construct the object at 0x0091CB20 through 0x00517FF0 (ours), widen
// four literal names into four fixed buffers, and hand the object to
// 0x00526660. A failed allocation stores null and the widening still runs.
void InitStrings_5435d0() {
    void* const block = ::nfs::memory::runtime::Allocate(0xd4u);
    void* const object =
        block != nullptr ? ::nfs::frontend::Construct_517ff0(block) : nullptr;
    ::nfs::frontend::PublishedMemoryCard() = static_cast<::nfs::frontend::MemoryCard*>(object);
    ::nfs::str::WidenCopy(reinterpret_cast<short*>(&NFS_OBJ(bss_0091C300, .text[0])),
                          reinterpret_cast<const char*>(NFS_AT(rdata_0089E458)));
    ::nfs::str::WidenCopy(reinterpret_cast<short*>(&NFS_OBJ(bss_0091C9C0, .text[0])),
                          reinterpret_cast<const char*>(NFS_AT(rdata_0089E44C)));
    ::nfs::str::WidenCopy(reinterpret_cast<short*>(&NFS_OBJ(bss_0091CA00, .text[0])),
                          reinterpret_cast<const char*>(NFS_AT(rdata_0089E444)));
    ::nfs::str::WidenCopy(reinterpret_cast<short*>(&NFS_OBJ(bss_0091C2B8, .wide_prefix[0])),
                          reinterpret_cast<const char*>(NFS_AT(rdata_0089E43C)));
    ::nfs::Named<NoneFn>(&::nfs::frontend::Init_526660)(::nfs::frontend::PublishedMemoryCard());
}

}  // namespace nfs::sweep18

NFS_BIND_CODE(0x005435d0, nfs::sweep18::InitStrings_5435d0);
NFS_DIAGNOSTIC_CODE(0x005435d0, nfs::sweep18::InitStrings_5435d0);
