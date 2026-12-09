#pragma once

namespace nfs::copy {

namespace raw {
extern unsigned char enterSafeHouseMessageName[] __asm__("enterSafeHouseMessageName");
}  // namespace raw

namespace at {
inline constexpr unsigned enterSafeHouseMessageName = 0x008A0538u;
}  // namespace at

}  // namespace nfs::copy
