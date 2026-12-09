#pragma once
#include "core/original.h"

namespace nfs::audio {
// Intrusive doubly linked nodes use next+0/previous+4 and a separate head word.
class AudioNodeList final {
public:
    static void* NFS_THISCALL PushFront(void* list, void* node);
    // The independent fixups promise no result, matching existing callers.
    static void NFS_THISCALL Unlink(void* list, void* node);
};
} // namespace nfs::audio
