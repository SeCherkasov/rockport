#pragma once

#include <cstddef>

namespace nfs::render {

// Only the image-access prefixes are described here, not complete objects.
struct __attribute__((may_alias)) TextureImageStorage {
    unsigned char unk_00[0x18];
    void* volatile texture;
};
struct __attribute__((may_alias)) TextureImageTarget {
    TextureImageStorage* volatile storage;
};
static_assert(offsetof(TextureImageStorage, texture) == 0x18);
static_assert(offsetof(TextureImageTarget, storage) == 0);

class TextureImages final {
public:
    // Both operations use mip level zero. Lock returns the supplied bits even
    // when the platform reports failure; the native caller has no error gate.
    static void* Lock(TextureImageTarget& target);
    static long Unlock(TextureImageTarget& target);
};

}  // namespace nfs::render
