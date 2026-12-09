#pragma once

#include <cstddef>

namespace nfs::audio {

// Shared prefix of the speech sources. The constructors install table
// 008B1D98 first, then specialize it. The prefix does not describe the
// allocation size of any derived source.
struct __attribute__((may_alias)) SpeechTargetState {
    unsigned char unk_00[0xc];
    unsigned eventTargetWord;
    unsigned unk_10;
    unsigned unk_14;
    unsigned unk_18;
    unsigned char positionWords[0xc];
    unsigned targetSizeBits;
    unsigned unk_2c;
    unsigned unk_30;
    unsigned char unk_34;
    unsigned char hasTarget;
    unsigned char targetUpdated;
};
static_assert(offsetof(SpeechTargetState, eventTargetWord) == 0xc);
static_assert(offsetof(SpeechTargetState, unk_10) == 0x10);
static_assert(offsetof(SpeechTargetState, unk_14) == 0x14);
static_assert(offsetof(SpeechTargetState, unk_18) == 0x18);
static_assert(offsetof(SpeechTargetState, targetSizeBits) == 0x28);
static_assert(offsetof(SpeechTargetState, unk_2c) == 0x2c);
static_assert(offsetof(SpeechTargetState, unk_30) == 0x30);
static_assert(offsetof(SpeechTargetState, unk_34) == 0x34);
static_assert(offsetof(SpeechTargetState, hasTarget) == 0x35);
static_assert(offsetof(SpeechTargetState, targetUpdated) == 0x36);

}  // namespace nfs::audio
