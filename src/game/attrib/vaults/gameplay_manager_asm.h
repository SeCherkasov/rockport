#pragma once

namespace nfs::attrib {
struct GameplayManager;

namespace detail {
// Native x86 frames load the current pointer in place, between callbacks or
// x87 operations. Ordinary readers use GameplayManager::Current().
extern GameplayManager* volatile currentGameplayManager __asm__("rockport_gameplay_manager_slot");
}
}  // namespace nfs::attrib
