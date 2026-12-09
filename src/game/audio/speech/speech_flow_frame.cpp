#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/effects/playback_gain.h"
#include "game/audio/speech/speech_flow_controller.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::audio {
void NFS_THISCALL Step_700ed0(void* self);
}  // namespace nfs::audio
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::message {
void NFS_THISCALL Expire_700e10(void* self);
}  // namespace nfs::message
namespace nfs::nis {
void NFS_THISCALL BlendModeTimers_71b4e0(void* self);
void NFS_THISCALL ReviewModeTimers_71b740(void* self);
void NFS_THISCALL WeighModeTimers_71b1a0(void* self);
}  // namespace nfs::nis



namespace nfs::audio {
namespace {
template <class T>
inline T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// The sub-steps and the closing virtual: thiscall, bare `ret`, no stack
// arguments in every one of them.
using StepFn = void NFS_THISCALL(void* self);

// 0x005CC240 -- the string hash; cdecl, bare `ret`, one argument.
using HashFn = unsigned(const char* text);

// 0x00405DA0 -- thiscall, `ret 0x10`: the storage in ecx, four words on the
// stack landing at +0x10 (as a byte), +0x14, +0x18 and +0x1C of a thirty-two
// byte record, and the storage itself back in eax.
using MakeFn = void* NFS_THISCALL(void* storage, int kind, int first,
                                  int second, int third);

// 0x0065FAF0 -- thiscall, bare `ret`, no stack arguments.
using SendFn = void NFS_THISCALL(void* message);


} // namespace

__attribute__((naked, noipa)) unsigned char NFS_THISCALL SpeechFlowControllerDefaultSlot2(const SpeechFlowController*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

// 71F4A0: native4 void thiscall0/RET0. The partial owner's literal identity and
// raw field layout stay unchanged; only its complete frame operation is named.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL SpeechFlowController::StepFrame(SpeechFlowController* object) {
    void* const self = object;
    if (!object->CanStepFrame()) {
        object->CloseFrame();
        return;
    }
    const int code = At<int>(self, 4u);
    if (code != -1) {
        object->RefreshFrameMetrics();
    }
    object->DispatchFrameState(code);

    if (object->field_4c != 0) {
        const int settled = At<int>(self, 4u);
        if (settled != 0x14d && settled != 0x3e7 && settled != -1) {
            object->field_4c = 0;
        }
    }

    if (At<int>(self, 4u) == -1) {
        return;
    }

    object->PublishFrameControl();
}

bool SpeechFlowController::CanStepFrame() {
    if (PlaybackGain(static_cast<const EAXSound*>(NFS_OBJ(bss_00911FA8, .field_00))) ==
        Constant(NFS_AT(sharedFloatZero))) {
        return false;
    }
    if (At<void*>(At<void*>(NFS_OBJ(bss_00911FA8, .field_00), 0x24u), 0x28u) ==
        nullptr) {
        return false;
    }
    if (Global<int>(NFS_AT(bss_009922AC)) != 0) {
        return false;
    }

    return true;
}

void SpeechFlowController::CloseFrame() {
    void* const self = this;
    if (At<int>(self, 4u) == -1) {
        return;
    }
    void* const* const table = *static_cast<void* const* const*>(self);
    reinterpret_cast<StepFn*>(table[0x14u / 4u])(self);
}

// Keep both timing expressions and every whole smoothing chain together.
// No floating value is returned or passed across a new private stage boundary.
void SpeechFlowController::RefreshFrameMetrics() {
    void* const self = this;
    auto* const object = this;
    void* const source = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));

    At<float>(self, 0x24u) = static_cast<float>(
        static_cast<long double>(static_cast<int>(
            Global<volatile unsigned>(NFS_AT(publishedWorldClockTicks)) - object->field_18)) *
        Constant(NFS_AT(sharedQuarterMillisecond)));
    // Publish the first elapsed float before the second clock observation.
    asm volatile("" ::: "memory");
    object->field_48 = static_cast<float>(
        static_cast<long double>(static_cast<int>(
            Global<volatile unsigned>(NFS_AT(publishedWorldClockTicks)) - object->field_20)) *
        Constant(NFS_AT(sharedQuarterMillisecond)));

    int span = 0;
    unsigned char* const begin = At<unsigned char*>(source, 0xecu);
    if (begin != nullptr) {
        span = static_cast<int>(At<unsigned char*>(source, 0xf0u) - begin) >>
               2;
    }
    At<float>(self, 0x2cu) = static_cast<float>(
        static_cast<long double>(static_cast<unsigned>(span)) *
            Constant(NFS_AT(earlySharedFloat0p03)) +
        Wide(At<float>(self, 0x2cu)) * Constant(NFS_AT(rdata_008A0BA4)));

    At<float>(self, 0x30u) = static_cast<float>(
        static_cast<long double>(
            static_cast<int>(At<short>(source, 0x148u))) *
            Constant(NFS_AT(earlySharedFloat0p03)) +
        Wide(At<float>(self, 0x30u)) * Constant(NFS_AT(rdata_008A0BA4)));

    At<float>(self, 0x34u) = static_cast<float>(
        Wide(At<float>(source, 0x108u)) * Constant(NFS_AT(earlySharedFloat0p05)) +
        Wide(At<float>(self, 0x34u)) * Constant(NFS_AT(sharedFloat0p95)));

    const float gate = At<float>(source, 0x13cu);
    const float sample =
        gate > Constant(NFS_AT(sharedFloatZero)) ? gate : At<float>(self, 0x38u);
    At<float>(self, 0x38u) = static_cast<float>(
        Wide(sample) * Constant(NFS_AT(earlySharedFloat0p03)) +
        Wide(At<float>(self, 0x38u)) * Constant(NFS_AT(rdata_008A0BA4)));
}

