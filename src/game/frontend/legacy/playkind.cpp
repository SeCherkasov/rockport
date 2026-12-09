#include "core/field.h"
#include "game/frontend/packages/fepackage.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void* NFS_THISCALL Dispatch_4ae8f0(void* self, int code);
}  // namespace nfs::frontend



// PlayKind, EA library unit 03.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007A6C10, 77 bytes. Plays the screen script for `kind` on the object at
// +0x4 (FEngSetScript 0x00524920, cdecl, four words, child 0x0280164F): 2
// selects 0xCFFB7033, 0x10 and 0x20 select 0xD0582FEB, anything else 0.
// With `sound` the UI effect 7 plays (0x004AE8F0, thiscall on 0x00911FA8).
// Thiscall, `ret 0x8`.
using Sound7a6c10Fn = void* NFS_THISCALL(void* self, int code);

void NFS_THISCALL PlayKind_7a6c10(void* self, int kind, bool sound) {
    unsigned key = 0;
    switch (kind) {
    case 2:
        key = 0xcffb7033u;
        break;
    case 0x10:
    case 0x20:
        key = 0xd0582febu;
        break;
    default:
        break;
    }
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(At<void*>(self, 0x4)), key, 0x0280164fu, 1);
    if (sound) {
        ::nfs::Named<Sound7a6c10Fn>(&::nfs::frontend::Dispatch_4ae8f0)(NFS_OBJ(bss_00911FA8, .field_00), 7);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a6c10, nfs::frontend::PlayKind_7a6c10);
NFS_DIAGNOSTIC_CODE(0x007a6c10, nfs::frontend::PlayKind_7a6c10);
