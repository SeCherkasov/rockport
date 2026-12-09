#pragma once

// Two six-slot PolicyBase tables. The second starts at byte 0x18.
namespace nfs::copy::raw {
extern unsigned char rdata_008B1F70[] __asm__("rdata_008B1F70");
}  // namespace nfs::copy::raw

namespace nfs::copy::at {
inline constexpr unsigned rdata_008B1F70 = 0x008B1F70u;
}  // namespace nfs::copy::at
