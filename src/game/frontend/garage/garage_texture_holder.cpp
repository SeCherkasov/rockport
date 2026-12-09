#include "game/frontend/garage/garage_texture_holder.h"
#include "game/file/archives/stream_pack_entry_residency.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {

GarageTextureHolder* GarageTextureHolder::Initialize(const char* packageName, unsigned controllerPort) {
    // Native7A33A0 holds both arguments before the first possibly aliasing store.
    const char* const volatile capturedPackage = packageName;
    const volatile unsigned capturedPort = controllerPort;
    port = capturedPort;
    table = NFS_AT(rdata_008B72AC, 8);
    handle = 0;
    package = capturedPackage;
    flag18 = 0;
    word4 = 0;
    word8 = 0;
    return this;
}

void GarageTextureHolder::Destroy() {
    // Native7A33D4 holds the key before the table publication at7A33D9.
    unsigned key = handle;
    table = NFS_AT(rdata_008B72AC, 8);
    if (key != 0) {
        ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(&key, 1);
        handle = 0;
    }
}

GarageTextureHolder* GarageTextureHolder::Delete(const volatile unsigned char* flags) {
    GarageTextureHolder* volatile held = this;
    held->Destroy();
    if ((*flags & 1u) != 0) memory::runtime::Release(held);
    return held;
}

GarageTextureHolder* NFS_THISCALL GarageTextureHolder::ConstructStorage(
    GarageTextureHolder* self, const char* packageName, unsigned controllerPort) {
    return self->Initialize(packageName, controllerPort);
}

void NFS_THISCALL GarageTextureHolder::DestroyStorage(GarageTextureHolder* self) {
    self->Destroy();
}

// Native7AD46B observes the original incoming S4 byte after texture release.
GarageTextureHolder* NFS_THISCALL GarageTextureHolder::DeleteStorage(
    GarageTextureHolder* self, unsigned flags) {
    return self->Delete(reinterpret_cast<const volatile unsigned char*>(&flags));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a33a0, nfs::frontend::GarageTextureHolder::ConstructStorage);
NFS_DIAGNOSTIC_CODE(0x007a33a0, nfs::frontend::GarageTextureHolder::ConstructStorage);
NFS_BIND_CODE(0x007a33d0, nfs::frontend::GarageTextureHolder::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x007a33d0, nfs::frontend::GarageTextureHolder::DestroyStorage);
NFS_BIND_CODE(0x007ad440, nfs::frontend::GarageTextureHolder::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x007ad440, nfs::frontend::GarageTextureHolder::DeleteStorage);
