#pragma once

#include "core/original_data/shared/objects.h"

namespace nfs::copy {

extern uint32_t lanServerModuleHandle __asm__("lanServerModuleHandle");
extern NfsCodePtr lanServerStartEntry __asm__("lanServerStartEntry");
extern uint32_t lanServerStopEntry __asm__("lanServerStopEntry");
extern uint32_t lanServerIsRunningEntry __asm__("lanServerIsRunningEntry");

namespace raw {
extern unsigned char lanServerModuleHandle[] __asm__("lanServerModuleHandle");
extern unsigned char lanServerStartEntry[] __asm__("lanServerStartEntry");
extern unsigned char lanServerStopEntry[] __asm__("lanServerStopEntry");
extern unsigned char lanServerIsRunningEntry[] __asm__("lanServerIsRunningEntry");
}  // namespace raw

namespace at {
inline constexpr unsigned lanServerModuleHandle = 0x009B08E8u;
inline constexpr unsigned lanServerStartEntry = 0x009B08ECu;
inline constexpr unsigned lanServerStopEntry = 0x009B08F0u;
inline constexpr unsigned lanServerIsRunningEntry = 0x009B08F4u;
}  // namespace at

}  // namespace nfs::copy
