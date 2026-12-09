#pragma once

#include "core/original_data/copy.h"
#include "core/original_data/location.h"

namespace nfs::copy::raw {
extern unsigned char inputPlayerTypeName[] __asm__("inputPlayerTypeName");
}  // namespace nfs::copy::raw

namespace nfs::input {

using InputPlayerTypeName = char[12];

inline constexpr copy::Location<copy::raw::inputPlayerTypeName, 0, 0x008aa27cu>
    kInputPlayerTypeName{};

}  // namespace nfs::input
