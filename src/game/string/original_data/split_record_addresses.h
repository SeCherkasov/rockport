#pragma once

namespace nfs::copy {

namespace raw {
extern unsigned char singleCharacterFormat[] __asm__("singleCharacterFormat");
}  // namespace raw

namespace at {
inline constexpr unsigned singleCharacterFormat = 0x008A0D7Cu;
}  // namespace at

}  // namespace nfs::copy
