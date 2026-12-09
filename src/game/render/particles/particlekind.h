#pragma once

namespace nfs::render {

// 0x0050CAE0 clears 66 counters; the rings begin at +0x10C.
inline constexpr unsigned kParticleKindCount = 66u;
constexpr bool IsParticleKindValid(unsigned kind) {
    return kind < kParticleKindCount;
}

}  // namespace nfs::render
