#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x008B1EBC, a flow built on
// Speech::SpeechFlow (speech_speechflow.h holds +0x04..+0x0C), as its
// methods read it. Offsets are from the body at 0x00700780. This remains
// a partial field view; the subscription word at +0x1C stays raw.
// The word at +0x14 is read as a pointer and
// written as an integer, so it stays with the bodies.
// Further offsets (+0xC, +0x18, +0x1A) are from the bodies at 0x0070A200,
// 0x0070A380, 0x00719CC0, 0x00719F20, 0x0071A140 and 0x0071A1F0.
struct PursuitSpeechFlow {
    // Signed dispatch/state-packet values; names follow the owned step methods.
    // NoStep is only the dispatch no-op; modes2/3 retain numeric identities.
    enum class State : int {
        NoStep = -1,
        Ready = 0,
        Selection = 1,
        Spotting = 2,
        Engagement = 3,
        Escalation = 4,
        CopSpeech = 5,
        Pending = 6,
        Retirement = 7,
        ModeTwoExit = 8,
        ModeThreeExit = 9,
        Completion = 999,
    };

    // Literal callback/constructor profiles; inherited native SEH gaps remain open.
    static void* NFS_THISCALL Construct(void* self);
    static void NFS_THISCALL HandleEvent(void* self, void* message);
    static void NFS_THISCALL Destroy(void* self);

    // Reset keeps the virtual state transition and post-callback stores.
    static void NFS_THISCALL Reset(void* self);

    static void NFS_THISCALL Step(PursuitSpeechFlow* flow);

    static void NFS_THISCALL StepEscalation(PursuitSpeechFlow* flow);
    static void NFS_THISCALL StepCopSpeech(PursuitSpeechFlow* flow);
    static void NFS_THISCALL StepSpotting(PursuitSpeechFlow* flow);
    static void NFS_THISCALL StepEngagement(PursuitSpeechFlow* flow);

    static void NFS_THISCALL StepReady(PursuitSpeechFlow* flow);
    static void NFS_THISCALL StepSelection(PursuitSpeechFlow* flow);
    static void NFS_THISCALL StepPending(PursuitSpeechFlow* flow);
    static void NFS_THISCALL StepRetirement(PursuitSpeechFlow* flow);
    static void NFS_THISCALL StepModeTwoExit(PursuitSpeechFlow* flow);
    static void NFS_THISCALL StepModeThreeExit(PursuitSpeechFlow* flow);
    static void NFS_THISCALL StepCompletion(PursuitSpeechFlow* flow);

    // Selection algorithms operate on the explicit SoundAI context, not this layout.
    static void* SelectPursuer(void* speech, int mode)
        __attribute__((noipa, force_align_arg_pointer));
    static void* SelectActive(void* speech, int mode, unsigned char second)
        __attribute__((noipa, force_align_arg_pointer));
    static void* NFS_THISCALL SelectPursuerNative(void* speech, int mode)
        __attribute__((noipa, force_align_arg_pointer));
    static void* NFS_THISCALL SelectActiveNative(void*, int, unsigned char)
        __attribute__((naked, noipa));

    unsigned char pad_0[0xc];
    unsigned field_c;
    unsigned field_10;
    unsigned char pad_14[0x4];
    unsigned char field_18;
    unsigned char pad_19[0x1];
    short field_1a;

private:
    static void* SelectActiveArguments(void*, volatile void*)
        __attribute__((noipa, force_align_arg_pointer));
    void SelectSpeechChoice(unsigned char* speech, unsigned char* tuning);
    void PublishSelectedState();
    void BeginRetirement(void* ai);
    bool FinishRetirement(void* ai);
    void BeginCompletion(void* ai);
    void FinishCompletion();
    void BeginSpotting(unsigned char* speech);
    void HandoverSpottingCop(unsigned char* speech, void* cop);
    void PublishSpottingSelection(unsigned char* speech, void* cop);
    void FinishSpotting();
    bool SelectEngagementCop(unsigned char* speech);
    void PublishEngagement(unsigned char* speech);
    void FinishEngagement(unsigned char* speech);
    void BeginEscalation(unsigned char* speech);
    void BeginCopSpeech(unsigned char* speech);
    bool AdvanceCopSpeechDeadline(unsigned char* speech);
    void FinishPendingSpeech();
};
static_assert(offsetof(PursuitSpeechFlow, field_c) == 0xc);
static_assert(offsetof(PursuitSpeechFlow, field_10) == 0x10);
static_assert(offsetof(PursuitSpeechFlow, field_18) == 0x18);
static_assert(offsetof(PursuitSpeechFlow, field_1a) == 0x1a);

}  // namespace nfs::audio
