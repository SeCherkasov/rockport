#include "game/audio/vehicle/truck_effect_sound.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
struct TruckEffectEntry {
    __attribute__((noipa)) static TruckEffectSound* Delete(
        TruckEffectSound* sound, const volatile unsigned& flags) { return sound->Delete(flags); }
};
unsigned TruckEffectSound::TypeInfo() { return NFS_AT(data_008EFDD4); }
unsigned TruckEffectSound::TypeName() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFDD8));
}
int TruckEffectSound::PlayerKind() { return -1; }
void TruckEffectSound::BindNoop() {}
unsigned TruckEffectType() { return TruckEffectSound::TypeInfo(); }
unsigned TruckEffectName() { return TruckEffectSound::TypeName(); }
int NFS_STDCALL TruckEffectKind(unsigned /*unread*/) { return TruckEffectSound::PlayerKind(); }
void NFS_STDCALL TruckEffectBind(unsigned /*unread*/) { TruckEffectSound::BindNoop(); }
void* NFS_THISCALL Start_4e0e80(void* self) { return static_cast<TruckEffectSound*>(self)->Start(); }
void NFS_THISCALL Stop_4e83f0(void* self) { static_cast<TruckEffectSound*>(self)->Stop(); }
void NFS_THISCALL SFXObj_TruckFX_UpdateParams(void* self, float /*unread*/) {
    static_cast<TruckEffectSound*>(self)->Update();
}
void NFS_THISCALL PublishTruckEffect_4f1560(void* self) { static_cast<TruckEffectSound*>(self)->Publish(); }
// Preserve the complete incoming physical packet and raw return at virtual slot8.
__attribute__((naked, noipa)) void NFS_THISCALL Flush_4e0ea0(void*) {
    asm volatile("movl (%%ecx), %%eax\n\tjmp *0x20(%%eax)" : : : "memory");
}
TruckEffectSound* NFS_THISCALL ConstructTruckEffect_4f7540(void* self) {
    return static_cast<TruckEffectSound*>(self)->Construct();
}
void NFS_THISCALL DestroyTruckEffect_4f7580(void* self) { static_cast<TruckEffectSound*>(self)->Destroy(); }
TruckEffectSound* New_4f8e00(unsigned end) { return TruckEffectSound::Create(end); }
__attribute__((naked, noipa)) TruckEffectSound* NFS_THISCALL Delete_4f8e70(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[bridge]\n\t"
        "addl $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [bridge] "i"(&TruckEffectEntry::Delete) : "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004e0dd0, nfs::audio::TruckEffectType);
NFS_DIAGNOSTIC_CODE(0x004e0dd0, nfs::audio::TruckEffectType);
NFS_BIND_CODE(0x004e0de0, nfs::audio::TruckEffectName);
NFS_DIAGNOSTIC_CODE(0x004e0de0, nfs::audio::TruckEffectName);
NFS_BIND_CODE(0x004e0e60, nfs::audio::TruckEffectKind);
NFS_DIAGNOSTIC_CODE(0x004e0e60, nfs::audio::TruckEffectKind);
NFS_BIND_CODE(0x004e0e70, nfs::audio::TruckEffectBind);
NFS_DIAGNOSTIC_CODE(0x004e0e70, nfs::audio::TruckEffectBind);
NFS_BIND_CODE(0x004e0e80, nfs::audio::Start_4e0e80);
NFS_DIAGNOSTIC_CODE(0x004e0e80, nfs::audio::Start_4e0e80);
NFS_BIND_CODE(0x004e0ea0, nfs::audio::Flush_4e0ea0);
NFS_DIAGNOSTIC_CODE(0x004e0ea0, nfs::audio::Flush_4e0ea0);
NFS_BIND_CODE(0x004e83f0, nfs::audio::Stop_4e83f0);
NFS_DIAGNOSTIC_CODE(0x004e83f0, nfs::audio::Stop_4e83f0);
NFS_BIND_CODE(0x004f11e0, nfs::audio::SFXObj_TruckFX_UpdateParams);
NFS_DIAGNOSTIC_CODE(0x004f11e0, nfs::audio::SFXObj_TruckFX_UpdateParams);
NFS_BIND_CODE(0x004f1560, nfs::audio::PublishTruckEffect_4f1560);
NFS_DIAGNOSTIC_CODE(0x004f1560, nfs::audio::PublishTruckEffect_4f1560);
NFS_BIND_CODE(0x004f7540, nfs::audio::ConstructTruckEffect_4f7540);
NFS_DIAGNOSTIC_CODE(0x004f7540, nfs::audio::ConstructTruckEffect_4f7540);
NFS_BIND_CODE(0x004f7580, nfs::audio::DestroyTruckEffect_4f7580);
NFS_DIAGNOSTIC_CODE(0x004f7580, nfs::audio::DestroyTruckEffect_4f7580);
NFS_BIND_CODE(0x004f8e00, nfs::audio::New_4f8e00);
NFS_DIAGNOSTIC_CODE(0x004f8e00, nfs::audio::New_4f8e00);
NFS_BIND_CODE(0x004f8e70, nfs::audio::Delete_4f8e70);
NFS_DIAGNOSTIC_CODE(0x004f8e70, nfs::audio::Delete_4f8e70);
