#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

// Speech::StrategyFlow, as its methods read it. Offsets are from the bodies
// at 0x007008E0, 0x0070A4B0, 0x0071A4B0, 0x0071E480; the size is not known
// (no constructor read). The words at +0x04..+0x0C are the Speech::SpeechFlow
// base (speech_speechflow.h); +0x10..+0x20 are written as integers and read
// as floats or bytes, so they stay with the bodies.
// Fields at +0x0, +0x4, +0x8, +0xC, +0x10, +0x3C, +0x40, +0x44 are from the
// bodies at 0x00707EB0 (their `this` traced to this class in the original:
// constructor, table slot or caller).
struct Speech_StrategyFlow {
    static void NFS_THISCALL Update(void* self);
    static bool NFS_THISCALL IsTransitionable(void* self);
    static void NFS_THISCALL Reset(void* self);
    static void NFS_THISCALL Terminal(void* self);
    static void NFS_THISCALL Outcome(void* self);
    static void NFS_THISCALL SoloCheck(void* self);
    static void NFS_THISCALL RequestBackup(void* self);

    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned char pad_14[0x10];
    unsigned field_24;
    unsigned field_28;
    unsigned field_2c;
    int field_30;
    int field_34;
    int field_38;
    void* field_3c;
    void* field_40;
    void* field_44;

private:
    static unsigned DispatchSlotForState(int state);
    void EvaluateOutcome(void* ai);
    static void GatherSoloPursuers(unsigned char* speech, void* body);
    void ResolveSoloCheck(unsigned char* speech, const unsigned* gathered);
    void PublishSoloSpeech(unsigned char* speech);
    static void GatherBackupPursuers(void* ai, void* body);
    void PublishBackupCall(void* ai, void* target, void* cop);
    void RetireBackupRequest();
    bool RefuseBackupCall(bool close);
    void WarnBackupCop(void* ai, void* cop);
    void CallBackupCop(void* ai, void* cop);
};
static_assert(offsetof(Speech_StrategyFlow, field_0) == 0x0);
static_assert(offsetof(Speech_StrategyFlow, field_4) == 0x4);
static_assert(offsetof(Speech_StrategyFlow, field_8) == 0x8);
static_assert(offsetof(Speech_StrategyFlow, field_c) == 0xc);
static_assert(offsetof(Speech_StrategyFlow, field_10) == 0x10);
static_assert(offsetof(Speech_StrategyFlow, field_24) == 0x24);
static_assert(offsetof(Speech_StrategyFlow, field_28) == 0x28);
static_assert(offsetof(Speech_StrategyFlow, field_2c) == 0x2c);
static_assert(offsetof(Speech_StrategyFlow, field_30) == 0x30);
static_assert(offsetof(Speech_StrategyFlow, field_34) == 0x34);
static_assert(offsetof(Speech_StrategyFlow, field_38) == 0x38);
static_assert(offsetof(Speech_StrategyFlow, field_3c) == 0x3c);
static_assert(offsetof(Speech_StrategyFlow, field_40) == 0x40);
static_assert(offsetof(Speech_StrategyFlow, field_44) == 0x44);

}  // namespace nfs::audio
