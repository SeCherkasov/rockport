#pragma once

namespace nfs::copy {

// Retail frame-limiter operands retained by its reset and reciprocal entries.
extern float legacyFrameLimiterInterval __asm__("legacyFrameLimiterInterval");
extern float legacyFrameLimiterResetInterval __asm__("legacyFrameLimiterResetInterval");

namespace raw {
extern unsigned char legacyFrameLimiterInterval[] __asm__("legacyFrameLimiterInterval");
extern unsigned char legacyFrameLimiterResetInterval[] __asm__("legacyFrameLimiterResetInterval");
}

namespace at {
inline constexpr unsigned legacyFrameLimiterInterval = 0x00925990u;
inline constexpr unsigned legacyFrameLimiterResetInterval = 0x008f8300u;
}

}  // namespace nfs::copy
