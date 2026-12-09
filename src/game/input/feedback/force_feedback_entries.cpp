#include "game/input/feedback/force_effect_bank.h"
#include "game/input/feedback/force_feedback_channels.h"

#include "core/hook.h"
#include "core/original.h"

#include <bit>

namespace nfs::input {

void NFS_THISCALL ResetTimingWindows_6c9fd0(void* self) {
    static_cast<ForceFeedbackChannels*>(self)->Reset();
}

void NFS_THISCALL Dispatch_6ca210(void* self, int index) {
    static_cast<ForceFeedbackChannels*>(self)->DispatchFirstIfAvailable(index);
}

long NFS_THISCALL StartForceEffect_6ca440(
    void* self, int channel, int effect, void** holder) {
    return static_cast<ForceEffectBank*>(self)->Start(channel, effect, holder);
}

long NFS_THISCALL StopForceEffect_6ca4d0(
    void* self, int channel, int effect, void** holder) {
    return static_cast<ForceEffectBank*>(self)->Stop(channel, effect, holder);
}

long NFS_THISCALL UnloadForceEffect_6ca560(
    void* self, int channel, int effect, void** holder) {
    return static_cast<ForceEffectBank*>(self)->Unload(channel, effect, holder);
}

int NFS_THISCALL IsForceEffectPlaying_6ca5f0(
    void* self, int channel, int effect) {
    return static_cast<ForceEffectBank*>(self)->IsPlaying(channel, effect);
}

void NFS_THISCALL ReleaseForceEffects(void* self) {
    static_cast<ForceEffectBank*>(self)->Release();
}

void NFS_THISCALL DispatchChannel_6e0fa0(
    void* self, int index, unsigned code) {
    static_cast<ForceFeedbackChannels*>(self)->Dispatch(index, code);
}

template <unsigned Table, int Code>
void NFS_THISCALL StopIfPlaying(void* self, int index) {
    constexpr unsigned bank = (Table - 0x46a8u) / sizeof(ForceEffectBank);
    static_cast<ForceFeedbackChannels*>(self)->StopBankEffectIfPlaying(
        index, bank, Code);
}

void NFS_THISCALL StopAndServe_6e1450(void* self, int index) {
    static_cast<ForceFeedbackChannels*>(self)->StopAndServe(index);
}

void NFS_THISCALL StepChannel_6e1560(void* self, int index) {
    static_cast<ForceFeedbackChannels*>(self)->Suspend(index);
}

void NFS_THISCALL ResumePadFeedback_6e16f0(void* self, int index) {
    static_cast<ForceFeedbackChannels*>(self)->Resume(index);
}

void NFS_THISCALL ApplyConditionEffect_6d8680(
    void* self, int index, int first, int second, int third) {
    static_cast<ForceFeedbackChannels*>(self)->ApplyCondition(
        index, first, second, third);
}

void NFS_THISCALL ScaleThenRefresh_6d8a60(
    void* self, int index, int amount, int heading) {
    static_cast<ForceFeedbackChannels*>(self)->ApplyHeadingMagnitude(
        index, amount, heading);
}

void NFS_THISCALL ApplyDamperEffect_6d8eb0(
    void* self, int index, int strength) {
    static_cast<ForceFeedbackChannels*>(self)->ApplyDamper(index, strength);
}

void NFS_THISCALL PlayPeriodicEffect_6dcda0(
    void* self, int index, int kind, int magnitude, int duration) {
    static_cast<ForceFeedbackChannels*>(self)->PlayPeriodic(
        index, kind, magnitude, duration);
}

int NFS_THISCALL CreateConditionEffect_caa90(
    void* self, unsigned channel, unsigned bank, void* const* device_holder,
    unsigned flags, unsigned duration, unsigned sample_period, unsigned gain,
    unsigned trigger_button, unsigned trigger_repeat, unsigned axis_count,
    unsigned axis_first, unsigned axis_second, int direction_first,
    int direction_second, int condition_offset, int positive_coefficient,
    int negative_coefficient, unsigned positive_saturation,
    unsigned negative_saturation, int dead_band, unsigned start_delay,
    const void* guid) {
    ConditionEffectParameters parameters = {
        {flags, duration, sample_period, gain, trigger_button, trigger_repeat,
         axis_count, {axis_first, axis_second},
         {direction_first, direction_second}},
        {condition_offset, positive_coefficient, negative_coefficient,
         positive_saturation, negative_saturation, dead_band},
        start_delay,
    };
    return static_cast<ForceEffectBank*>(self)->CreateCondition(
        std::bit_cast<int>(channel), std::bit_cast<int>(bank),
        device_holder, parameters, guid);
}

int NFS_THISCALL UpdateConditionForce_cac50(
    void* self, unsigned channel, unsigned bank, unsigned flags,
    unsigned duration, unsigned sample_period, unsigned gain,
    unsigned trigger_button, unsigned trigger_repeat, unsigned axis_count,
    unsigned axis_first, unsigned axis_second, int direction_first,
    int direction_second, int condition_offset, int positive_coefficient,
    int negative_coefficient, unsigned positive_saturation,
    unsigned negative_saturation, int dead_band, unsigned start_delay) {
    ConditionEffectParameters parameters = {
        {flags, duration, sample_period, gain, trigger_button, trigger_repeat,
         axis_count, {axis_first, axis_second},
         {direction_first, direction_second}},
        {condition_offset, positive_coefficient, negative_coefficient,
         positive_saturation, negative_saturation, dead_band},
        start_delay,
    };
    return static_cast<ForceEffectBank*>(self)->SetCondition(
        std::bit_cast<int>(channel), std::bit_cast<int>(bank),
        parameters);
}

int NFS_THISCALL CreatePeriodicEffect_d9460(
    void* self, unsigned channel, unsigned bank, void* const* device_holder,
    unsigned flags, unsigned duration, unsigned sample_period, unsigned gain,
    unsigned trigger_button, unsigned trigger_repeat, unsigned axis_count,
    unsigned axis_first, unsigned axis_second, int direction_first,
    int direction_second, unsigned magnitude, int periodic_offset,
    unsigned phase, unsigned period, unsigned start_delay,
    unsigned attack_level, unsigned attack_time, unsigned fade_level,
    unsigned fade_time, const void* guid) {
    PeriodicEffectParameters parameters = {
        {flags, duration, sample_period, gain, trigger_button, trigger_repeat,
         axis_count, {axis_first, axis_second},
         {direction_first, direction_second}},
        {magnitude, periodic_offset, phase, period},
        start_delay,
        {attack_level, attack_time, fade_level, fade_time},
    };
    return static_cast<ForceEffectBank*>(self)->CreatePeriodic(
        std::bit_cast<int>(channel), std::bit_cast<int>(bank),
        device_holder, parameters, guid);
}

int NFS_THISCALL UpdatePeriodicForce_d9610(
    void* self, unsigned channel, unsigned bank, unsigned flags,
    unsigned duration, unsigned sample_period, unsigned gain,
    unsigned trigger_button, unsigned trigger_repeat, unsigned axis_count,
    unsigned axis_first, unsigned axis_second, int direction_first,
    int direction_second, unsigned magnitude, int periodic_offset,
    unsigned phase, unsigned period, unsigned start_delay,
    unsigned attack_level, unsigned attack_time, unsigned fade_level,
    unsigned fade_time) {
    PeriodicEffectParameters parameters = {
        {flags, duration, sample_period, gain, trigger_button, trigger_repeat,
         axis_count, {axis_first, axis_second},
         {direction_first, direction_second}},
        {magnitude, periodic_offset, phase, period},
        start_delay,
        {attack_level, attack_time, fade_level, fade_time},
    };
    return static_cast<ForceEffectBank*>(self)->SetPeriodic(
        std::bit_cast<int>(channel), std::bit_cast<int>(bank),
        parameters);
}

}  // namespace nfs::input

