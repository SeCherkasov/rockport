#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// SetVtable, zEAXSound.obj.

namespace nfs::audio {
namespace {using VtableFn_4a85b0 = void(void* self);

}  // namespace

// 0x004A85B0, 16 bytes. Moves the argument back 0x18 bytes and tail-jumps
// into 0x004A07C0 (cdecl, stores the vtable). Cdecl, `jmp`.
void SetVtable_4a85b0(unsigned char* inner) {
    ::nfs::CodeAt<VtableFn_4a85b0>(0x004a07c0u)(inner - 0x18);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A9FB0, 16 bytes. Moves the argument back 0x10 bytes and tail-jumps
// into 0x004A8700 (cdecl, stores the vtable). Cdecl, `jmp`.
void SetVtable_4a9fb0(unsigned char* inner) {
    ::nfs::CodeAt<VtableFn_4a85b0>(0x004a8700u)(inner - 0x10);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a85b0, nfs::audio::SetVtable_4a85b0);
NFS_DIAGNOSTIC_CODE(0x004a85b0, nfs::audio::SetVtable_4a85b0);
NFS_BIND_CODE(0x004a9fb0, nfs::audio::SetVtable_4a9fb0);
NFS_DIAGNOSTIC_CODE(0x004a9fb0, nfs::audio::SetVtable_4a9fb0);
