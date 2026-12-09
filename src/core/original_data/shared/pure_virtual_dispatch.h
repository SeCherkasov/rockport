#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

struct PureVirtualDispatch {
    NfsCodePtr pureVirtualCall;
};
static_assert(offsetof(PureVirtualDispatch, pureVirtualCall) == 0);
static_assert(sizeof(PureVirtualDispatch) == 4);

extern NFS_COPY_READONLY PureVirtualDispatch sharedPureVirtualDispatch __asm__("sharedPureVirtualDispatch");

namespace raw {
extern unsigned char sharedPureVirtualDispatch[] __asm__("sharedPureVirtualDispatch");
}  // namespace raw

namespace at {
inline constexpr unsigned sharedPureVirtualDispatch = 0x008A94B0u;
}  // namespace at

}  // namespace nfs::copy
