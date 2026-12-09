#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

// The class whose vtable is at 0x008B1F4C, a flow built on
// Speech::SpeechFlow (speech_speechflow.h holds +0x04..+0x0C), as its
// methods read it. Offsets are from the bodies at 0x00700F00, 0x00704C00,
// 0x0071F4A0; constructor70D880 initializes this prefix. The words at
// +0x24..+0x38 are written as integers and read as floats, so they stay
// with the bodies.
// Further fields are from the bodies at 0x0070D880.
struct SpeechFlowController {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned char field_10;
    unsigned char pad_11[0x3];
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned field_28;
    unsigned field_2c;
    unsigned field_30;
    unsigned field_34;
    unsigned field_38;
    int field_3c;
    unsigned char field_40;
    unsigned char pad_41[0x3];
    unsigned field_44;
    float field_48;
    unsigned char field_4c;
    unsigned char field_4d;
    unsigned char pad_4e[0x2];
    unsigned field_50;
    unsigned field_54;
    unsigned field_58;
    unsigned field_5c;
    unsigned field_60;

    static SpeechFlowController* NFS_THISCALL Construct(SpeechFlowController* object);
    static void NFS_THISCALL EnterState(SpeechFlowController* object, int next);
    static void NFS_THISCALL ApplyMode(SpeechFlowController* object, void* source);
    static void NFS_THISCALL EvaluateStateDecision(SpeechFlowController* object);

    // Per-frame flow state, smoothing and Control message publication (71F4A0).
    static void NFS_THISCALL StepFrame(SpeechFlowController* object);

private:
    void AssignModeState(int state);
    void UpdateDecisionTally();
    void AdvanceDecisionControl();
    void PublishPursuitDecision(void* pursuit);
    void InitializeFlowFields();
    void RegisterFlowEvents();
    bool BeginTransition(int next, void*& pursuit);
    bool SelectTransitionKind(int next, void* pursuit, unsigned& kind);
    void PublishTransition(unsigned kind);
    bool CanStepFrame();
    void CloseFrame();
    void RefreshFrameMetrics();
    void DispatchFrameState(int code);
    void PublishFrameControl();
};
static_assert(offsetof(SpeechFlowController, field_0) == 0x0);
static_assert(offsetof(SpeechFlowController, field_4) == 0x4);
static_assert(offsetof(SpeechFlowController, field_8) == 0x8);
static_assert(offsetof(SpeechFlowController, field_c) == 0xc);
static_assert(offsetof(SpeechFlowController, field_10) == 0x10);
static_assert(offsetof(SpeechFlowController, field_14) == 0x14);
static_assert(offsetof(SpeechFlowController, field_18) == 0x18);
static_assert(offsetof(SpeechFlowController, field_1c) == 0x1c);
static_assert(offsetof(SpeechFlowController, field_20) == 0x20);
static_assert(offsetof(SpeechFlowController, field_24) == 0x24);
static_assert(offsetof(SpeechFlowController, field_28) == 0x28);
static_assert(offsetof(SpeechFlowController, field_2c) == 0x2c);
static_assert(offsetof(SpeechFlowController, field_30) == 0x30);
static_assert(offsetof(SpeechFlowController, field_34) == 0x34);
static_assert(offsetof(SpeechFlowController, field_38) == 0x38);
static_assert(offsetof(SpeechFlowController, field_3c) == 0x3c);
static_assert(offsetof(SpeechFlowController, field_40) == 0x40);
static_assert(offsetof(SpeechFlowController, field_44) == 0x44);
static_assert(offsetof(SpeechFlowController, field_48) == 0x48);
static_assert(offsetof(SpeechFlowController, field_4c) == 0x4c);
static_assert(offsetof(SpeechFlowController, field_4d) == 0x4d);
static_assert(offsetof(SpeechFlowController, field_50) == 0x50);
static_assert(offsetof(SpeechFlowController, field_54) == 0x54);
static_assert(offsetof(SpeechFlowController, field_58) == 0x58);
static_assert(offsetof(SpeechFlowController, field_5c) == 0x5c);
static_assert(offsetof(SpeechFlowController, field_60) == 0x60);

}  // namespace nfs::audio
