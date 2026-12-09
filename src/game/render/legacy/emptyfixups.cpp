#include "game/file/archives/section_texture_bindings.h"
#include "core/hook.h"

namespace nfs::render {
void EmptyFixups_506c90(void* section) {
    ::nfs::file::SectionTextureBindings::Clear(section);
}
}  // namespace nfs::render

NFS_BIND_CODE(0x00506c90, nfs::render::EmptyFixups_506c90);
NFS_DIAGNOSTIC_CODE(0x00506c90, nfs::render::EmptyFixups_506c90);
