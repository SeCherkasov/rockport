#include "game/audio/vehicle/accel_transition_controller.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
void* NFS_THISCALL Construct_4b4650(void* self) {
    return static_cast<AccelTransitionController*>(self)->Construct();
}
void* NFS_THISCALL Attach_4b46d0(void* self, void* source) {
    return static_cast<AccelTransitionController*>(self)->AttachSource(static_cast<unsigned*>(source));
}
void NFS_THISCALL Clear_4b4700(void* self) {
    static_cast<AccelTransitionController*>(self)->Reset();
}
unsigned NFS_THISCALL AccelTransEmitterKind(void*, unsigned index) {
    return AccelTransitionController::EmitterKind(index);
}
void NFS_THISCALL Keep_4b4760(void* self, void* emitter) {
    static_cast<AccelTransitionController*>(self)->KeepEmitter(emitter);
}
void NFS_THISCALL SFXCTL_AccelTrans_BeginAccelTrans(void* self) {
    static_cast<AccelTransitionController*>(self)->BeginAcceleration();
}
void NFS_THISCALL AccelTransBeginIdle(void* self) {
    static_cast<AccelTransitionController*>(self)->BeginIdle();
}
bool NFS_THISCALL Allowed_4b4900(void* self) {
    return static_cast<AccelTransitionController*>(self)->CanBeginAcceleration();
}
bool NFS_THISCALL SFXCTL_AccelTrans_ShouldPlayEngOffSweet(void* self) {
    return static_cast<AccelTransitionController*>(self)->CanPlayEngineOff();
}
bool NFS_THISCALL ShouldBeginAccelTransIdle_4bcf70(void* self) {
    return static_cast<AccelTransitionController*>(self)->CanBeginIdle();
}
void NFS_THISCALL UpdateLine_4bccd0(void* self, unsigned stepWord) {
    static_cast<AccelTransitionController*>(self)->UpdateRpm(stepWord);
}
void NFS_THISCALL UpdateTrq_4bcd50(void* self, unsigned stepWord) {
    static_cast<AccelTransitionController*>(self)->UpdateTorque(stepWord);
}

void AccelTransUpdateArguments(AccelTransitionController* self, const volatile unsigned* word) {
    self->Update(*word);
}
void AccelTransAdvanceArguments(AccelTransitionController* self, volatile unsigned* word) {
    self->AdvanceTransitions(*word);
}

// Callback-visible cells must be the physical incoming word, including the
// mutable RPM scratch overlay in AdvanceTransitions. CFI follows both pushes.
#define ACCEL_ARGUMENT_FRONT(bridge) \
    asm volatile("lea 4(%%esp),%%eax\n\t" \
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "call %P0\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                 "ret $4\n\t" : : "i"(&bridge))

__attribute__((naked)) void NFS_THISCALL SFXCTL_AccelTrans_UpdateParams(void*, unsigned) {
    ACCEL_ARGUMENT_FRONT(AccelTransUpdateArguments);
}
__attribute__((naked)) void NFS_THISCALL AdvanceLevelTweens_4bcdc0(void*, unsigned) {
    ACCEL_ARGUMENT_FRONT(AccelTransAdvanceArguments);
}
__attribute__((naked, noipa))
AccelTransitionController* NFS_THISCALL DeleteAccelTransitionEntry(
    AccelTransitionController*, unsigned) {
    ACCEL_ARGUMENT_FRONT(AccelTransitionController::Delete);
}
}  // namespace nfs::audio
#undef ACCEL_ARGUMENT_FRONT

NFS_BIND_CODE(0x004b4650, nfs::audio::Construct_4b4650);
NFS_DIAGNOSTIC_CODE(0x004b4650, nfs::audio::Construct_4b4650);
NFS_BIND_CODE(0x004b46d0, nfs::audio::Attach_4b46d0);
NFS_DIAGNOSTIC_CODE(0x004b46d0, nfs::audio::Attach_4b46d0);
NFS_BIND_CODE(0x004b4700, nfs::audio::Clear_4b4700);
NFS_DIAGNOSTIC_CODE(0x004b4700, nfs::audio::Clear_4b4700);
NFS_BIND_CODE(0x004b4730, nfs::audio::AccelTransEmitterKind);
NFS_DIAGNOSTIC_CODE(0x004b4730, nfs::audio::AccelTransEmitterKind);
NFS_BIND_CODE(0x004b4760, nfs::audio::Keep_4b4760);
NFS_DIAGNOSTIC_CODE(0x004b4760, nfs::audio::Keep_4b4760);
NFS_BIND_CODE(0x004b47a0, nfs::audio::SFXCTL_AccelTrans_BeginAccelTrans);
NFS_DIAGNOSTIC_CODE(0x004b47a0, nfs::audio::SFXCTL_AccelTrans_BeginAccelTrans);
NFS_BIND_CODE(0x004b4830, nfs::audio::AccelTransBeginIdle);
NFS_DIAGNOSTIC_CODE(0x004b4830, nfs::audio::AccelTransBeginIdle);
NFS_BIND_CODE(0x004b4900, nfs::audio::Allowed_4b4900);
NFS_DIAGNOSTIC_CODE(0x004b4900, nfs::audio::Allowed_4b4900);
NFS_BIND_CODE(0x004b4990, nfs::audio::SFXCTL_AccelTrans_ShouldPlayEngOffSweet);
NFS_DIAGNOSTIC_CODE(0x004b4990, nfs::audio::SFXCTL_AccelTrans_ShouldPlayEngOffSweet);
NFS_BIND_CODE(0x004bcca0, nfs::audio::DeleteAccelTransitionEntry);
NFS_DIAGNOSTIC_CODE(0x004bcca0, nfs::audio::DeleteAccelTransitionEntry);
NFS_BIND_CODE(0x004bccd0, nfs::audio::UpdateLine_4bccd0);
NFS_DIAGNOSTIC_CODE(0x004bccd0, nfs::audio::UpdateLine_4bccd0);
NFS_BIND_CODE(0x004bcd50, nfs::audio::UpdateTrq_4bcd50);
NFS_DIAGNOSTIC_CODE(0x004bcd50, nfs::audio::UpdateTrq_4bcd50);
NFS_BIND_CODE(0x004bcdc0, nfs::audio::AdvanceLevelTweens_4bcdc0);
NFS_DIAGNOSTIC_CODE(0x004bcdc0, nfs::audio::AdvanceLevelTweens_4bcdc0);
NFS_BIND_CODE(0x004bcf70, nfs::audio::ShouldBeginAccelTransIdle_4bcf70);
NFS_DIAGNOSTIC_CODE(0x004bcf70, nfs::audio::ShouldBeginAccelTransIdle_4bcf70);
NFS_BIND_CODE(0x004c5860, nfs::audio::SFXCTL_AccelTrans_UpdateParams);
NFS_DIAGNOSTIC_CODE(0x004c5860, nfs::audio::SFXCTL_AccelTrans_UpdateParams);
