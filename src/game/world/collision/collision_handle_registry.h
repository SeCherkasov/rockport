#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::world {

// The registry view established by 783930/783980. The complete owner size is unknown.
struct CollisionHandleRegistry {
    unsigned char unk_00[0x18];
    void* entries;
    unsigned nextIdentifier;

    // Physical entry fronts borrow these words directly from the caller frame.
    void* __attribute__((force_align_arg_pointer)) Resolve(volatile unsigned& handle);
    unsigned __attribute__((force_align_arg_pointer)) Register(volatile unsigned& value);

private:
    friend struct CollisionHandleRegistryEntries;
    static void* __attribute__((noinline, force_align_arg_pointer)) ResolveArguments(
        CollisionHandleRegistry* self, volatile unsigned& handle);
    static unsigned __attribute__((noinline, force_align_arg_pointer)) RegisterArguments(
        CollisionHandleRegistry* self, volatile unsigned& value);

    void* __attribute__((force_align_arg_pointer)) FindMappedValue(const unsigned& originalHandle);
    static void* ResolvePackedRecord(unsigned handle, unsigned packIndex);
    unsigned ReserveIdentifier();
};
static_assert(offsetof(CollisionHandleRegistry, entries) == 0x18);
static_assert(offsetof(CollisionHandleRegistry, nextIdentifier) == 0x1c);

}  // namespace nfs::world
