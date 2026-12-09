#include "game/audio/speech/pursuit_speech_flow.h"
#include "core/hook.h"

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
} // namespace

// 71E3F0: native4 void thiscall0/RET0, vtable008B1EBC slot1.
// Read the existing signed DWORD at+04 without changing the partial layout.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::Step(PursuitSpeechFlow* flow) {
    using StateFn = void NFS_THISCALL(void* self, int state);
    switch (static_cast<State>(At<int>(flow, 0x4))) {
    case State::NoStep:
        return;
    case State::Ready:
        StepReady(flow);
        return;
    case State::Selection:
        StepSelection(flow);
        return;
    case State::Spotting:
        StepSpotting(flow);
        return;
    case State::Engagement:
        StepEngagement(flow);
        return;
    case State::Escalation:
        StepEscalation(flow);
        return;
    case State::CopSpeech:
        StepCopSpeech(flow);
        return;
    case State::Pending:
        StepPending(flow);
        return;
    case State::Retirement:
        StepRetirement(flow);
        return;
    case State::ModeTwoExit:
        StepModeTwoExit(flow);
        return;
    case State::ModeThreeExit:
        StepModeThreeExit(flow);
        return;
    case State::Completion:
        StepCompletion(flow);
        return;
    default:
        Slot<StateFn>(flow, 0xc)(flow, static_cast<int>(State::Ready));
        return;
    }
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0071e3f0, nfs::audio::PursuitSpeechFlow::Step);
NFS_DIAGNOSTIC_CODE(0x0071e3f0, nfs::audio::PursuitSpeechFlow::Step);
