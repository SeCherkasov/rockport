#pragma once

namespace nfs::copy {

extern float wheelResponseRate __asm__("wheelResponseRate");
extern float easingResponsePivot __asm__("easingResponsePivot");

namespace raw {
extern unsigned char wheelResponseRate[] __asm__("wheelResponseRate");
extern unsigned char easingResponsePivot[] __asm__("easingResponsePivot");
}

namespace at {
inline constexpr unsigned wheelResponseRate = 0x008f8ab0u;
inline constexpr unsigned easingResponsePivot = 0x008f9b0cu;
}

}  // namespace nfs::copy
