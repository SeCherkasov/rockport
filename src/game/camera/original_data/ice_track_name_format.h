#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

namespace raw {
extern unsigned char iceTrackNameFormat[] __asm__("iceTrackNameFormat");
}  // namespace raw

namespace at {
inline constexpr unsigned iceTrackNameFormat = 0x0089501cu;
}  // namespace at

}  // namespace nfs::copy
