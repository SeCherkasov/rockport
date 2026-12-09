#pragma once

namespace nfs::copy {

namespace raw {
extern unsigned char unknownBuildRegionText[] __asm__("unknownBuildRegionText");
extern unsigned char trackLoaderUnloadQueueTag[] __asm__("trackLoaderUnloadQueueTag");
}  // namespace raw

namespace at {
inline constexpr unsigned unknownBuildRegionText = 0x008A87ACu;
inline constexpr unsigned trackLoaderUnloadQueueTag = 0x008A8EF8u;
}  // namespace at

}  // namespace nfs::copy
