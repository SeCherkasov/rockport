#include "core/hook.h"
#include "core/original.h"
#include "game/render/resources/retirement.h"

// The ring of texture records headed at 0x00987EC0
// (render/textureinfoplatinterface.cpp links them in).

namespace nfs::render {

// 0x006CF9B0, 26 bytes. Walks the ring from the head's first link until it
// comes back to the head, and answers the head. Nothing is done per record
// (the loop body is empty in the image), but every link is read as the
// original reads it. cdecl, no arguments, `ret`.
void* WalkTextureRing_6cf9b0() {
    void* const head = &ResourceRetirement::TextureRecords();
    void* node = *static_cast<void* volatile*>(head);
    while (node != head) {
        node = *static_cast<void* volatile*>(node);
    }
    return node;
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006cf9b0, nfs::render::WalkTextureRing_6cf9b0);
NFS_DIAGNOSTIC_CODE(0x006cf9b0, nfs::render::WalkTextureRing_6cf9b0);
