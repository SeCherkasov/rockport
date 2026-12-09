#include "game/audio/vehicle/aems_engine_sound_detail.h"
#include "core/hook.h"

namespace nfs::audio {
AemsEngineSound* NFS_THISCALL ConstructAemsEngine_4f5c60(void* self) {
    return static_cast<AemsEngineSound*>(self)->Construct();
}
void NFS_THISCALL DestroyAemsEngine_4f5cd0(void* self) {
    static_cast<AemsEngineSound*>(self)->Destroy();
}
__attribute__((noipa))
AemsEngineSound* DeleteAemsEngineArguments(AemsEngineSound* self,
                                         const volatile unsigned* flags) {
    return self->Delete(*flags);
}
__attribute__((naked))
AemsEngineSound* NFS_THISCALL DeleteAemsEngine_4f7e80(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[target]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [target] "i"(&DeleteAemsEngineArguments) : "memory");
}
AemsEngineSound* CreateAemsEngine_4f7e30(unsigned fromBottom) {
    return AemsEngineSound::Create(fromBottom);
}
unsigned AemsEngineName_4dc2f0() { return NFS_AT_INT(data_008EFB2C); }
unsigned AemsEngineTag_4dc300() {
    return aemsenginedetail::Global<volatile unsigned>(NFS_AT(data_008EFB30));
}
// Native has only RET4: preserve the incoming EAX and all other registers.
__attribute__((naked)) void NFS_STDCALL UpdateAemsEngine_4dc310(unsigned) {
    asm volatile("ret $4");
}
unsigned NFS_STDCALL TranslateAemsKind_4dc4d0(unsigned index) {
    return AemsEngineSound::TranslateKind(index);
}
unsigned NFS_THISCALL BindAemsRecord_4dc500(void* self, void* record) {
    return static_cast<AemsEngineSound*>(self)->BindRecord(record);
}
unsigned NFS_THISCALL PostAemsAttribute_4e8880(void* self) {
    return static_cast<AemsEngineSound*>(self)->PostAttributeEvent();
}
unsigned NFS_THISCALL AcquireAemsNode_4dc360(void* self) {
    return static_cast<AemsEngineSound*>(self)->AcquireNode();
}
unsigned NFS_THISCALL PublishAemsParameters_4edd90(void* self) {
    return static_cast<AemsEngineSound*>(self)->PublishParameters();
}
}
NFS_BIND_CODE(0x004f5c60, nfs::audio::ConstructAemsEngine_4f5c60);
NFS_DIAGNOSTIC_CODE(0x004f5c60, nfs::audio::ConstructAemsEngine_4f5c60);
NFS_BIND_CODE(0x004f5cd0, nfs::audio::DestroyAemsEngine_4f5cd0);
NFS_DIAGNOSTIC_CODE(0x004f5cd0, nfs::audio::DestroyAemsEngine_4f5cd0);
NFS_BIND_CODE(0x004f7e80, nfs::audio::DeleteAemsEngine_4f7e80);
NFS_DIAGNOSTIC_CODE(0x004f7e80, nfs::audio::DeleteAemsEngine_4f7e80);
NFS_BIND_CODE(0x004f7e30, nfs::audio::CreateAemsEngine_4f7e30);
NFS_DIAGNOSTIC_CODE(0x004f7e30, nfs::audio::CreateAemsEngine_4f7e30);
NFS_BIND_CODE(0x004dc2f0, nfs::audio::AemsEngineName_4dc2f0);
NFS_DIAGNOSTIC_CODE(0x004dc2f0, nfs::audio::AemsEngineName_4dc2f0);
NFS_BIND_CODE(0x004dc300, nfs::audio::AemsEngineTag_4dc300);
NFS_DIAGNOSTIC_CODE(0x004dc300, nfs::audio::AemsEngineTag_4dc300);
NFS_BIND_CODE(0x004dc310, nfs::audio::UpdateAemsEngine_4dc310);
NFS_DIAGNOSTIC_CODE(0x004dc310, nfs::audio::UpdateAemsEngine_4dc310);
NFS_BIND_CODE(0x004dc4d0, nfs::audio::TranslateAemsKind_4dc4d0);
NFS_DIAGNOSTIC_CODE(0x004dc4d0, nfs::audio::TranslateAemsKind_4dc4d0);
NFS_BIND_CODE(0x004dc500, nfs::audio::BindAemsRecord_4dc500);
NFS_DIAGNOSTIC_CODE(0x004dc500, nfs::audio::BindAemsRecord_4dc500);
NFS_BIND_CODE(0x004e8880, nfs::audio::PostAemsAttribute_4e8880);
NFS_DIAGNOSTIC_CODE(0x004e8880, nfs::audio::PostAemsAttribute_4e8880);
NFS_BIND_CODE(0x004dc360, nfs::audio::AcquireAemsNode_4dc360);
NFS_DIAGNOSTIC_CODE(0x004dc360, nfs::audio::AcquireAemsNode_4dc360);
NFS_BIND_CODE(0x004edd90, nfs::audio::PublishAemsParameters_4edd90);
NFS_DIAGNOSTIC_CODE(0x004edd90, nfs::audio::PublishAemsParameters_4edd90);
