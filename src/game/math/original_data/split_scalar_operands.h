#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

extern NFS_COPY_READONLY float guardedTimerWrapAmount __asm__("guardedTimerWrapAmount");

extern NFS_COPY_READONLY float curveEndpointTolerance __asm__("curveEndpointTolerance");

namespace raw {
extern unsigned char guardedTimerWrapAmount[] __asm__("guardedTimerWrapAmount");
extern unsigned char curveEndpointTolerance[] __asm__("curveEndpointTolerance");
}  // namespace raw

namespace at {
inline constexpr unsigned guardedTimerWrapAmount = 0x008b48c0u;
inline constexpr unsigned curveEndpointTolerance = 0x008a87a8u;
}  // namespace at

}  // namespace nfs::copy
