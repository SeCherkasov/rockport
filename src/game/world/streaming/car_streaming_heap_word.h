#pragma once

#include <cstdint>

namespace nfs::copy {

// The index returned by the streaming heap selector. Some legacy call sites
// carry it in pointer-shaped arguments; keep the same 32-bit representation.
extern std::uint32_t carStreamingHeapWord __asm__("carStreamingHeapWord");

namespace raw {
extern unsigned char carStreamingHeapWord[] __asm__("carStreamingHeapWord");
}

namespace at {
inline constexpr unsigned carStreamingHeapWord = 0x00904A00u;
}

}  // namespace nfs::copy
