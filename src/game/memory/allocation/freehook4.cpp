#include "core/hook.h"
#include "core/original.h"

// One more byte copy of the relay to the game's free hook at 0x008EE4D4
// (memory/freehook.cpp), registered against Free_445280 like the seven in
// memory/freehook3.cpp. It sits next to the original at 0x00445280 and has
// no reference left in the image.

namespace nfs::memory {

// memory/freehook.cpp.
void Free_445280(void* block, unsigned bytes);

}  // namespace nfs::memory

// 0x00445240, 6 bytes: `jmp [0x008EE4D4]`, as 0x00445280.
NFS_BIND_CODE(0x00445240, nfs::memory::Free_445280);
NFS_DIAGNOSTIC_CODE(0x00445240, nfs::memory::Free_445280);
