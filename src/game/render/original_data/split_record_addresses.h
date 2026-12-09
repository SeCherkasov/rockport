#pragma once

namespace nfs::copy {

namespace raw {
extern unsigned char sunFlareDemoName[] __asm__("sunFlareDemoName");
extern unsigned char rainDropTextureName[] __asm__("rainDropTextureName");
extern unsigned char trackBarrierTexturePrefix[] __asm__("trackBarrierTexturePrefix");
}  // namespace raw

namespace at {
inline constexpr unsigned sunFlareDemoName = 0x008AF998u;
inline constexpr unsigned rainDropTextureName = 0x008AF9F8u;
inline constexpr unsigned trackBarrierTexturePrefix = 0x008AFFECu;
}  // namespace at

}  // namespace nfs::copy
