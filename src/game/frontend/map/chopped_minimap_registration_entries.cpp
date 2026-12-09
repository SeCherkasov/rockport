#include "game/frontend/map/chopped_minimap_cache.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::frontend::chopped_minimap_registration_entries {
ChoppedMinimapCache* __attribute__((noipa, force_align_arg_pointer))
InitializeBody(ChoppedMinimapCache* self, volatile unsigned* incoming) {
    return self->InitializeArguments(incoming);
}
ChoppedMinimapCache* NFS_THISCALL __attribute__((naked, noipa)) Initialize(ChoppedMinimapCache*, int) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "movl %%eax, %%edx\n\txorl %%ecx, %%ecx\n\tret $4"
                 : : "i"(&InitializeBody) : "eax", "ecx", "edx", "memory");
}
void __attribute__((noipa, force_align_arg_pointer)) ClearBody(ChoppedMinimapCache* self) { self->ClearMetadata(); }
void NFS_THISCALL __attribute__((naked, noipa)) Clear(ChoppedMinimapCache*) {
    // The two native stores leave all incoming volatile registers untouched.
    asm volatile("pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 0, -8\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1, -12\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2, -16\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $4, %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
                 "popl %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\t"
                 "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\t"
                 "popl %%eax\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 0\n\tret"
                 : : "i"(&ClearBody) : "memory");
}
ChoppedMinimapCache* __attribute__((noipa, force_align_arg_pointer))
DeleteBody(ChoppedMinimapCache* self, volatile unsigned* incoming) {
    return self->DeleteArguments(incoming);
}
ChoppedMinimapCache* NFS_THISCALL __attribute__((naked, noipa)) Delete(ChoppedMinimapCache*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\t"
                 "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : "i"(&DeleteBody) : "eax", "memory");
}
int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) Register(ChoppedMinimapCache* self, void* chunk) { return self->RegisterPacked(chunk); }
int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) Unregister(ChoppedMinimapCache* self, void* chunk) { return self->UnregisterPacked(chunk); }
int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) SetStem(ChoppedMinimapCache* self, const char* format) { return self->SetTextureStem(format); }
int NFS_THISCALL __attribute__((noipa, force_align_arg_pointer)) TextureName(ChoppedMinimapCache* self, char* buffer, int size, int piece) { return self->FormatTextureName(buffer, size, piece); }
ChoppedMinimapCache* __attribute__((noipa, force_align_arg_pointer)) EnsureShared() { return ChoppedMinimapCache::EnsureShared(); }
}
NFS_BIND_CODE(0x005671a0, nfs::frontend::chopped_minimap_registration_entries::Initialize);
NFS_DIAGNOSTIC_CODE(0x005671a0, nfs::frontend::chopped_minimap_registration_entries::Initialize);
NFS_BIND_CODE(0x00567240, nfs::frontend::chopped_minimap_registration_entries::Clear);
NFS_DIAGNOSTIC_CODE(0x00567240, nfs::frontend::chopped_minimap_registration_entries::Clear);
NFS_BIND_CODE(0x00567250, nfs::frontend::chopped_minimap_registration_entries::Register);
NFS_DIAGNOSTIC_CODE(0x00567250, nfs::frontend::chopped_minimap_registration_entries::Register);
NFS_BIND_CODE(0x00567280, nfs::frontend::chopped_minimap_registration_entries::SetStem);
NFS_DIAGNOSTIC_CODE(0x00567280, nfs::frontend::chopped_minimap_registration_entries::SetStem);
NFS_BIND_CODE(0x005672a0, nfs::frontend::chopped_minimap_registration_entries::TextureName);
NFS_DIAGNOSTIC_CODE(0x005672a0, nfs::frontend::chopped_minimap_registration_entries::TextureName);
NFS_BIND_CODE(0x005674d0, nfs::frontend::ChoppedMinimapCache::LoadPacked);
NFS_DIAGNOSTIC_CODE(0x005674d0, nfs::frontend::ChoppedMinimapCache::LoadPacked);
NFS_BIND_CODE(0x00579780, nfs::frontend::chopped_minimap_registration_entries::EnsureShared);
NFS_DIAGNOSTIC_CODE(0x00579780, nfs::frontend::chopped_minimap_registration_entries::EnsureShared);
NFS_BIND_CODE(0x005797c0, nfs::frontend::chopped_minimap_registration_entries::Delete);
NFS_DIAGNOSTIC_CODE(0x005797c0, nfs::frontend::chopped_minimap_registration_entries::Delete);
NFS_BIND_CODE(0x005797f0, nfs::frontend::chopped_minimap_registration_entries::Unregister);
NFS_DIAGNOSTIC_CODE(0x005797f0, nfs::frontend::chopped_minimap_registration_entries::Unregister);
NFS_BIND_CODE(0x005798c0, nfs::frontend::ChoppedMinimapCache::UnloadPacked);
NFS_DIAGNOSTIC_CODE(0x005798c0, nfs::frontend::ChoppedMinimapCache::UnloadPacked);
