#pragma once
#include <cstddef>
#include "game/audio/mixer/one_pole_filter_stage.h"

namespace nfs::audio {
// Borrowed view of the existing 0x5c-byte mixer record table.
struct __attribute__((may_alias)) AudioChannelLevelState {
    unsigned char unk_00[0x40];
    void* stageChain;
    unsigned char unk_44[0x10];
    OnePoleFilterState* levelStage;
    unsigned char unk_58[4];
};
static_assert(sizeof(AudioChannelLevelState) == 0x5c);
static_assert(offsetof(AudioChannelLevelState, stageChain) == 0x40);
static_assert(offsetof(AudioChannelLevelState, levelStage) == 0x54);

struct __attribute__((may_alias)) AudioChannelGroup {
    unsigned char count;
    unsigned char unk_01[3];
    // Signed channel shorts follow at +4; the native count is read afresh.
};
static_assert(sizeof(AudioChannelGroup) == 4);

class AudioChannelLevels final {
public:
    // Full native physical reply, with no added status interpretation.
    static unsigned Set(int channel, float level) __attribute__((naked, noipa));
    static unsigned SetGroup(AudioChannelGroup*, int value) __attribute__((naked, noipa));
private:
    static unsigned SetIncoming(volatile unsigned* input)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned SetGroupIncoming(volatile unsigned* input)
        __attribute__((noipa, force_align_arg_pointer));
};
} // namespace nfs::audio
