#include "game/file/archives/section_texture_bindings.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::render {
// 0x00585D10, FEngFontNotifyTextureLoading: cdecl (pack, flag).
using Font4fac80Fn = void(void* pack, unsigned flag);

// 0x004FAC80, 35 bytes. Tells the solids (all three words) and then the
// fonts (first and third word) that a texture pack is loading. Cdecl,
// bare `ret`.
void NotifyTextureLoading_4fac80(void* pack, void* record, unsigned flag) {
    ::nfs::file::SectionTextureBindings::NotifyOwner(
        pack, record, static_cast<unsigned char>(flag));
    ::nfs::CodeAt<Font4fac80Fn>(0x00585d10u)(pack, flag);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fac80, nfs::render::NotifyTextureLoading_4fac80);
NFS_DIAGNOSTIC_CODE(0x004fac80, nfs::render::NotifyTextureLoading_4fac80);
