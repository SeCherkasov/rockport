#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

using WorldUpdateNameStorage = char[12];

namespace raw {
extern unsigned char worldUpdateName[] __asm__("worldUpdateName");
}  // namespace raw

namespace at {
inline constexpr unsigned worldUpdateName = 0x008911A8u;
}  // namespace at

}  // namespace nfs::copy
