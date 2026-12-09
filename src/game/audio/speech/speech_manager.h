#pragma once
#include "core/original.h"

namespace nfs::audio {

// Speech::Manager's runtime callback routes module records, queues samples,
// and publishes the prepared event consumed by the speech sink.
class SpeechManager final {
public:
    static int Dispatch(void* record);
    static void PlayEvent(unsigned hash, int variant);
    // Native 4B8C80 ignores ECX and removes two stack words.
    static void NFS_STDCALL PlayEventEntry(unsigned, int) __attribute__((naked, noipa));
    static void Initialize(int mode);
    // Native cdecl entry retains the actual S4 until the late mode read.
    static void InitializeEntry(int) __attribute__((naked, noipa));

private:
    static void PlayEventIncoming(const volatile unsigned*, const volatile int*)
        __attribute__((noipa, force_align_arg_pointer));
    static void InitializeIncoming(volatile int*)
        __attribute__((noipa, force_align_arg_pointer));
    struct Record;
    struct PreparedEvent;

    static unsigned short PrepareEventState(Record* record);
    static bool QueueSample(Record* record, unsigned short heldTag);
    static void PublishEvent(Record* record);
};

} // namespace nfs::audio
