#include "game/render/textures/texture_images.h"
#include "platform/render.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::render {
namespace {

struct LockedImage {
    int pitch;
    void* bits;
};
static_assert(sizeof(LockedImage) == 8);
static_assert(offsetof(LockedImage, bits) == 4);

}  // namespace

// 0x006BED80: storage and texture are captured before the single Lock callback.
void* TextureImages::Lock(TextureImageTarget& target) {
    TextureImageStorage* const storage = target.storage;
    void* const texture = storage->texture;
    LockedImage locked;
    platform::render::MapTexture(texture, 0, &locked, ::nfs::platform::render::MapAccess::Write);
    return locked.bits;
}

// 0x006BEDB0: forward the level-zero Unlock HRESULT without reinterpretation.
long TextureImages::Unlock(TextureImageTarget& target) {
    TextureImageStorage* const storage = target.storage;
    void* const texture = storage->texture;
    return platform::render::UnlockTexture(texture, 0);
}

// Both native entries ignore their sole physical stack word and return RET4.
void* NFS_THISCALL LockImage_6bed80(void* self, unsigned) {
    return TextureImages::Lock(*static_cast<TextureImageTarget*>(self));
}
long NFS_THISCALL UnlockImage_6bedb0(void* self, unsigned) {
    return TextureImages::Unlock(*static_cast<TextureImageTarget*>(self));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006bed80, nfs::render::LockImage_6bed80);
NFS_DIAGNOSTIC_CODE(0x006bed80, nfs::render::LockImage_6bed80);
NFS_BIND_CODE(0x006bedb0, nfs::render::UnlockImage_6bedb0);
NFS_DIAGNOSTIC_CODE(0x006bedb0, nfs::render::UnlockImage_6bedb0);
