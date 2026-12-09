#include "game/audio/controllers/engine_sound_detail.h"
#include "game/audio/controllers/sound_controller_delete_entry.h"
#include "game/runtime/original_data/objects.h"
namespace nfs::audio {
void* NFS_THISCALL Construct_4c5580(void* self) { return static_cast<EngineSoundController*>(self)->Construct(); }
void NFS_THISCALL Destroy_4b3af0(void* self) { static_cast<EngineSoundController*>(self)->Destroy(); }
void NFS_THISCALL Attach_4b3cd0(void* self, unsigned* source) { static_cast<EngineSoundController*>(self)->Attach(source); }
void NFS_THISCALL InitSFX_4b3cf0(void* self) { static_cast<EngineSoundController*>(self)->Configure(); }
int NFS_THISCALL MapKind_4b3e10(void*, unsigned kind) { return EngineSoundController::MapSource(kind); }
void NFS_THISCALL SetDefault_4b3cb0(void* self, unsigned) { static_cast<EngineSoundController*>(self)->StartCountdown(); }
void NFS_THISCALL VehicleDestroyed_4b3bd0(void* self, void* message) { static_cast<EngineSoundController*>(self)->VehicleDestroyed(message); }
void NFS_THISCALL UpdateTorque_4b4080(void* self, unsigned) { static_cast<EngineSoundController*>(self)->UpdateTorque(); }
void NFS_THISCALL SFXCTL_Engine_UpdateVolume(void* self, unsigned) { static_cast<EngineSoundController*>(self)->UpdateVolume(); }
void NFS_THISCALL SFXCTL_Engine_UpdateFilterFX(void* self) { static_cast<EngineSoundController*>(self)->UpdateFilter(); }
bool NFS_THISCALL Check_4b42f0(void* self) { return static_cast<EngineSoundController*>(self)->IsQuiet(); }
#define ENGINE_ARGUMENT_FRONT(bridge) \
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t" \
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4\n\t" : : "i"(&bridge))
void EngineUpdateArguments(EngineSoundController* self, const volatile unsigned* word) { self->Update(*word); }
__attribute__((naked)) void NFS_THISCALL UpdateParams_4bc420(void*, unsigned) { ENGINE_ARGUMENT_FRONT(EngineUpdateArguments); }
void EngineRpmArguments(EngineSoundController* self, const volatile unsigned* word) { self->UpdateRpm(*word); }
__attribute__((naked)) void NFS_THISCALL SFXCTL_Engine_UpdateRPM(void*, unsigned) { ENGINE_ARGUMENT_FRONT(EngineRpmArguments); }
void EngineLfoArguments(EngineSoundController* self, const volatile unsigned* word) { self->UpdateOscillators(*word); }
__attribute__((naked)) void NFS_THISCALL SFXCTL_Engine_UpdateEngineLFO_FX(void*, unsigned) { ENGINE_ARGUMENT_FRONT(EngineLfoArguments); }
void EngineRedlineArguments(EngineSoundController* self, const volatile unsigned* word) { self->UpdateRedline(*word); }
__attribute__((naked)) void NFS_THISCALL SFXCTL_Engine_UpdateRedlining(void*, unsigned) { ENGINE_ARGUMENT_FRONT(EngineRedlineArguments); }
void EngineCompressionArguments(EngineSoundController* self, const volatile unsigned* word) { self->UpdateCompression(*word); }
__attribute__((naked)) void NFS_THISCALL UpdateCompression_4b3f90(void*, unsigned) { ENGINE_ARGUMENT_FRONT(EngineCompressionArguments); }

const void* NFS_THISCALL EngineSoundController::FactoryTag(const EngineSoundController*) {
    return reinterpret_cast<const void*>(NFS_AT(data_008EE6E8));
}

const char* NFS_THISCALL EngineSoundController::FactoryClassName(const EngineSoundController*) {
    return *reinterpret_cast<const char* const*>(NFS_AT(data_008EE6EC));
}

