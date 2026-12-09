#pragma once

#include <cstddef>

namespace nfs::string {

struct DebugOutputState {
    volatile unsigned enabled;
    volatile unsigned handlerAddress;
    volatile unsigned char inHandler;
};
static_assert(sizeof(DebugOutputState) == 12);
static_assert(offsetof(DebugOutputState, handlerAddress) == 4);
static_assert(offsetof(DebugOutputState, inHandler) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern DebugOutputState debugOutputState;
#endif

inline DebugOutputState& DebugOutput() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return debugOutputState;
#else
    return *reinterpret_cast<DebugOutputState*>(0x0090e630u);
#endif
}

}  // namespace nfs::string
