#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::anim {

// These records retain the game's dispatch layout, independently of the C++ ABI.
struct __attribute__((may_alias)) GenericNISControlScenario {
    void* volatile dispatchTable;

    GenericNISControlScenario* Initialize();
    unsigned HandleEvent(void* members, unsigned event, const float* message);
    // Native dispatch reuses the caller's event/message words as flag/mode.
    static unsigned HandleEventBorrowed(volatile unsigned* words)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL HandleEventEntry(GenericNISControlScenario*,
                                                  void*, unsigned, const float*);
};

struct __attribute__((may_alias)) ControlScenarios {
    void* volatile entries[3];

    void Initialize();
    void Clear();
};

static_assert(sizeof(GenericNISControlScenario) == 4);
static_assert(offsetof(GenericNISControlScenario, dispatchTable) == 0);
static_assert(sizeof(ControlScenarios) == 12);
static_assert(offsetof(ControlScenarios, entries) == 0);

}  // namespace nfs::anim