namespace nfs::sweep29 {

void NFS_THISCALL RefreshSoundSlotPaired_6d8aa0(
    void* self, unsigned slot, int value) {
    static_cast<::nfs::input::ForceFeedbackChannels*>(self)->
        ApplyPairedCondition(std::bit_cast<int>(slot), value);
}

template <int Channel, unsigned Remembered, unsigned Alternate,
          unsigned Identity, int FirstRate, int LaterRate>
void NFS_THISCALL RefreshEnvironmentSlot(void* self, unsigned slot, int value) {
    auto* const channels = static_cast<::nfs::input::ForceFeedbackChannels*>(self);
    if constexpr (Channel == 1) {
        channels->ApplyFirstLevel(std::bit_cast<int>(slot), value);
    } else {
        channels->ApplySecondLevel(std::bit_cast<int>(slot), value);
    }
}

}  // namespace nfs::sweep29

NFS_BIND_CODE(0x006c9fd0, nfs::input::ResetTimingWindows_6c9fd0);
NFS_DIAGNOSTIC_CODE(0x006c9fd0, nfs::input::ResetTimingWindows_6c9fd0);
NFS_BIND_CODE(0x006ca210, nfs::input::Dispatch_6ca210);
NFS_DIAGNOSTIC_CODE(0x006ca210, nfs::input::Dispatch_6ca210);
NFS_BIND_CODE(0x006ca440, nfs::input::StartForceEffect_6ca440);
NFS_DIAGNOSTIC_CODE(0x006ca440, nfs::input::StartForceEffect_6ca440);
NFS_BIND_CODE(0x006ca4d0, nfs::input::StopForceEffect_6ca4d0);
NFS_DIAGNOSTIC_CODE(0x006ca4d0, nfs::input::StopForceEffect_6ca4d0);
NFS_BIND_CODE(0x006ca560, nfs::input::UnloadForceEffect_6ca560);
NFS_DIAGNOSTIC_CODE(0x006ca560, nfs::input::UnloadForceEffect_6ca560);
NFS_BIND_CODE(0x006ca5f0, nfs::input::IsForceEffectPlaying_6ca5f0);
NFS_DIAGNOSTIC_CODE(0x006ca5f0, nfs::input::IsForceEffectPlaying_6ca5f0);
NFS_BIND_CODE(0x006ca770, nfs::input::ReleaseForceEffects);
NFS_DIAGNOSTIC_CODE(0x006ca770, nfs::input::ReleaseForceEffects);
NFS_BIND_CODE(0x006d97c0, nfs::input::ReleaseForceEffects);
NFS_DIAGNOSTIC_CODE(0x006d97c0, nfs::input::ReleaseForceEffects);
NFS_BIND_CODE(0x006d9800, nfs::input::ReleaseForceEffects);
NFS_DIAGNOSTIC_CODE(0x006d9800, nfs::input::ReleaseForceEffects);
NFS_BIND_CODE(0x006d9840, nfs::input::ReleaseForceEffects);
NFS_DIAGNOSTIC_CODE(0x006d9840, nfs::input::ReleaseForceEffects);
NFS_BIND_CODE(0x006dd180, nfs::input::ReleaseForceEffects);
NFS_DIAGNOSTIC_CODE(0x006dd180, nfs::input::ReleaseForceEffects);
NFS_BIND_CODE(0x006dd1c0, nfs::input::ReleaseForceEffects);
NFS_DIAGNOSTIC_CODE(0x006dd1c0, nfs::input::ReleaseForceEffects);
NFS_BIND_CODE(0x006e0fa0, nfs::input::DispatchChannel_6e0fa0);
NFS_DIAGNOSTIC_CODE(0x006e0fa0, nfs::input::DispatchChannel_6e0fa0);
NFS_BIND_CODE(0x006e1390, nfs::input::StopIfPlaying<0x47a8u, 0>);
NFS_DIAGNOSTIC_CODE(0x006e1390, nfs::input::StopIfPlaying<0x47a8u, 0>);
NFS_BIND_CODE(0x006e13d0, nfs::input::StopIfPlaying<0x4828u, 1>);
NFS_DIAGNOSTIC_CODE(0x006e13d0, nfs::input::StopIfPlaying<0x4828u, 1>);
NFS_BIND_CODE(0x006e1410, nfs::input::StopIfPlaying<0x4828u, 2>);
NFS_DIAGNOSTIC_CODE(0x006e1410, nfs::input::StopIfPlaying<0x4828u, 2>);
NFS_BIND_CODE(0x006e1450, nfs::input::StopAndServe_6e1450);
NFS_DIAGNOSTIC_CODE(0x006e1450, nfs::input::StopAndServe_6e1450);
NFS_BIND_CODE(0x006e1520, nfs::input::StopIfPlaying<0x4828u, 3>);
NFS_DIAGNOSTIC_CODE(0x006e1520, nfs::input::StopIfPlaying<0x4828u, 3>);
NFS_BIND_CODE(0x006e1560, nfs::input::StepChannel_6e1560);
NFS_DIAGNOSTIC_CODE(0x006e1560, nfs::input::StepChannel_6e1560);
NFS_BIND_CODE(0x006e16f0, nfs::input::ResumePadFeedback_6e16f0);
NFS_DIAGNOSTIC_CODE(0x006e16f0, nfs::input::ResumePadFeedback_6e16f0);

