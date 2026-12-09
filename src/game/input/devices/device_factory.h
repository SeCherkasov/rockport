#pragma once

#include <cstddef>

namespace nfs::message {

struct __attribute__((may_alias)) DeviceFactory {
    using Create = void*(int index);
    unsigned nameHash;
    Create* create;
    DeviceFactory* next;
};
static_assert(sizeof(DeviceFactory) == 12);
static_assert(offsetof(DeviceFactory, create) == 4);
static_assert(offsetof(DeviceFactory, next) == 8);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern DeviceFactory gameDeviceFactory __asm__("gameDeviceFactory");
#endif

}  // namespace nfs::message
