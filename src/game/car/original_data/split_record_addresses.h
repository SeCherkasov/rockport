#pragma once

namespace nfs::copy {

namespace raw {
extern unsigned char smackablePhysicsBaseTable[] __asm__("smackablePhysicsBaseTable");
}  // namespace raw

namespace at {
inline constexpr unsigned smackablePhysicsBaseTable = 0x008A94F8u;
}  // namespace at

}  // namespace nfs::copy