NFS_BIND_CODE(0x006d8680, nfs::input::ApplyConditionEffect_6d8680);
NFS_DIAGNOSTIC_CODE(0x006d8680, nfs::input::ApplyConditionEffect_6d8680);
NFS_BIND_CODE(0x006d8a60, nfs::input::ScaleThenRefresh_6d8a60);
NFS_DIAGNOSTIC_CODE(0x006d8a60, nfs::input::ScaleThenRefresh_6d8a60);
NFS_BIND_CODE(0x006d8aa0, nfs::sweep29::RefreshSoundSlotPaired_6d8aa0);
NFS_DIAGNOSTIC_CODE(0x006d8aa0, nfs::sweep29::RefreshSoundSlotPaired_6d8aa0);
NFS_BIND_CODE(0x006dca60,
            nfs::sweep29::RefreshEnvironmentSlot<1, 0x4fa0u, 0x486cu,
                0x008c045cu, 0xfde7, 0xfde8>);
NFS_DIAGNOSTIC_CODE(0x006dca60,
            nfs::sweep29::RefreshEnvironmentSlot<1, 0x4fa0u, 0x486cu,
                0x008c045cu, 0xfde7, 0xfde8>);
NFS_BIND_CODE(0x006dcc00,
            nfs::sweep29::RefreshEnvironmentSlot<2, 0x4fa8u, 0x4870u,
                0x008c046cu, 0x186a0, 0x186a0>);
