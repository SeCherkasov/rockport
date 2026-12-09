#pragma once
#include "core/original.h"

namespace nfs::audio {
// Per-bank recent-entry history and the current bitmap slice.
class MessageBankRowState final {
public:
    static void Push(void* record, unsigned char value);
    static unsigned FindRecent(void* record, unsigned value);
    static void ClearBitmap(void* record);
    static void MarkBitmapRange(void* record);
private:
    typedef unsigned Word __attribute__((may_alias));
    static void PushIncoming(volatile Word* input);
    static unsigned FindRecentIncoming(volatile Word* input);
};
} // namespace nfs::audio
