#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::memory {
}  // namespace nfs::memory



// FreeVerts, zPhysicsBehaviors.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00696B10, 34 bytes. With bit 1 of the byte at +0xE the vertex block at
// +0x8 goes back to gFastMem (0x005D0370, thiscall, `ret 0xc`), sized by
// the halfword count at +0xC times 16 and tagged with the string at
// 0x008AB364. thiscall with no stack words, `ret`.

void NFS_THISCALL FreeVerts_696b10(void* self) {
    if ((At<unsigned char>(self, 0xe) & 0x2) == 0) {
        return;
    }
    const unsigned size = static_cast<unsigned>(At<unsigned short>(self, 0xc))
                          << 4;
    ::nfs::memory::FastMemFree(
        ::nfs::memory::kFastMem, At<void*>(self, 0x8), size,
        reinterpret_cast<const char*>(NFS_AT(rdata_008AB364)));
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00696b10, nfs::car::FreeVerts_696b10);
NFS_DIAGNOSTIC_CODE(0x00696b10, nfs::car::FreeVerts_696b10);
