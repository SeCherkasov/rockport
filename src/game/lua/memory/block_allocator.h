#pragma once

#include "game/lua/state/value_stack.h"

namespace nfs::lua {

class BlockAllocator {
public:
    // Resizing, release, and accounting share the original five-word packet.
    static void* __attribute__((naked, noipa)) Resize(
        ValueStack* state, void* block, unsigned was, unsigned wanted, int kind);

    // Select capacity, resize the array, then publish its new element count.
    static void* GrowArray(ValueStack* state, void* block, int* count, int size,
                           int limit, const char* message, int kind);

    // The distinct 0x58-byte/kind-3 allocation used by the native prototype pool.
    static void* AllocatePrototypeBlock(ValueStack* state);

private:
    static void* ResizeArguments(volatile unsigned* packet);
};

}  // namespace nfs::lua