NFS_DIAGNOSTIC_CODE(0x006dcc00,
            nfs::sweep29::RefreshEnvironmentSlot<2, 0x4fa8u, 0x4870u,
                0x008c046cu, 0x186a0, 0x186a0>);
NFS_BIND_CODE(0x006d8eb0, nfs::input::ApplyDamperEffect_6d8eb0);
NFS_DIAGNOSTIC_CODE(0x006d8eb0, nfs::input::ApplyDamperEffect_6d8eb0);
NFS_BIND_CODE(0x006dcda0, nfs::input::PlayPeriodicEffect_6dcda0);
NFS_DIAGNOSTIC_CODE(0x006dcda0, nfs::input::PlayPeriodicEffect_6dcda0);

namespace nfs::sweep02 {

template <unsigned Base>
int NFS_THISCALL MatchesRecord(void* self, unsigned index, unsigned key0,
                              unsigned key1, unsigned key2) {
    const auto* const channels =
        static_cast<const ::nfs::input::ForceFeedbackChannels*>(self);
    if constexpr (Base == 0x4f58u) {
        return channels->MatchesCondition(
            std::bit_cast<int>(index), std::bit_cast<int>(key0),
            std::bit_cast<int>(key1), std::bit_cast<int>(key2)) ? 1 : 0;
    } else {
        static_assert(Base == 0x4fb8u);
        return channels->MatchesPeriodic(
            std::bit_cast<int>(index), std::bit_cast<int>(key0),
            std::bit_cast<int>(key1), std::bit_cast<int>(key2)) ? 1 : 0;
    }
}

}  // namespace nfs::sweep02

NFS_BIND_CODE(0x006caa90, nfs::input::CreateConditionEffect_caa90);
NFS_DIAGNOSTIC_CODE(0x006caa90, nfs::input::CreateConditionEffect_caa90);
NFS_BIND_CODE(0x006cac50, nfs::input::UpdateConditionForce_cac50);
NFS_DIAGNOSTIC_CODE(0x006cac50, nfs::input::UpdateConditionForce_cac50);
NFS_BIND_CODE(0x006d9460, nfs::input::CreatePeriodicEffect_d9460);
NFS_DIAGNOSTIC_CODE(0x006d9460, nfs::input::CreatePeriodicEffect_d9460);
NFS_BIND_CODE(0x006d9610, nfs::input::UpdatePeriodicForce_d9610);
NFS_DIAGNOSTIC_CODE(0x006d9610, nfs::input::UpdatePeriodicForce_d9610);
NFS_BIND_CODE(0x006ca230, nfs::sweep02::MatchesRecord<0x4f58u>);
NFS_DIAGNOSTIC_CODE(0x006ca230, nfs::sweep02::MatchesRecord<0x4f58u>);
NFS_BIND_CODE(0x006ca380, nfs::sweep02::MatchesRecord<0x4fb8u>);
NFS_DIAGNOSTIC_CODE(0x006ca380, nfs::sweep02::MatchesRecord<0x4fb8u>);

