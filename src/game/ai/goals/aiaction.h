#pragma once

#include <cstddef>

#include "core/original.h"
#include "game/ai/actions/action.h"

namespace nfs::ai {

// 0x00418D90: action in ECX, owner word by address, second word copied
// unchanged to +0x44. Returns self in EAX, ret 8; no floating result.
void* NFS_THISCALL Construct_418d90(void* self, const unsigned* owner,
                                  unsigned second);

// Derived constructors: ECX is the new action, two stack words, ret 8,
// EAX is self. The second word is forwarded unchanged to the base priority.
void* NFS_THISCALL Construct_41fe30(void* self, void* const* owner,
                                  unsigned second);
void* NFS_THISCALL ConstructJackKnife_421cf0(void* self, void* const* owner,
                                  unsigned second);
void* NFS_THISCALL Construct_42ede0(void* self, void* parameters,
                                  unsigned second);

// Each factory target is checked separately. Pointer-typed legacy parameters
// carry raw words too: these casts preserve the original integer pushes.
template <unsigned>
inline constexpr bool kUnsupportedPooledCtor = false;

template <unsigned Ctor, unsigned Second>
inline void* ConstructPooledTarget(void* block, unsigned first) {
    using OwnerCtorFn = void* NFS_THISCALL(void*, void* const*, unsigned);
    using RaceCtorFn = void* NFS_THISCALL(void*, void*, unsigned);

    if constexpr (Ctor == 0x00421cf0u) {
        return ::nfs::Named<OwnerCtorFn>(&::nfs::ai::ConstructJackKnife_421cf0)(
            block, reinterpret_cast<void* const*>(first), Second);
    } else if constexpr (Ctor == 0x0042ede0u) {
        return ::nfs::Named<RaceCtorFn>(&::nfs::ai::Construct_42ede0)(
            block, reinterpret_cast<void*>(first), Second);
    } else {
        static_assert(kUnsupportedPooledCtor<Ctor>,
                      "Unverified pooled action constructor");
    }
}


}  // namespace nfs::ai
