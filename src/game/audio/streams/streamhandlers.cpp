#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {

// 0x00827AC9: the codec release door (audio/codecallocator.cpp), cdecl,
// one word.
using CodecFree68Fn = void*(void* block);

// 0x008268FD, 23 bytes. A deleting wrapper with nothing to destroy: with
// bit 0 of `flags` the object goes back through 0x00827AC9. Answers
// `self`. No caller or reference in the image; the placement is by the
// callee, the codec layer's release door. Thiscall, one word, `ret 0x4`.
void* NFS_THISCALL Delete_8268fd(void* self, unsigned flags) {
    if ((flags & 1u) != 0u) {
        ::nfs::CodeAt<CodecFree68Fn>(0x00827ac9u)(self);
    }
    return self;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008268fd, nfs::audio::Delete_8268fd);
NFS_DIAGNOSTIC_CODE(0x008268fd, nfs::audio::Delete_8268fd);