// Dispatch uses the state captured before smoothing, never a new read here.
void SpeechFlowController::DispatchFrameState(int code) {
    void* const self = this;
    if (code > 0x14d) {
        if (code == 0x3e7) {
            ::nfs::Named<StepFn>(&::nfs::audio::Step_700ed0)(self);
        }
    } else if (code == 0x14d) {
        ::nfs::Named<StepFn>(&::nfs::message::Expire_700e10)(self);
    } else {
        switch (code) {
            case 0:
                ::nfs::Named<StepFn>(&::nfs::nis::WeighModeTimers_71b1a0)(self);
                break;
            case 1:
                ::nfs::Named<StepFn>(&::nfs::nis::BlendModeTimers_71b4e0)(self);
                break;
            case 2:
                ::nfs::Named<StepFn>(&::nfs::nis::ReviewModeTimers_71b740)(self);
                break;
            case 3:
                SpeechFlowController::EvaluateStateDecision(this);
                break;
            default:
                break;
        }
    }
}

void SpeechFlowController::PublishFrameControl() {
    void* const self = this;
    const int level = ::nfs::math::IntegerConversion::ToInt32(Wide(At<float>(self, 0x28u)) *
                                         Constant(NFS_AT(sharedSignedByteMaximum)));
    const unsigned key = ::nfs::Named<HashFn>(&::nfs::HashString)(
        reinterpret_cast<const char*>(NFS_AT(rdata_00899B68)));

    unsigned message[8];
    void* const built =
        ::nfs::CodeAt<MakeFn>(0x00405da0u)(message, 0, 0, level, 0);
    At<unsigned>(built, 4u) = key;
    ::nfs::Named<SendFn>(&::nfs::frontend::Hermes_Message_Deliver)(built);
}

} // namespace nfs::audio

NFS_BIND_CODE(0x0071f4a0, nfs::audio::SpeechFlowController::StepFrame);
NFS_DIAGNOSTIC_CODE(0x0071f4a0, nfs::audio::SpeechFlowController::StepFrame);

NFS_BIND_CODE(0x00700ef0, nfs::audio::SpeechFlowControllerDefaultSlot2);
NFS_DIAGNOSTIC_CODE(0x00700ef0, nfs::audio::SpeechFlowControllerDefaultSlot2);
