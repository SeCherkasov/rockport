#if defined(__i386__)
#include "game/audio/vehicle/shift_sound_controller.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
int NFS_THISCALL Flag_4b3470(void* self) {
    return static_cast<ShiftSoundController*>(self)->IsActive();
}

void NFS_THISCALL StoreRanges_4b36d0(void* self) {
    static_cast<ShiftSoundController*>(self)->PublishRanges();
}

void NFS_THISCALL Bind_4b3790(void* self, unsigned* source) {
    static_cast<ShiftSoundController*>(self)->AttachSource(source);
}

void NFS_THISCALL Reset_4b37d0(void* self) {
    static_cast<ShiftSoundController*>(self)->Reset();
}

void NFS_THISCALL Clear_4b38e0(void* self) {
    static_cast<ShiftSoundController*>(self)->ClearPostEffects();
}

void NFS_THISCALL SFXCTL_Shifting_CleanUpShiftFX(void* self) {
    static_cast<ShiftSoundController*>(self)->FinishShift();
}

void FillGraphFromSpline(void* source, float* out, int count, float scaleFirst,
                        float scaleSecond) {
    ShiftSoundController::FillGraph(source, out, count, scaleFirst, scaleSecond);
}

void NFS_THISCALL SFXCTL_Shifting_BeginUpShift(void* self) {
    static_cast<ShiftSoundController*>(self)->BeginUpShift();
}

void NFS_THISCALL SFXCTL_Shifting_BeginDownShift(void* self) {
    static_cast<ShiftSoundController*>(self)->BeginDownShift();
}

void NFS_THISCALL UpdateGearShiftState_4c4db0(void* self, unsigned word) {
    static_cast<ShiftSoundController*>(self)->UpdateState(word);
}

void NFS_THISCALL UpdateShiftLine_4bbae0(void* self, unsigned step) {
    static_cast<::nfs::audio::ShiftSoundController*>(self)->AdvanceLevel(step);
}

void NFS_THISCALL PostShiftUpdate_4bc0c0(void* self, unsigned step) {
    static_cast<::nfs::audio::ShiftSoundController*>(self)->AdvancePostEffects(step);
}

void NFS_THISCALL Advance_4bbb60(void* self, float step) {
    static_cast<::nfs::audio::ShiftSoundController*>(self)->AdvanceRpm(
        __builtin_bit_cast(unsigned, step));
}

void NFS_THISCALL DecideShift_4c5510(void* self, unsigned step) {
    static_cast<::nfs::audio::ShiftSoundController*>(self)->Update(step);
}

void* NFS_THISCALL Construct_4b3560(void* self) {
    return static_cast<::nfs::audio::ShiftSoundController*>(self)->Construct();
}
}  // namespace nfs::audio

namespace nfs::math {
void NFS_THISCALL SeedTwoCounterBlocks(void* self) {
    static_cast<::nfs::audio::ShiftSoundController*>(self)->SeedPostEffects();
}
}  // namespace nfs::math

NFS_BIND_CODE(0x004b3470, nfs::audio::Flag_4b3470);
NFS_DIAGNOSTIC_CODE(0x004b3470, nfs::audio::Flag_4b3470);
NFS_BIND_CODE(0x004b36d0, nfs::audio::StoreRanges_4b36d0);
NFS_DIAGNOSTIC_CODE(0x004b36d0, nfs::audio::StoreRanges_4b36d0);
NFS_BIND_CODE(0x004b3790, nfs::audio::Bind_4b3790);
NFS_DIAGNOSTIC_CODE(0x004b3790, nfs::audio::Bind_4b3790);
NFS_BIND_CODE(0x004b37d0, nfs::audio::Reset_4b37d0);
NFS_DIAGNOSTIC_CODE(0x004b37d0, nfs::audio::Reset_4b37d0);
NFS_BIND_CODE(0x004b38e0, nfs::audio::Clear_4b38e0);
NFS_DIAGNOSTIC_CODE(0x004b38e0, nfs::audio::Clear_4b38e0);
NFS_BIND_CODE(0x004b3900, nfs::audio::SFXCTL_Shifting_CleanUpShiftFX);
NFS_DIAGNOSTIC_CODE(0x004b3900, nfs::audio::SFXCTL_Shifting_CleanUpShiftFX);
NFS_BIND_CODE(0x004b3860, nfs::audio::FillGraphFromSpline);
NFS_DIAGNOSTIC_CODE(0x004b3860, nfs::audio::FillGraphFromSpline);
NFS_BIND_CODE(0x004bbc10, nfs::audio::SFXCTL_Shifting_BeginUpShift);
NFS_DIAGNOSTIC_CODE(0x004bbc10, nfs::audio::SFXCTL_Shifting_BeginUpShift);
NFS_BIND_CODE(0x004bbf10, nfs::audio::SFXCTL_Shifting_BeginDownShift);
NFS_DIAGNOSTIC_CODE(0x004bbf10, nfs::audio::SFXCTL_Shifting_BeginDownShift);
NFS_BIND_CODE(0x004c4db0, nfs::audio::UpdateGearShiftState_4c4db0);
NFS_DIAGNOSTIC_CODE(0x004c4db0, nfs::audio::UpdateGearShiftState_4c4db0);
NFS_BIND_CODE(0x004bbae0, nfs::audio::UpdateShiftLine_4bbae0);
NFS_DIAGNOSTIC_CODE(0x004bbae0, nfs::audio::UpdateShiftLine_4bbae0);
NFS_BIND_CODE(0x004bc0c0, nfs::audio::PostShiftUpdate_4bc0c0);
NFS_DIAGNOSTIC_CODE(0x004bc0c0, nfs::audio::PostShiftUpdate_4bc0c0);
NFS_BIND_CODE(0x004bbb60, nfs::audio::Advance_4bbb60);
NFS_DIAGNOSTIC_CODE(0x004bbb60, nfs::audio::Advance_4bbb60);
NFS_BIND_CODE(0x004bc150, nfs::math::SeedTwoCounterBlocks);
NFS_DIAGNOSTIC_CODE(0x004bc150, nfs::math::SeedTwoCounterBlocks);
NFS_BIND_CODE(0x004c5510, nfs::audio::DecideShift_4c5510);
NFS_DIAGNOSTIC_CODE(0x004c5510, nfs::audio::DecideShift_4c5510);
NFS_BIND_CODE(0x004b3560, nfs::audio::Construct_4b3560);
NFS_DIAGNOSTIC_CODE(0x004b3560, nfs::audio::Construct_4b3560);

#endif
