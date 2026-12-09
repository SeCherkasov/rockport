#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::anim {

// Scene hashes occupy eight-byte records from +4. A record's high selector
// byte chooses a 64-byte name slot from +808; the directory size is unknown.
struct __attribute__((may_alias)) AnimationSceneDirectory {
    unsigned volatile count;

    static unsigned NFS_THISCALL CopySceneName(AnimationSceneDirectory*, unsigned key, char*)
        __attribute__((naked, noipa));
    static char* NFS_THISCALL CopyNameSegment(AnimationSceneDirectory*, unsigned index, char*)
        __attribute__((naked, noipa));
private:
    static unsigned FindIncoming(AnimationSceneDirectory*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static char* CopyIncoming(AnimationSceneDirectory*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(offsetof(AnimationSceneDirectory, count) == 0);

} // namespace nfs::anim
