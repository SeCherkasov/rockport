#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
// Borrowed storage prefix released at 708A50, embedded at +58 by the accepted
// SpeechModule/Controller lifecycles. Neither its first word nor complete size
// is established here; the 70B230 destructor is exactly a release tail relay.
struct __attribute__((may_alias)) SpeechReaderStorage {
    unsigned unk_00;
    void** records;
    unsigned count;
    unsigned unk_0c;
    unsigned pending;

    // Full physical reply: zero for a null final array, otherwise FastMemFree's EAX.
    unsigned Release();
    static unsigned NFS_THISCALL ReleaseEntry(SpeechReaderStorage*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL DestroyEntry(SpeechReaderStorage*)
        __attribute__((naked, noipa));
};
static_assert(offsetof(SpeechReaderStorage, records) == 4);
static_assert(offsetof(SpeechReaderStorage, count) == 8);
static_assert(offsetof(SpeechReaderStorage, unk_0c) == 0xc);
static_assert(offsetof(SpeechReaderStorage, pending) == 0x10);
}  // namespace nfs::audio
