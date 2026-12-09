#pragma once

#include "core/original.h"

namespace nfs::frontend {

// Presentation of a memory-card prompt. The screen is borrowed; no complete
// screen size, constructor or destruction contract is implied by this service.
class MemcardPromptText final {
public:
    static int NFS_THISCALL SetText(void* screen, const char* text);
    static int NFS_THISCALL ChooseDuration(void* screen, const unsigned short* text);
    static int NFS_THISCALL ShowCorruptProfile(void* screen);
};

} // namespace nfs::frontend
