#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/speech_flow_controller.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

inline long double Wide(float value) { return value; }

// Own virtual slot3: thiscall1, RET4; dynamic dispatch is retained.
using PostFn = void NFS_THISCALL(void* self, int code);
inline PostFn* Post(void* self) {
    return (*reinterpret_cast<PostFn* const* const*>(self))[3];
}

// 700DB0 takes one float DWORD, RET4; its wide ST0 reply is discarded.
using AdvanceFn = long double NFS_THISCALL(void* self, float wanted);
} // namespace

// 704A20: native4 void thiscall1(source pointer)/RET4.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL SpeechFlowController::ApplyMode(SpeechFlowController* object,
                                         void* source) {
    const int mode = At<int>(source, 0x10);
    object->field_3c = mode;
    switch (mode) {
    case -1:
    case 0:
    case 5:
    case 6:
    case 7:
    case 8:
        object->AssignModeState(0x3e7);
        break;
    case 1:
        object->AssignModeState(1);
        break;
    case 2:
        object->AssignModeState(3);
        break;
    case 3:
        object->AssignModeState(2);
        break;
    case 4:
        object->AssignModeState(0);
        break;
    default:
        break;
    }
}

void SpeechFlowController::AssignModeState(int state) {
    if (At<int>(this, 0x04) != state) {
        At<int>(this, 0x08) = At<int>(this, 0x04);
    }
    At<int>(this, 0x04) = state;
}

// 704B30: native4 void thiscall0/RET0. Capture pursuit before tally stores.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL SpeechFlowController::EvaluateStateDecision(SpeechFlowController* object) {
    void* const pursuit = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    object->UpdateDecisionTally();
    if (At<int>(pursuit, 0x1d4) == 2) {
        Post(object)(object, 0x3e7);
        return;
    }
    object->AdvanceDecisionControl();
    object->PublishPursuitDecision(pursuit);
}

void SpeechFlowController::UpdateDecisionTally() {
    int tally = 0;
    if (At<float>(this, 0x24) < Global<const float>(NFS_AT(sharedFloatFive))) {
        tally = At<int>(this, 0x0c);
        At<int>(this, 0x0c) = tally + 1;
    }
    // Original increment/restore: unordered comparison takes the zero arm.
    At<int>(this, 0x0c) = tally;
}

void SpeechFlowController::AdvanceDecisionControl() {
    const float wanted =
        At<float>(this, 0x34) > Global<const float>(NFS_AT(sharedFloatTen))
            ? 1.0f : 0.0f;
    ::nfs::CodeAt<AdvanceFn>(0x00700db0u)(this, wanted);
}

void SpeechFlowController::PublishPursuitDecision(void* pursuit) {
    // The provider may change pursuit/state; read again after it returns.
    if (At<int>(pursuit, 0x1d4) == 0) {
        if (At<float>(pursuit, 0x13c) <=
            Global<const float>(NFS_AT(earlySharedFloatFifty))) {
            Post(this)(this, 1);
        } else {
            Post(this)(this, 0);
            ::nfs::StoreWord(this, 0x28, 0x3f4ccccdu);
        }
        return;
    }
    // Keep the entire wide multiply/compare together; no FP stage handoff.
    if (Wide(At<float>(this, 0x44)) *
            Global<const float>(NFS_AT(rdata_00899D6C)) < At<float>(this, 0x34)) {
        Post(this)(this, 2);
    }
}

} // namespace nfs::audio

NFS_BIND_CODE(0x00704a20, nfs::audio::SpeechFlowController::ApplyMode);
NFS_DIAGNOSTIC_CODE(0x00704a20, nfs::audio::SpeechFlowController::ApplyMode);
NFS_BIND_CODE(0x00704b30, nfs::audio::SpeechFlowController::EvaluateStateDecision);
NFS_DIAGNOSTIC_CODE(0x00704b30, nfs::audio::SpeechFlowController::EvaluateStateDecision);
