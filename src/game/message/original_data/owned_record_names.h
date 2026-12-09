#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

namespace raw {
extern unsigned char jointEventBaseTable[] __asm__("jointEventBaseTable");
extern unsigned char pursuitBreakerEventBaseTable[] __asm__("pursuitBreakerEventBaseTable");
}  // namespace raw

namespace at {
inline constexpr unsigned jointEventBaseTable = 0x008A6D70u;
inline constexpr unsigned pursuitBreakerEventBaseTable = 0x008A7DA0u;
}  // namespace at

}  // namespace nfs::copy
