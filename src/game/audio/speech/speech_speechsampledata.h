#pragma once

#include "core/original.h"

#include <cstddef>

namespace nfs::audio {

// Speech::SpeechSampleData's accessed prefix. The factory reserves 0x40
// bytes before the optional payload; fields beyond +28 remain unnamed.
struct Speech_SpeechSampleData {
    unsigned field_0;
    unsigned char field_4;
    unsigned char pad_5[0x3];
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned char field_18;
    unsigned char field_19;
    unsigned char pad_1a[0x2];
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned field_28;

    static Speech_SpeechSampleData* Create(const void* record, unsigned owner, unsigned flag);
    Speech_SpeechSampleData* Initialize(const void* record, unsigned char flag);
    void PrepareForCache();
};
static_assert(offsetof(Speech_SpeechSampleData, field_0) == 0x0);
static_assert(offsetof(Speech_SpeechSampleData, field_4) == 0x4);
static_assert(offsetof(Speech_SpeechSampleData, field_8) == 0x8);
static_assert(offsetof(Speech_SpeechSampleData, field_c) == 0xc);
static_assert(offsetof(Speech_SpeechSampleData, field_10) == 0x10);
static_assert(offsetof(Speech_SpeechSampleData, field_14) == 0x14);
static_assert(offsetof(Speech_SpeechSampleData, field_18) == 0x18);
static_assert(offsetof(Speech_SpeechSampleData, field_19) == 0x19);
static_assert(offsetof(Speech_SpeechSampleData, field_1c) == 0x1c);
static_assert(offsetof(Speech_SpeechSampleData, field_20) == 0x20);
static_assert(offsetof(Speech_SpeechSampleData, field_24) == 0x24);
static_assert(offsetof(Speech_SpeechSampleData, field_28) == 0x28);

}  // namespace nfs::audio
