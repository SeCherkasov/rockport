#pragma once

#include <cstddef>

namespace nfs::world {

// LoadedTexturePack, as its methods read it. Offsets are from the bodies at
// 0x007482D0; the size is not known.
struct LoadedTexturePack {
    unsigned char pad_0[0x8];
    void* field_8;
    unsigned short field_c;
    unsigned char field_e;
    unsigned char field_f;
    void* field_10;
    unsigned field_14;
};
static_assert(offsetof(LoadedTexturePack, field_8) == 0x8);
static_assert(offsetof(LoadedTexturePack, field_c) == 0xc);
static_assert(offsetof(LoadedTexturePack, field_e) == 0xe);
static_assert(offsetof(LoadedTexturePack, field_f) == 0xf);
static_assert(offsetof(LoadedTexturePack, field_10) == 0x10);
static_assert(offsetof(LoadedTexturePack, field_14) == 0x14);

}  // namespace nfs::world
