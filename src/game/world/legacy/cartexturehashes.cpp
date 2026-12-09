#include "game/world/vehicles/car_texture_usage.h"
#include "core/hook.h"

namespace nfs::world {
int GetTempCarSkinTextures(unsigned*, int, int, void*) __attribute__((naked));
int GetTempCarSkinTextures(unsigned*, int, int, void*) {
    asm volatile("jmp %P0" :: "i"(&CarTextureUsage::AppendTemporaryReferences) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00753320, nfs::world::GetTempCarSkinTextures);
NFS_DIAGNOSTIC_CODE(0x00753320, nfs::world::GetTempCarSkinTextures);
