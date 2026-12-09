#pragma once

#include <cstddef>

namespace nfs::audio {

struct Speech_SpeechSampleData;

// The runtime-allocated eight-byte context transferred to the file queue.
struct SpeechSampleLoadRequest {
    void* volatile source;
    Speech_SpeechSampleData* volatile sample;

    static void Queue(Speech_SpeechSampleData* sample, void* source,
                      unsigned offset, volatile unsigned& offsetHome);
    void Complete();
};
static_assert(sizeof(SpeechSampleLoadRequest) == 8);
static_assert(offsetof(SpeechSampleLoadRequest, source) == 0);
static_assert(offsetof(SpeechSampleLoadRequest, sample) == 4);

// Compatible cdecl callback for the existing 7000F0 entry and queue packets.
void Retire_7000f0(void* context);

}  // namespace nfs::audio
