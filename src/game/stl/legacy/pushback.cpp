#include "core/hook.h"
#include "game/stl/original_data/low_rdata.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void NFS_THISCALL GrowMap_7103e0(void* self, unsigned count);
}  // namespace nfs::stl



// PushBack, zSpeech.obj.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00712430, 127 bytes. thiscall, `ret 0x4`: push_back on a deque of
// words, four to a block (+0x04 the map, +0x08 its size, +0x0C the offset,
// +0x10 the count). At a block boundary with no free map slot the map grows
// by one (0x007103E0); a missing block is sixteen bytes from the pool at
// 0x00925B30 (FastMem::Alloc, 0x005D29D0, tag 0x00890F10). The word is
// copied in (MSVC's placement-new test kept) and the count raised.
void NFS_THISCALL PushBack_712430(void* self, const unsigned* value) {
    const unsigned count = At<unsigned>(self, 0x10);
    if (((At<unsigned>(self, 0xc) + count) & 3u) == 0u &&
        At<unsigned>(self, 0x8) <= (count + 4u) >> 2) {
        using GrowFn = void NFS_THISCALL(void* self, unsigned count);
        ::nfs::Named<GrowFn>(&::nfs::stl::GrowMap_7103e0)(self, 1u);
    }
    const unsigned position =
        At<unsigned>(self, 0xc) + At<unsigned>(self, 0x10);
    unsigned block = position >> 2;
    const unsigned size = At<unsigned>(self, 0x8);
    if (size <= block) {
        block -= size;
    }
    unsigned* const map = At<unsigned*>(self, 0x4);
    if (map[block] == 0u) {
        void* const fresh = ::nfs::memory::FastMemAlloc(
            ::nfs::memory::kFastMem, 0x10u,
            reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
        At<unsigned*>(self, 0x4)[block] = reinterpret_cast<unsigned>(fresh);
    }
    const unsigned slot =
        At<unsigned*>(self, 0x4)[block] + (position & 3u) * 4u;
    if (slot != 0u) {
        *reinterpret_cast<unsigned*>(slot) = *value;
    }
    ++At<unsigned>(self, 0x10);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00712430, nfs::stl::PushBack_712430);
NFS_DIAGNOSTIC_CODE(0x00712430, nfs::stl::PushBack_712430);
