#pragma once

#include "core/original.h"

namespace nfs::frontend {
// A separate gamepad page preserves every original page ID and resource.
inline constexpr unsigned kGamepadOptionsPage = 10;
inline constexpr unsigned kGamepadOptionsTitle = 0xd63df85cu;
inline constexpr unsigned kExtendedOptionsPage = 11;
inline constexpr unsigned kExtendedOptionsTitle = 0x45787465u;
inline const char* PortOptionsText(unsigned hash) {
    if (hash == kGamepadOptionsTitle) return "Gamepad options";
    if (hash == kExtendedOptionsTitle) return "Extended";
    return nullptr;
}
void NFS_THISCALL BuildPortControlRows(void* self);
void NFS_THISCALL BuildExtendedOptionsRows(void* self);
}
