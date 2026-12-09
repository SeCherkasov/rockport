#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"

namespace nfs::attrib::runtime_storage_entries {
#define ENTRY __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
ENTRY unsigned NFS_THISCALL AllocateBuffers(GameplayManager* self) {
    return self->AllocateRuntimeBuffers();
}
ENTRY unsigned NFS_THISCALL AllocateLookup(GameplayManager* self) {
    return self->AllocateRuntimeLookup();
}
ENTRY unsigned NFS_THISCALL ReleaseTransient(GameplayManager* self) {
    return self->ReleaseTransientVaults();
}
ENTRY unsigned NFS_THISCALL Prepare(GameplayManager* self) {
    return self->PrepareRuntimeStorage();
}
#undef ENTRY
}  // namespace nfs::attrib::runtime_storage_entries

NFS_BIND_CODE(0x005e3f80, nfs::attrib::runtime_storage_entries::AllocateBuffers);
NFS_DIAGNOSTIC_CODE(0x005e3f80, nfs::attrib::runtime_storage_entries::AllocateBuffers);
NFS_BIND_CODE(0x005e40f0, nfs::attrib::runtime_storage_entries::AllocateLookup);
NFS_DIAGNOSTIC_CODE(0x005e40f0, nfs::attrib::runtime_storage_entries::AllocateLookup);
NFS_BIND_CODE(0x005eed00, nfs::attrib::runtime_storage_entries::ReleaseTransient);
NFS_DIAGNOSTIC_CODE(0x005eed00, nfs::attrib::runtime_storage_entries::ReleaseTransient);
NFS_BIND_CODE(0x005ef5b0, nfs::attrib::runtime_storage_entries::Prepare);
NFS_DIAGNOSTIC_CODE(0x005ef5b0, nfs::attrib::runtime_storage_entries::Prepare);
