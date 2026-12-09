#include "game/runtime/frame_deferral.h"

#include "core/hook.h"

namespace nfs::game {

// 6CB560 is XOR EAX,EAX; RET in the original. Its caller supplies four cdecl
// words, but the provider neither reads them nor runs synchronous fallback.
unsigned FrameDeferral::Submit(unsigned, unsigned, unsigned, unsigned) {
    return 0;
}

}  // namespace nfs::game

NFS_BIND_CODE(0x006cb560, nfs::game::FrameDeferral::Submit);
NFS_DIAGNOSTIC_CODE(0x006cb560, nfs::game::FrameDeferral::Submit);