namespace nfs::input {

void NFS_THISCALL AccumulateSquareRumble_6dc800(
    void* self, int index, int amount) {
    static_cast<ForceFeedbackChannels*>(self)->AccumulateSquare(index, amount);
}

void NFS_THISCALL ScaleThenAccumulate_6d8e70(
    void* self, int index, int amount, int heading) {
    static_cast<ForceFeedbackChannels*>(self)->AccumulateConstantFromHeading(
        index, amount, heading);
}

void NFS_THISCALL BuildSineTable_6ca0c0(void* self) {
    static_cast<ForceFeedbackChannels*>(self)->BuildHeadingScale();
}

long NFS_THISCALL SetForceGain_6ca630(
    [[maybe_unused]] void* self, unsigned* holder, unsigned percent) {
    return ForceEffectBank::SetDeviceGain(holder, percent);
}

unsigned NFS_THISCALL ForceGain_6ca6c0(
    [[maybe_unused]] void* self, unsigned* holder) {
    return ForceEffectBank::DeviceGainPercent(holder);
}

void NFS_THISCALL RestoreFullForceGain_6ca740(void* self, unsigned* holder) {
    (void)self;
    ForceEffectBank::RestoreDeviceGain(holder);
}

int NFS_THISCALL CreateConstantEffect_ca7b0(
    void* self, unsigned channel, unsigned bank, void* const* device_holder,
    unsigned flags, unsigned duration, unsigned sample_period, unsigned gain,
    unsigned trigger_button, unsigned trigger_repeat, unsigned axis_count,
    unsigned axis_first, unsigned axis_second, int direction_first,
    int direction_second, int magnitude, unsigned start_delay,
    unsigned attack_level, unsigned attack_time, unsigned fade_level,
    unsigned fade_time, const void* guid) {
    ConstantEffectParameters parameters = {
        {flags, duration, sample_period, gain, trigger_button, trigger_repeat,
         axis_count, {axis_first, axis_second},
         {direction_first, direction_second}},
        magnitude,
        start_delay,
        {attack_level, attack_time, fade_level, fade_time},
    };
    return static_cast<ForceEffectBank*>(self)->CreateConstant(
        std::bit_cast<int>(channel), std::bit_cast<int>(bank),
        device_holder, parameters, guid);
}

int NFS_THISCALL UpdateConstantForce_ca940(
    void* self, unsigned channel, unsigned bank, unsigned flags,
    unsigned duration, unsigned sample_period, unsigned gain,
    unsigned trigger_button, unsigned trigger_repeat, unsigned axis_count,
    unsigned axis_first, unsigned axis_second, int direction_first,
    int direction_second, int magnitude, unsigned start_delay,
    unsigned attack_level, unsigned attack_time, unsigned fade_level,
    unsigned fade_time) {
    ConstantEffectParameters parameters = {
        {flags, duration, sample_period, gain, trigger_button, trigger_repeat,
         axis_count, {axis_first, axis_second},
         {direction_first, direction_second}},
        magnitude,
        start_delay,
        {attack_level, attack_time, fade_level, fade_time},
    };
    return static_cast<ForceEffectBank*>(self)->SetConstant(
        std::bit_cast<int>(channel), std::bit_cast<int>(bank),
        parameters);
}

}  // namespace nfs::input

namespace nfs::sweep29 {

void NFS_THISCALL RefreshSoundSlot_6d88b0(void* self, unsigned slot, int value) {
    static_cast<::nfs::input::ForceFeedbackChannels*>(self)->ApplyConstant(
        std::bit_cast<int>(slot), value);
}

}  // namespace nfs::sweep29

NFS_BIND_CODE(0x006d88b0, nfs::sweep29::RefreshSoundSlot_6d88b0);
NFS_DIAGNOSTIC_CODE(0x006d88b0, nfs::sweep29::RefreshSoundSlot_6d88b0);
NFS_BIND_CODE(0x006dc800, nfs::input::AccumulateSquareRumble_6dc800);
NFS_DIAGNOSTIC_CODE(0x006dc800, nfs::input::AccumulateSquareRumble_6dc800);
NFS_BIND_CODE(0x006d8e70, nfs::input::ScaleThenAccumulate_6d8e70);
NFS_DIAGNOSTIC_CODE(0x006d8e70, nfs::input::ScaleThenAccumulate_6d8e70);
NFS_BIND_CODE(0x006ca0c0, nfs::input::BuildSineTable_6ca0c0);
NFS_DIAGNOSTIC_CODE(0x006ca0c0, nfs::input::BuildSineTable_6ca0c0);
NFS_BIND_CODE(0x006ca630, nfs::input::SetForceGain_6ca630);
NFS_DIAGNOSTIC_CODE(0x006ca630, nfs::input::SetForceGain_6ca630);
NFS_BIND_CODE(0x006ca6c0, nfs::input::ForceGain_6ca6c0);
NFS_DIAGNOSTIC_CODE(0x006ca6c0, nfs::input::ForceGain_6ca6c0);
NFS_BIND_CODE(0x006ca740, nfs::input::RestoreFullForceGain_6ca740);
NFS_DIAGNOSTIC_CODE(0x006ca740, nfs::input::RestoreFullForceGain_6ca740);
NFS_BIND_CODE(0x006ca7b0, nfs::input::CreateConstantEffect_ca7b0);
NFS_DIAGNOSTIC_CODE(0x006ca7b0, nfs::input::CreateConstantEffect_ca7b0);
NFS_BIND_CODE(0x006ca940, nfs::input::UpdateConstantForce_ca940);
NFS_DIAGNOSTIC_CODE(0x006ca940, nfs::input::UpdateConstantForce_ca940);

