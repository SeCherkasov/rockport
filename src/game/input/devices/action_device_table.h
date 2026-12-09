#pragma once

// The complete 14-slot ActionDeviceBase dispatch table.
namespace nfs::copy::raw {
extern unsigned char rdata_008A7B50[] __asm__("rdata_008A7B50");
extern unsigned char actionBindingInterfaceTable[] __asm__("actionBindingInterfaceTable");
extern unsigned char actionDeviceDispatch[] __asm__("actionDeviceDispatch");
extern unsigned char actionDeviceBindingDispatch[] __asm__("rdata_008A7BD4");
}  // namespace nfs::copy::raw

namespace nfs::copy::at {
inline constexpr unsigned rdata_008A7B50 = 0x008A7B50u;
inline constexpr unsigned actionBindingInterfaceTable = 0x008A6BF8u;
inline constexpr unsigned actionDeviceDispatch = 0x008A7B9Cu;
inline constexpr unsigned actionDeviceBindingDispatch = 0x008A7BD4u;
}  // namespace nfs::copy::at
