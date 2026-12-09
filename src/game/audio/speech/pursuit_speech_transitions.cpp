#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/legacy/soundai.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
bool NFS_THISCALL IsCopSpeechBusy_4bac70(void* self);
using IsCopSpeechBusy_4bac70Fn = bool NFS_THISCALL(void* self);
bool IsVehicleTypeOK_7050d0();
unsigned char NFS_THISCALL Assign_713310(void* self, void* cop);
}
namespace nfs::math { long double RandomScaled(float scale); }
namespace nfs::nis {
unsigned NFS_THISCALL EAXDispatch_VehicleDescription(void* self);
unsigned NFS_THISCALL Sink_717190(void* self);
}
namespace nfs::sweep03 { bool NFS_THISCALL RangeCheck1A4_1A8(void* self); }
namespace nfs::sweep28 {
}
namespace nfs::sweepK {
unsigned NFS_THISCALL EmitDispPursuitEscalation_7171e0(void* self);
}

namespace nfs::audio {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using StateFn = void NFS_THISCALL(void* self, int state);
using SinkFn = unsigned NFS_THISCALL(void* self);
} // namespace

// 71A140: native4 void thiscall0/RET0; pursuit context is captured first.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::StepEscalation(PursuitSpeechFlow* flow) {
    unsigned char* const speech =
        *reinterpret_cast<unsigned char* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (flow->field_c == 0u) {
        flow->BeginEscalation(speech);
        return;
    }
    flow->FinishPendingSpeech();
}

// 71A1F0: native4 void thiscall0/RET0; no FP value crosses a stage boundary.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::StepCopSpeech(PursuitSpeechFlow* flow) {
    unsigned char* const speech =
        *reinterpret_cast<unsigned char* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (flow->field_c == 0u) {
        flow->BeginCopSpeech(speech);
        return;
    }
    if (!flow->AdvanceCopSpeechDeadline(speech)) {
        flow->FinishPendingSpeech();
    }
}

void PursuitSpeechFlow::BeginEscalation(unsigned char* speech) {
    auto* const obj = this;
    const int level = At<int>(speech, 0x1a8);
    if (level > 0 && level < 0x51 && At<unsigned>(speech, 0x1a4) != 0u) {
        ::nfs::Named<SinkFn>(&::nfs::sweepK::EmitDispPursuitEscalation_7171e0)(At<void*>(speech, 0xd8));
    } else {
        ::nfs::Named<SinkFn>(&::nfs::nis::Sink_717190)(At<void*>(speech, 0xd8));
    }
    const unsigned* const vehicles = At<const unsigned*>(speech, 0x230);
    using FitFn = bool();
    if (vehicles != nullptr && *vehicles != 0u &&
        ::nfs::Named<FitFn>(&::nfs::audio::IsVehicleTypeOK_7050d0)()) {
        ::nfs::Named<SinkFn>(&::nfs::nis::EAXDispatch_VehicleDescription)(At<void*>(speech, 0xd8));
    }
    ++obj->field_c;
    return;
}