namespace nfs::input {

void NFS_THISCALL AccumulateRumble_6d8c40(void* self, int index, int amount) {
    static_cast<ForceFeedbackChannels*>(self)->AccumulateConstant(index, amount);
}

}  // namespace nfs::input

NFS_BIND_CODE(0x006d8c40, nfs::input::AccumulateRumble_6d8c40);
NFS_DIAGNOSTIC_CODE(0x006d8c40, nfs::input::AccumulateRumble_6d8c40);

namespace nfs::input {

int NFS_THISCALL CreateRampEffect_d91f0(
    void* self, unsigned channel, unsigned bank, void* const* device_holder,
    unsigned flags, unsigned duration, unsigned sample_period, unsigned gain,
    unsigned trigger_button, unsigned trigger_repeat, unsigned axis_count,
    unsigned axis_first, unsigned axis_second, int direction_first,
    int direction_second, int ramp_start, int ramp_end, unsigned start_delay,
    const void* guid) {
    RampEffectParameters parameters = {
        {flags, duration, sample_period, gain, trigger_button, trigger_repeat,
         axis_count, {axis_first, axis_second},
         {direction_first, direction_second}},
        {ramp_start, ramp_end},
        start_delay,
    };
    return static_cast<ForceEffectBank*>(self)->CreateRamp(
        std::bit_cast<int>(channel), std::bit_cast<int>(bank),
        device_holder, parameters, guid);
}

void StopAllForces_516fb0() {
    ForceFeedbackChannels::StopAllForces();
}

}  // namespace nfs::input

namespace nfs::ai {

long NFS_THISCALL UpdateRamp_6d9340(
    void* self, int channel, int effect, unsigned flags, unsigned duration,
    unsigned sample_period, unsigned gain, unsigned trigger_button,
    unsigned trigger_repeat, unsigned axes, unsigned axis0, unsigned axis1,
    unsigned direction0, unsigned direction1, unsigned ramp_start,
    unsigned ramp_end, unsigned start_delay) {
    ::nfs::input::RampEffectParameters parameters = {
        {flags, duration, sample_period, gain, trigger_button, trigger_repeat,
         axes, {axis0, axis1},
         {std::bit_cast<int>(direction0), std::bit_cast<int>(direction1)}},
        {std::bit_cast<int>(ramp_start), std::bit_cast<int>(ramp_end)},
        start_delay,
    };
    return static_cast<::nfs::input::ForceEffectBank*>(self)->SetRamp(
        channel, effect, parameters);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x006d91f0, nfs::input::CreateRampEffect_d91f0);
NFS_DIAGNOSTIC_CODE(0x006d91f0, nfs::input::CreateRampEffect_d91f0);
NFS_BIND_CODE(0x006d9340, nfs::ai::UpdateRamp_6d9340);
NFS_DIAGNOSTIC_CODE(0x006d9340, nfs::ai::UpdateRamp_6d9340);
NFS_BIND_CODE(0x00516fb0, nfs::input::StopAllForces_516fb0);
NFS_DIAGNOSTIC_CODE(0x00516fb0, nfs::input::StopAllForces_516fb0);

namespace nfs::input {

int NFS_THISCALL QueryBankSlot_6d8510(void* self, int channel, int kind) {
    return static_cast<const ForceFeedbackChannels*>(self)->
        QueryForceState(channel, kind);
}

}  // namespace nfs::input

NFS_BIND_CODE(0x006d8510, nfs::input::QueryBankSlot_6d8510);
NFS_DIAGNOSTIC_CODE(0x006d8510, nfs::input::QueryBankSlot_6d8510);
