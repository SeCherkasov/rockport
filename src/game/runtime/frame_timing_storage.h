#pragma once

namespace nfs::copy {

extern unsigned videoTimingMode __asm__("videoTimingMode");

namespace raw {
extern unsigned char videoTimingMode[] __asm__("videoTimingMode");
}

namespace at {
inline constexpr unsigned videoTimingMode = 0x008f82f0u;
}

}  // namespace nfs::copy
