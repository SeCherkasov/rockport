#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY char sharedInGameToken[4] __asm__("sharedInGameToken");
extern NFS_COPY_READONLY char sharedFrontEndToken[4] __asm__("sharedFrontEndToken");
extern NFS_COPY_READONLY char sharedSingleLetterC[4] __asm__("sharedSingleLetterC");
extern NFS_COPY_READONLY char sharedSingleLetterB[4] __asm__("sharedSingleLetterB");
extern NFS_COPY_READONLY char sharedSingleLetterA[4] __asm__("sharedSingleLetterA");
extern NFS_COPY_READONLY float sharedBinaryScaleOneOver128 __asm__("sharedBinaryScaleOneOver128");

namespace raw {
extern unsigned char sharedInGameToken[] __asm__("sharedInGameToken");
extern unsigned char sharedFrontEndToken[] __asm__("sharedFrontEndToken");
extern unsigned char sharedSingleLetterC[] __asm__("sharedSingleLetterC");
extern unsigned char sharedSingleLetterB[] __asm__("sharedSingleLetterB");
extern unsigned char sharedSingleLetterA[] __asm__("sharedSingleLetterA");
extern unsigned char sharedBinaryScaleOneOver128[] __asm__("sharedBinaryScaleOneOver128");
}
namespace at {
inline constexpr unsigned sharedInGameToken = 0x008a2ad4u;
inline constexpr unsigned sharedFrontEndToken = 0x008a2ad8u;
inline constexpr unsigned sharedSingleLetterC = 0x008a4154u;
inline constexpr unsigned sharedSingleLetterB = 0x008a4588u;
inline constexpr unsigned sharedSingleLetterA = 0x008a458cu;
inline constexpr unsigned sharedBinaryScaleOneOver128 = 0x008a7a5cu;
}
}  // namespace nfs::copy
