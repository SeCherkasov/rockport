#pragma once

// The EAXCop dispatch table follows two independent array policy tables.
namespace nfs::copy::raw {
extern unsigned char rdata_008B1FA0[] __asm__("rdata_008B1FA0");
}  // namespace nfs::copy::raw

namespace nfs::copy::at {
inline constexpr unsigned rdata_008B1FA0 = 0x008B1FA0u;
}  // namespace nfs::copy::at