template <std::size_t FieldOffset>
__attribute__((naked, noipa))
long double NFS_THISCALL EngineSoundController::ReadTelemetry(const EngineSoundController*) {
    asm volatile("flds %c0(%%ecx)\n\tret" : : "i"(FieldOffset) : "memory");
}
}  // namespace nfs::audio
namespace nfs::sweep24 {
void NFS_THISCALL FileByKind_4b3e60(void* self, void* source) { static_cast<audio::EngineSoundController*>(self)->KeepSource(source); }
}
#undef ENGINE_ARGUMENT_FRONT
NFS_BIND_CODE(0x004c5580, nfs::audio::Construct_4c5580);
NFS_DIAGNOSTIC_CODE(0x004c5580, nfs::audio::Construct_4c5580);
NFS_BIND_CODE(0x004b3af0, nfs::audio::Destroy_4b3af0);
NFS_DIAGNOSTIC_CODE(0x004b3af0, nfs::audio::Destroy_4b3af0);
NFS_BIND_CODE(0x004bc3f0, nfs::audio::DeleteSoundControllerEntry<nfs::audio::EngineSoundController>);
NFS_DIAGNOSTIC_CODE(0x004bc3f0, nfs::audio::DeleteSoundControllerEntry<nfs::audio::EngineSoundController>);
NFS_BIND_CODE(0x004b3ad0, nfs::audio::EngineSoundController::FactoryTag);
NFS_DIAGNOSTIC_CODE(0x004b3ad0, nfs::audio::EngineSoundController::FactoryTag);
NFS_BIND_CODE(0x004b3ae0, nfs::audio::EngineSoundController::FactoryClassName);
NFS_DIAGNOSTIC_CODE(0x004b3ae0, nfs::audio::EngineSoundController::FactoryClassName);
NFS_BIND_CODE(0x004b3e10, nfs::audio::MapKind_4b3e10);
NFS_DIAGNOSTIC_CODE(0x004b3e10, nfs::audio::MapKind_4b3e10);
NFS_BIND_CODE(0x004b3e60, nfs::sweep24::FileByKind_4b3e60);
NFS_DIAGNOSTIC_CODE(0x004b3e60, nfs::sweep24::FileByKind_4b3e60);
NFS_BIND_CODE(0x004b3cd0, nfs::audio::Attach_4b3cd0);
NFS_DIAGNOSTIC_CODE(0x004b3cd0, nfs::audio::Attach_4b3cd0);
NFS_BIND_CODE(0x004b3cf0, nfs::audio::InitSFX_4b3cf0);
NFS_DIAGNOSTIC_CODE(0x004b3cf0, nfs::audio::InitSFX_4b3cf0);
NFS_BIND_CODE(0x004bc420, nfs::audio::UpdateParams_4bc420);
NFS_DIAGNOSTIC_CODE(0x004bc420, nfs::audio::UpdateParams_4bc420);
NFS_BIND_CODE(0x004bc870, nfs::audio::SFXCTL_Engine_UpdateRPM);
NFS_DIAGNOSTIC_CODE(0x004bc870, nfs::audio::SFXCTL_Engine_UpdateRPM);
NFS_BIND_CODE(0x004b4080, nfs::audio::UpdateTorque_4b4080);
NFS_DIAGNOSTIC_CODE(0x004b4080, nfs::audio::UpdateTorque_4b4080);
NFS_BIND_CODE(0x004b4030, nfs::audio::SFXCTL_Engine_UpdateVolume);
NFS_DIAGNOSTIC_CODE(0x004b4030, nfs::audio::SFXCTL_Engine_UpdateVolume);
NFS_BIND_CODE(0x004bc6a0, nfs::audio::SFXCTL_Engine_UpdateRedlining);
NFS_DIAGNOSTIC_CODE(0x004bc6a0, nfs::audio::SFXCTL_Engine_UpdateRedlining);
NFS_BIND_CODE(0x004b4110, nfs::audio::SFXCTL_Engine_UpdateEngineLFO_FX);
NFS_DIAGNOSTIC_CODE(0x004b4110, nfs::audio::SFXCTL_Engine_UpdateEngineLFO_FX);
NFS_BIND_CODE(0x004b3ed0, nfs::audio::SFXCTL_Engine_UpdateFilterFX);
NFS_DIAGNOSTIC_CODE(0x004b3ed0, nfs::audio::SFXCTL_Engine_UpdateFilterFX);
NFS_BIND_CODE(0x004b3f90, nfs::audio::UpdateCompression_4b3f90);
NFS_DIAGNOSTIC_CODE(0x004b3f90, nfs::audio::UpdateCompression_4b3f90);
NFS_BIND_CODE(0x004b3bd0, nfs::audio::VehicleDestroyed_4b3bd0);
NFS_DIAGNOSTIC_CODE(0x004b3bd0, nfs::audio::VehicleDestroyed_4b3bd0);
NFS_BIND_CODE(0x004b3cb0, nfs::audio::SetDefault_4b3cb0);
NFS_DIAGNOSTIC_CODE(0x004b3cb0, nfs::audio::SetDefault_4b3cb0);
NFS_BIND_CODE(0x004b42f0, nfs::audio::Check_4b42f0);
NFS_DIAGNOSTIC_CODE(0x004b42f0, nfs::audio::Check_4b42f0);
NFS_BIND_CODE(0x004b3b90, nfs::audio::EngineSoundController::ReadTelemetry<offsetof(nfs::audio::EngineSoundController, rpm)>);
NFS_DIAGNOSTIC_CODE(0x004b3b90, nfs::audio::EngineSoundController::ReadTelemetry<offsetof(nfs::audio::EngineSoundController, rpm)>);
NFS_BIND_CODE(0x004b3ba0, nfs::audio::EngineSoundController::ReadTelemetry<offsetof(nfs::audio::EngineSoundController, smoothedRpm)>);
NFS_DIAGNOSTIC_CODE(0x004b3ba0, nfs::audio::EngineSoundController::ReadTelemetry<offsetof(nfs::audio::EngineSoundController, smoothedRpm)>);
NFS_BIND_CODE(0x004b3bb0, nfs::audio::EngineSoundController::ReadTelemetry<offsetof(nfs::audio::EngineSoundController, torque)>);
NFS_DIAGNOSTIC_CODE(0x004b3bb0, nfs::audio::EngineSoundController::ReadTelemetry<offsetof(nfs::audio::EngineSoundController, torque)>);
NFS_BIND_CODE(0x004b3bc0, nfs::audio::EngineSoundController::ReadTelemetry<offsetof(nfs::audio::EngineSoundController, smoothedTorque)>);
NFS_DIAGNOSTIC_CODE(0x004b3bc0, nfs::audio::EngineSoundController::ReadTelemetry<offsetof(nfs::audio::EngineSoundController, smoothedTorque)>);
