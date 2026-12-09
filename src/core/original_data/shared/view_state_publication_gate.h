#pragma once

#include <cstdint>

namespace nfs::copy {

// Nonzero suppresses publication of selected lens and view state fields.
// Preserve the stock word and its zero initial state.
extern std::uint32_t viewStatePublicationGate __asm__("viewStatePublicationGate");

namespace raw {
extern unsigned char viewStatePublicationGate[] __asm__("viewStatePublicationGate");
}

namespace at {
inline constexpr unsigned viewStatePublicationGate = 0x00911020u;
}

}  // namespace nfs::copy
