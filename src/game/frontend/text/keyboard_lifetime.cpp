#include "game/frontend/text/fekeyboard.h"

#include "game/memory/runtime_memory.h"
#include "game/frontend/original_data/objects.h"

namespace nfs::frontend {
// Captures the accepted base destructor's physical EAX without void narrowing.
extern "C" unsigned NFS_THISCALL KeyboardDestroyBaseReply(void* self);

unsigned NFS_THISCALL __attribute__((noipa, force_align_arg_pointer))
FEKeyboard::Destroy(FEKeyboard* self) {
    static_cast<volatile FEKeyboard*>(self)->field_0 = NFS_AT(rdata_008A2694, 0x1c);
    return KeyboardDestroyBaseReply(self);
}

void* FEKeyboard::ReleaseStorageBorrowed(const volatile unsigned char& lateFlags,
                                        volatile unsigned& releaseArgument) {
    // Delete calls this stage only after successful base destruction. Native has
    // no separate unwind release credit: a throwing destructor skips deallocation.
    if ((lateFlags & 1u) != 0) {
        releaseArgument = reinterpret_cast<unsigned>(this);
        ::nfs::memory::runtime::Release(this);
    }
    return this;
}
}  // namespace nfs::frontend
