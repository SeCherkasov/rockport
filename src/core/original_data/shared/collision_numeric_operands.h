#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float sharedFloatThree __asm__("sharedFloatThree");
extern NFS_COPY_READONLY float sharedFloatOneTwentieth __asm__("sharedFloatOneTwentieth");

namespace raw {
extern unsigned char sharedFloatThree[] __asm__("sharedFloatThree");
extern unsigned char sharedFloatOneTwentieth[] __asm__("sharedFloatOneTwentieth");
}  // namespace raw

namespace at {
inline constexpr unsigned sharedFloatThree = 0x008B5A90u;
inline constexpr unsigned sharedFloatOneTwentieth = 0x008B5B18u;
}  // namespace at

}  // namespace nfs::copy
