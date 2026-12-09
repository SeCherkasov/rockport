#include "core/field.h"
#include "game/frontend/widgets/feobject.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// A script switch on the object at +0x4C by a flag byte of the record at
// +0x54. Nothing in the image refers to the body (no call, no table
// word), so the class is not established.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00514D10 FEngSetScript (object form): cdecl, three stack words, the
// last a byte.

// 0x007A5E90, 48 bytes. With the byte +0x14 of the record at +0x54 set,
// the object at +0x4C gets script 0xE6361F46, otherwise 0x77CDC4E9; the
// reset byte is 1 either way. Thiscall, bare `ret`.
void NFS_THISCALL ToggleScript_7a5e90(void* self) {
    if (At<unsigned char>(At<void*>(self, 0x54), 0x14) != 0) {
        ::nfs::frontend::FEObject::SelectScriptByHash(
            reinterpret_cast<::nfs::frontend::FEObject*>(At<void*>(self, 0x4c)), 0xe6361f46u, true);
        return;
    }
    ::nfs::frontend::FEObject::SelectScriptByHash(
        reinterpret_cast<::nfs::frontend::FEObject*>(At<void*>(self, 0x4c)), 0x77cdc4e9u, true);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a5e90, nfs::frontend::ToggleScript_7a5e90);
NFS_DIAGNOSTIC_CODE(0x007a5e90, nfs::frontend::ToggleScript_7a5e90);
