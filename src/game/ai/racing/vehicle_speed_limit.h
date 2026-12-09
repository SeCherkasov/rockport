#pragma once

#include "core/original.h"

namespace nfs::ai {

struct __attribute__((may_alias)) VehicleSpeedLimitState {
    unsigned key;
    float value;
};
static_assert(sizeof(VehicleSpeedLimitState) == 8);

class VehicleSpeedLimit {
public:
    // The first vehicle callback may replace both state words.
    static void Lower(volatile VehicleSpeedLimitState* state, void* vehicle)
        __attribute__((noipa, force_align_arg_pointer));
    // for_each at 40EDD0 holds its key across all callbacks, unlike 407BA0.
    static void LowerCapturedKey(volatile float& limit, unsigned key, void* vehicle)
        __attribute__((noipa, force_align_arg_pointer));
#if defined(__i386__)
    // TC1/RET4 retains the original S4 scratch and physical full EAX reply.
    static unsigned NFS_THISCALL LowerNative(volatile VehicleSpeedLimitState*, void*)
        __attribute__((naked, noipa));
private:
    static unsigned LowerArguments(volatile VehicleSpeedLimitState*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
#endif
};

}  // namespace nfs::ai
