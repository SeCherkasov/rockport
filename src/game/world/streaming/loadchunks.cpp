#include "core/hook.h"
#include "game/file/archives/chunk_loader.h"

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00727D70, 41 bytes. Loads the embedded chunks held at +0xB8 (with
// +0xBC and +0xB4 as the second and third words) and clears byte +0xB1.
void NFS_THISCALL LoadChunks_727d70(void* self) {
    file::ChunkRun::LoadFromNativeRequest(
        reinterpret_cast<void*>(At<unsigned>(self, 0xb8)),
        At<unsigned>(self, 0xbc),
        reinterpret_cast<const char*>(At<unsigned>(self, 0xb4)));
    At<unsigned char>(self, 0xb1) = 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00727d70, nfs::world::LoadChunks_727d70);
NFS_DIAGNOSTIC_CODE(0x00727d70, nfs::world::LoadChunks_727d70);
