#include "game/render/textures/replacement_texture_tables.h"

#include "core/hook.h"
#include "core/preserve.h"

namespace nfs::render {

void AddReplacementTextureTableFixup(unsigned table, unsigned short count) {
    ReplacementTextureTables::Add(reinterpret_cast<void*>(table), count);
}

namespace {
void RemoveTable(unsigned table) {
    ReplacementTextureTables::Remove(reinterpret_cast<void*>(table));
}
}  // namespace

// Native callers keep the model in EDX across this cdecl leaf.
NFS_KEEP_EDX_CDECL(1, RemoveReplacementTextureTableFixup, (unsigned), RemoveTable)

void Invalidate_4fb690(unsigned textureAddress) {
    ReplacementTextureTables::Invalidate(textureAddress);
}

}  // namespace nfs::render

namespace nfs::file {
namespace {
void RebaseTables() {
    render::ReplacementTextureTables::Rebase();
}
}  // namespace

// 0x005013E0 saves ECX before its scan and restores it at return.
NFS_KEEP_ECX_CDECL_R(0, void, eFixupReplacementTextureTables, (), RebaseTables)
}  // namespace nfs::file

NFS_BIND_CODE(0x004fb600, nfs::render::AddReplacementTextureTableFixup);
NFS_DIAGNOSTIC_CODE(0x004fb600, nfs::render::AddReplacementTextureTableFixup);
NFS_BIND_CODE(0x004fb650, nfs::render::RemoveReplacementTextureTableFixup);
NFS_DIAGNOSTIC_CODE(0x004fb650, nfs::render::RemoveReplacementTextureTableFixup);
NFS_BIND_CODE(0x004fb690, nfs::render::Invalidate_4fb690);
NFS_DIAGNOSTIC_CODE(0x004fb690, nfs::render::Invalidate_4fb690);
NFS_BIND_CODE(0x005013e0, nfs::file::eFixupReplacementTextureTables);
NFS_DIAGNOSTIC_CODE(0x005013e0, nfs::file::eFixupReplacementTextureTables);
