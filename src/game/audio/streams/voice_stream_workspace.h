#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

// The known prefix of the voice stream workspace (table 0x00898DD0).
// Lifecycle establishes the first fields; Start/Fill establish the ramp
// prefix through +0x40. No unobserved trailing allocation is described.
struct VoiceStreamWorkspace {
    unsigned table;
    unsigned bufferBegin;
    unsigned bufferSplit;
    int sampleCount;
    int transitionSamples;
    int blockSamples;
    int crossfadeSamples;
    int callbackHandle;
    int status;
    unsigned resetPending;
    unsigned unk_28;
    int readCursor;
    int currentStep;
    int targetStep;
    int blocksLeft;
    int owedSamples;
    float standing;

    struct __attribute__((may_alias)) Incoming {
        unsigned buffer;
        unsigned limit;
    };

    static VoiceStreamWorkspace* NFS_THISCALL Construct(
        VoiceStreamWorkspace* owner, unsigned buffer, unsigned limit);
    static VoiceStreamWorkspace* ConstructIncoming(
        VoiceStreamWorkspace* owner, volatile Incoming* incoming);
    static void NFS_THISCALL Destroy(VoiceStreamWorkspace* owner);
};
static_assert(offsetof(VoiceStreamWorkspace, table) == 0);
static_assert(offsetof(VoiceStreamWorkspace, bufferBegin) == 4);
static_assert(offsetof(VoiceStreamWorkspace, bufferSplit) == 8);
static_assert(offsetof(VoiceStreamWorkspace, sampleCount) == 0x0c);
static_assert(offsetof(VoiceStreamWorkspace, callbackHandle) == 0x1c);
static_assert(offsetof(VoiceStreamWorkspace, resetPending) == 0x24);
static_assert(offsetof(VoiceStreamWorkspace, unk_28) == 0x28);
static_assert(offsetof(VoiceStreamWorkspace, transitionSamples) == 0x10);
static_assert(offsetof(VoiceStreamWorkspace, blockSamples) == 0x14);
static_assert(offsetof(VoiceStreamWorkspace, crossfadeSamples) == 0x18);
static_assert(offsetof(VoiceStreamWorkspace, status) == 0x20);
static_assert(offsetof(VoiceStreamWorkspace, readCursor) == 0x2c);
static_assert(offsetof(VoiceStreamWorkspace, currentStep) == 0x30);
static_assert(offsetof(VoiceStreamWorkspace, targetStep) == 0x34);
static_assert(offsetof(VoiceStreamWorkspace, blocksLeft) == 0x38);
static_assert(offsetof(VoiceStreamWorkspace, owedSamples) == 0x3c);
static_assert(offsetof(VoiceStreamWorkspace, standing) == 0x40);
static_assert(sizeof(VoiceStreamWorkspace::Incoming) == 8);
static_assert(offsetof(VoiceStreamWorkspace::Incoming, limit) == 4);

} // namespace nfs::audio
