#include "game/audio/connections/heli_sound_connection.h"
#include "core/hook.h"

namespace nfs::audio {
void* ConstructHeliConnectionArgument(HeliSoundConn* self, volatile unsigned* word) { return self->Construct(*word); }
void* CreateHeliConnectionArgument(const volatile unsigned* word) { return HeliSoundConn::Create(*word); }
void* DeleteHeliConnectionArgument(HeliSoundConn* self, const volatile unsigned* word) { return self->Delete(*word); }
void UpdateHeliConnectionArgument(HeliSoundConn* self, volatile unsigned* word) { self->UpdateState(*word); }

__attribute__((naked, noipa))
void* NFS_THISCALL ConstructHeliSoundConn_4cb090(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&ConstructHeliConnectionArgument) : "memory");
}
__attribute__((naked, noipa))
void* CreateHeliSoundConn_4cc8b0(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&CreateHeliConnectionArgument) : "memory");
}
__attribute__((naked, noipa))
void* NFS_THISCALL DeleteHeliSoundConn_4ccef0(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&DeleteHeliConnectionArgument) : "memory");
}
__attribute__((naked, noipa))
void NFS_THISCALL UpdateHeliSoundConn_4b1a10(void*, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&UpdateHeliConnectionArgument) : "memory");
}
void NFS_THISCALL DestroyHeliSoundConn_4cc910(void* self) { static_cast<HeliSoundConn*>(self)->Destroy(); }
unsigned NFS_THISCALL HeliSoundConnReady_4cb1f0(void* self) { return static_cast<HeliSoundConn*>(self)->IsReady(); }
unsigned ReleaseHeliConnectionBody(HeliSoundConn* self) { return self->Release(); }
// Null preserves the caller's EAX; a nonnull release forwards the full virtual result.
__attribute__((naked, noipa))
unsigned NFS_THISCALL ReleaseHeliSoundConn_4cb1e0(void*) {
    asm volatile("test %%ecx,%%ecx\n\tjz 1f\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t1: ret"
      : : [body] "i"(&ReleaseHeliConnectionBody) : "memory");
}
void NFS_STDCALL HeliSoundConnReceive_4cb1d0(unsigned) {}
}

NFS_BIND_CODE(0x004cb090, nfs::audio::ConstructHeliSoundConn_4cb090);
NFS_DIAGNOSTIC_CODE(0x004cb090, nfs::audio::ConstructHeliSoundConn_4cb090);
NFS_BIND_CODE(0x004cc8b0, nfs::audio::CreateHeliSoundConn_4cc8b0);
NFS_DIAGNOSTIC_CODE(0x004cc8b0, nfs::audio::CreateHeliSoundConn_4cc8b0);
NFS_BIND_CODE(0x004cc910, nfs::audio::DestroyHeliSoundConn_4cc910);
NFS_DIAGNOSTIC_CODE(0x004cc910, nfs::audio::DestroyHeliSoundConn_4cc910);
NFS_BIND_CODE(0x004ccef0, nfs::audio::DeleteHeliSoundConn_4ccef0);
NFS_DIAGNOSTIC_CODE(0x004ccef0, nfs::audio::DeleteHeliSoundConn_4ccef0);
NFS_BIND_CODE(0x004cb1f0, nfs::audio::HeliSoundConnReady_4cb1f0);
NFS_DIAGNOSTIC_CODE(0x004cb1f0, nfs::audio::HeliSoundConnReady_4cb1f0);
NFS_BIND_CODE(0x004b1a10, nfs::audio::UpdateHeliSoundConn_4b1a10);
NFS_DIAGNOSTIC_CODE(0x004b1a10, nfs::audio::UpdateHeliSoundConn_4b1a10);
NFS_BIND_CODE(0x004cb1e0, nfs::audio::ReleaseHeliSoundConn_4cb1e0);
NFS_DIAGNOSTIC_CODE(0x004cb1e0, nfs::audio::ReleaseHeliSoundConn_4cb1e0);
NFS_BIND_CODE(0x004cb1d0, nfs::audio::HeliSoundConnReceive_4cb1d0);
NFS_DIAGNOSTIC_CODE(0x004cb1d0, nfs::audio::HeliSoundConnReceive_4cb1d0);