void PursuitSpeechFlow::BeginCopSpeech(unsigned char* speech) {
    void* const self = this;
    auto* const obj = this;
    if (At<unsigned>(speech, 0x1d4) != 0u) {
        Slot<StateFn>(self, 0xc)(self, static_cast<int>(State::Pending));
        return;
    }
    using AcceptFn = unsigned char NFS_THISCALL(void* self, void* cop);
    void* const cop = ::nfs::audio::SoundAI::FindClosestCop(speech, 1, 1);
    if (cop != nullptr &&
        ::nfs::Named<AcceptFn>(&::nfs::audio::Assign_713310)(speech, cop) != 0 &&
        At<int>(self, 0x10) != 4) {
        using IdFn = unsigned NFS_THISCALL(void* self);
        using ByteSlotFn = unsigned char NFS_THISCALL(void* self);
        using PlainSlotFn = void NFS_THISCALL(void* self);
        bool speak = true;
        if (At<int>(self, 0x10) != 0) {
            void* const last = At<void*>(self, 0x14);
            if (last == nullptr) {
                speak = false;
            } else {
                const unsigned id = Slot<IdFn>(cop, 0x30)(cop);
                speak = Slot<IdFn>(last, 0x30)(last) != id;
            }
        }
        if (speak) {
            if (((At<unsigned>(speech, 0x54) >> 5) & 1u) == 0u &&
                Slot<ByteSlotFn>(cop, 0x19c)(cop) != 0) {
                Slot<PlainSlotFn>(cop, 0x11c)(cop);
            } else {
                Slot<PlainSlotFn>(cop, 0x140)(cop);
            }
        }
        if (At<int>(self, 0x10) != 0) {
            using DrawFn = long double(float scale);
            using CheckFn = bool NFS_THISCALL(void* self);
            if (::nfs::Named<DrawFn>(&::nfs::math::RandomScaled)(1.0f) >
                    *reinterpret_cast<const float*>(NFS_AT(sharedFloatHalf)) &&
                ::nfs::Named<CheckFn>(&::nfs::sweep03::RangeCheck1A4_1A8)(speech)) {
                ::nfs::Named<SinkFn>(&::nfs::sweepK::EmitDispPursuitEscalation_7171e0)(
                    At<void*>(speech, 0xd8));
            } else {
                ::nfs::Named<SinkFn>(&::nfs::nis::Sink_717190)(
                    At<void*>(speech, 0xd8));
            }
        }
    }
    ++obj->field_c;
    return;
}

// Keep signed elapsed, wide multiplication and ordered comparison together.
bool PursuitSpeechFlow::AdvanceCopSpeechDeadline(unsigned char* speech) {
    void* const self = this;
    auto* const obj = this;
    const int elapsed = *reinterpret_cast<const int*>(NFS_AT(publishedWorldClockTicks)) -
                        At<int>(speech, 0x214);
    unsigned char* const tuning = At<unsigned char*>(speech, 0x184);
    const int choice = At<int>(self, 0x10);
    if (static_cast<long double>(elapsed) *
                *reinterpret_cast<const float*>(NFS_AT(sharedQuarterMillisecond)) >=
            At<float>(tuning, 0x90) &&
        choice != 1 && choice != 5) {
        obj->field_c = 0u;
        Slot<StateFn>(self, 0xc)(self, static_cast<int>(State::Retirement));
        return true;
    }
    return false;
}

// Shared normal completion keeps the pending recheck after the busy callback.
void PursuitSpeechFlow::FinishPendingSpeech() {
    void* const self = this;
    auto* const obj = this;
    void* const speaker = *reinterpret_cast<void* const*>(NFS_AT(bss_00992230));
    if (speaker != nullptr) {
        if (((At<unsigned>(speaker, 0x28) >> 3) & 1u) != 0u) {
            return;
        }
        using BusyFn = unsigned char NFS_THISCALL(void* self);
        if (::nfs::Named<::nfs::audio::IsCopSpeechBusy_4bac70Fn>(&::nfs::audio::IsCopSpeechBusy_4bac70)(
                At<unsigned char*>(speaker, 0x2c) + 4) == 0) {
            return;
        }
    }
    if (obj->field_c != 0u) {
        using StateFn = void NFS_THISCALL(void* self, int state);
        Slot<StateFn>(self, 0xc)(self, static_cast<int>(State::Completion));
        obj->field_c = 0u;
    }
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0071a140, nfs::audio::PursuitSpeechFlow::StepEscalation);
NFS_DIAGNOSTIC_CODE(0x0071a140, nfs::audio::PursuitSpeechFlow::StepEscalation);
NFS_BIND_CODE(0x0071a1f0, nfs::audio::PursuitSpeechFlow::StepCopSpeech);
NFS_DIAGNOSTIC_CODE(0x0071a1f0, nfs::audio::PursuitSpeechFlow::StepCopSpeech);
