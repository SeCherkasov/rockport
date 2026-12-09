#pragma once

#include "game/containers/linked_list.h"

namespace nfs::copy {

extern ::nfs::containers::RingLinks streamingBoundsRegistry __asm__("streamingBoundsRegistry");

namespace raw {
extern unsigned char streamingBoundsRegistry[] __asm__("streamingBoundsRegistry");
}  // namespace raw

namespace at {
inline constexpr unsigned streamingBoundsRegistry = 0x0092C5B8u;
}  // namespace at

}  // namespace nfs::copy
