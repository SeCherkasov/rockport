#pragma once

namespace nfs::copy {

extern float speechActivityRamp __asm__("speechActivityRamp");

namespace raw {
extern unsigned char speechActivityRamp[] __asm__("speechActivityRamp");
}

namespace at {
inline constexpr unsigned speechActivityRamp = 0x00901bc0u;
}

}  // namespace nfs::copy
