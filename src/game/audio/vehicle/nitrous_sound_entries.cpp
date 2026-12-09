#include "game/audio/vehicle/carsfx_nitrous.h"
#include "core/original.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
unsigned NitrousSound::TypeInfo() { return NFS_AT(data_008EFB6C); }
unsigned NitrousSound::TypeName() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFB70));
}
unsigned CARSFX_Nitrous_GetTypeInfo() { return NitrousSound::TypeInfo(); }
unsigned CARSFX_Nitrous_GetTypeName() { return NitrousSound::TypeName(); }
void NFS_THISCALL Keep_4dcb80(void* self, void* item) {
    static_cast<NitrousSound*>(self)->AttachController(item);
}
void NFS_THISCALL SetupSfx_4dcbc0(void* self, void* car) {
    static_cast<NitrousSound*>(self)->SetupCar(car);
}
void NFS_THISCALL CARSFX_Nitrous_InitSFX(void* self) {
    static_cast<NitrousSound*>(self)->InitSfx();
}
void NFS_THISCALL Stop_4dcc60(void* self) {
    static_cast<NitrousSound*>(self)->StopEffect();
}
void NFS_THISCALL Destroy_4dcd00(void* self) {
    static_cast<NitrousSound*>(self)->ReleaseVoices();
}
void NFS_THISCALL CreateEngine_4e6a00(void* self) {
    static_cast<NitrousSound*>(self)->CreateEngineVoice();
}
void NFS_THISCALL CARSFX_Nitrous_UpdateParams(void* self, int) {
    static_cast<NitrousSound*>(self)->UpdateState();
}
void NFS_THISCALL CARSFX_Nitrous_ProcessUpdate(void* self) {
    static_cast<NitrousSound*>(self)->UpdateVoiceParameters();
}
void* NFS_THISCALL Construct_4f6000(void* self) {
    return static_cast<NitrousSound*>(self)->Initialize();
}
void NFS_THISCALL Destroy_4f6080(void* self) {
    static_cast<NitrousSound*>(self)->Destroy();
}
// These bridges borrow the caller's physical incoming word rather than a copy.
extern "C" __attribute__((noinline, used)) void* NitrousCreateCell(volatile unsigned& cell) {
    return NitrousSound::Create(cell);
}
extern "C" __attribute__((noinline, used)) void* NFS_THISCALL NitrousDeleteCell(
    void* self, const volatile unsigned& cell) {
    return static_cast<NitrousSound*>(self)->Delete(cell);
}
extern "C" __attribute__((noinline, used)) int NFS_THISCALL NitrousPlayCell(
    void* self, volatile unsigned& cell) {
    return static_cast<NitrousSound*>(self)->PlayEffect(cell);
}
__attribute__((naked, noinline, noclone)) void* CARSFX_Nitrous_CreateObject(unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tcall %c0\n\taddl $4, %%esp\n\tret"
        : : "i"(&NitrousCreateCell) : "memory");
}
__attribute__((naked, noinline, noclone)) void* NFS_THISCALL Delete_4f80e0(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tcall %c0\n\tret $4"
        : : "i"(&NitrousDeleteCell) : "memory");
}
__attribute__((naked, noinline, noclone)) int NFS_THISCALL CARSFX_Nitrous_Play(void*, int, int, int) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tcall %c0\n\tret $12"
        : : "i"(&NitrousPlayCell) : "memory");
}
void NitrousSound::BeginEffect(unsigned kind) {
    // Keep the separate native three-word outgoing packet, including both zeros.
    CARSFX_Nitrous_Play(this, 0, 0, static_cast<int>(kind));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004dcb30, nfs::audio::CARSFX_Nitrous_GetTypeInfo);
NFS_DIAGNOSTIC_CODE(0x004dcb30, nfs::audio::CARSFX_Nitrous_GetTypeInfo);
NFS_BIND_CODE(0x004dcb40, nfs::audio::CARSFX_Nitrous_GetTypeName);
NFS_DIAGNOSTIC_CODE(0x004dcb40, nfs::audio::CARSFX_Nitrous_GetTypeName);
NFS_BIND_CODE(0x004dcb80, nfs::audio::Keep_4dcb80);
NFS_DIAGNOSTIC_CODE(0x004dcb80, nfs::audio::Keep_4dcb80);
NFS_BIND_CODE(0x004dcbc0, nfs::audio::SetupSfx_4dcbc0);
NFS_DIAGNOSTIC_CODE(0x004dcbc0, nfs::audio::SetupSfx_4dcbc0);
NFS_BIND_CODE(0x004dcc10, nfs::audio::CARSFX_Nitrous_InitSFX);
NFS_DIAGNOSTIC_CODE(0x004dcc10, nfs::audio::CARSFX_Nitrous_InitSFX);
NFS_BIND_CODE(0x004dcc60, nfs::audio::Stop_4dcc60);
NFS_DIAGNOSTIC_CODE(0x004dcc60, nfs::audio::Stop_4dcc60);
NFS_BIND_CODE(0x004dcd00, nfs::audio::Destroy_4dcd00);
NFS_DIAGNOSTIC_CODE(0x004dcd00, nfs::audio::Destroy_4dcd00);
NFS_BIND_CODE(0x004e6a00, nfs::audio::CreateEngine_4e6a00);
NFS_DIAGNOSTIC_CODE(0x004e6a00, nfs::audio::CreateEngine_4e6a00);
NFS_BIND_CODE(0x004eedc0, nfs::audio::CARSFX_Nitrous_Play);
NFS_DIAGNOSTIC_CODE(0x004eedc0, nfs::audio::CARSFX_Nitrous_Play);
NFS_BIND_CODE(0x004eef80, nfs::audio::CARSFX_Nitrous_UpdateParams);
NFS_DIAGNOSTIC_CODE(0x004eef80, nfs::audio::CARSFX_Nitrous_UpdateParams);
NFS_BIND_CODE(0x004ef050, nfs::audio::CARSFX_Nitrous_ProcessUpdate);
NFS_DIAGNOSTIC_CODE(0x004ef050, nfs::audio::CARSFX_Nitrous_ProcessUpdate);
NFS_BIND_CODE(0x004f6000, nfs::audio::Construct_4f6000);
NFS_DIAGNOSTIC_CODE(0x004f6000, nfs::audio::Construct_4f6000);
NFS_BIND_CODE(0x004f6080, nfs::audio::Destroy_4f6080);
NFS_DIAGNOSTIC_CODE(0x004f6080, nfs::audio::Destroy_4f6080);
NFS_BIND_CODE(0x004f8050, nfs::audio::CARSFX_Nitrous_CreateObject);
NFS_DIAGNOSTIC_CODE(0x004f8050, nfs::audio::CARSFX_Nitrous_CreateObject);
NFS_BIND_CODE(0x004f80e0, nfs::audio::Delete_4f80e0);
NFS_DIAGNOSTIC_CODE(0x004f80e0, nfs::audio::Delete_4f80e0);
