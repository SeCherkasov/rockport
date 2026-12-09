#pragma once

#include "game/ai/avoidance/avoidable.h"

#include <cstddef>

namespace nfs::car {

// The class whose vtable is at 0x008A94F8 (0x0066B450 is a slot of it).
// The pool allocation at 0x00672220 provides exactly 0x1c bytes.
struct Class_008A94F8 {
    void Initialize(void* owner);
    static Class_008A94F8* NFS_THISCALL DeleteEntry(Class_008A94F8*, unsigned)
        __attribute__((naked, noipa));

    ai::Avoidable base;
    void* owner;

private:
    static Class_008A94F8* DeleteIncoming(Class_008A94F8*,
                                          const volatile unsigned char*)
        __attribute__((force_align_arg_pointer, noipa));
};

static_assert(sizeof(Class_008A94F8) == 0x1c);
static_assert(offsetof(Class_008A94F8, base) == 0);
static_assert(offsetof(Class_008A94F8, owner) == 0x18);

}  // namespace nfs::car
