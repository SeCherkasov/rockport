#pragma once

#include "core/original.h"

namespace nfs::car {
// Task protocol on the DrawHeli behavior view, eight bytes into its storage.
class HeliDownwashTask {
public:
    static bool NFS_THISCALL OnTask(void* behavior, void* task, unsigned stepBits);

private:
    static bool Run(void* behavior, volatile unsigned& taskWord);
};
}  // namespace nfs::car
