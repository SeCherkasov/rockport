#include "game/audio/connections/car_sound_connection.h"
#include "core/hook.h"

namespace nfs::audio {
void* ConstructCarConnectionArgument(CarSoundConn* self, volatile unsigned* word) { return self->Construct(*word); }
void* CreateCarConnectionArgument(const volatile unsigned* word) { return CarSoundConn::Create(*word); }
void* DeleteCarConnectionArgument(CarSoundConn* self, const volatile unsigned* word) { return self->Delete(*word); }
void UpdateCarConnectionArgument(CarSoundConn* self, const volatile unsigned* word) { self->UpdateState(*word); }

__attribute__((naked, noipa))
void* NFS_THISCALL CarSoundConnConstruct_4caef0(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&ConstructCarConnectionArgument) : "memory");
}
__attribute__((naked, noipa))
void* CreateCarSoundConn_4cc790(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
      : : [body] "i"(&CreateCarConnectionArgument) : "memory");
}
__attribute__((naked, noipa))
void* NFS_THISCALL DeleteCarSoundConn_4ccec0(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&DeleteCarConnectionArgument) : "memory");
}
__attribute__((naked, noipa))
void NFS_THISCALL UpdateState_4b15e0(void*, float) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
      : : [body] "i"(&UpdateCarConnectionArgument) : "memory");
}
void NFS_THISCALL Destroy_4cc7f0(void* self) { static_cast<CarSoundConn*>(self)->Destroy(); }
unsigned NFS_THISCALL CarSoundConnIsReady_4b15b0(void* self) { return static_cast<CarSoundConn*>(self)->IsReady(); }
unsigned ReleaseCarConnectionBody(CarSoundConn* self) { return self->Release(); }
// Null preserves the caller's EAX; a nonnull release forwards the full virtual result.
__attribute__((naked, noipa))
unsigned NFS_THISCALL ReleaseCarSoundConn_4cb050(void*) {
    asm volatile("test %%ecx,%%ecx\n\tjz 1f\n\tpush %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\t1: ret"
      : : [body] "i"(&ReleaseCarConnectionBody) : "memory");
}
void NFS_STDCALL CarSoundConn_OnReceive(unsigned) {}
void CarSoundConn_SetAssetsLoaded(void* self) { static_cast<CarSoundConn*>(self)->AssetsLoaded(); }
}

NFS_BIND_CODE(0x004caef0, nfs::audio::CarSoundConnConstruct_4caef0);
NFS_DIAGNOSTIC_CODE(0x004caef0, nfs::audio::CarSoundConnConstruct_4caef0);
NFS_BIND_CODE(0x004cc790, nfs::audio::CreateCarSoundConn_4cc790);
NFS_DIAGNOSTIC_CODE(0x004cc790, nfs::audio::CreateCarSoundConn_4cc790);
NFS_BIND_CODE(0x004cc7f0, nfs::audio::Destroy_4cc7f0);
NFS_DIAGNOSTIC_CODE(0x004cc7f0, nfs::audio::Destroy_4cc7f0);
NFS_BIND_CODE(0x004ccec0, nfs::audio::DeleteCarSoundConn_4ccec0);
NFS_DIAGNOSTIC_CODE(0x004ccec0, nfs::audio::DeleteCarSoundConn_4ccec0);
NFS_BIND_CODE(0x004b15b0, nfs::audio::CarSoundConnIsReady_4b15b0);
NFS_DIAGNOSTIC_CODE(0x004b15b0, nfs::audio::CarSoundConnIsReady_4b15b0);
NFS_BIND_CODE(0x004b15e0, nfs::audio::UpdateState_4b15e0);
NFS_DIAGNOSTIC_CODE(0x004b15e0, nfs::audio::UpdateState_4b15e0);
NFS_BIND_CODE(0x004cb050, nfs::audio::ReleaseCarSoundConn_4cb050);
NFS_DIAGNOSTIC_CODE(0x004cb050, nfs::audio::ReleaseCarSoundConn_4cb050);
NFS_BIND_CODE(0x004cb040, nfs::audio::CarSoundConn_OnReceive);
NFS_DIAGNOSTIC_CODE(0x004cb040, nfs::audio::CarSoundConn_OnReceive);
NFS_BIND_CODE(0x004ae3d0, nfs::audio::CarSoundConn_SetAssetsLoaded);
NFS_DIAGNOSTIC_CODE(0x004ae3d0, nfs::audio::CarSoundConn_SetAssetsLoaded);
