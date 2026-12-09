#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy {

// SimpleRigidBody angular damping and SpeechCache budget use the same word.
extern NFS_COPY_READONLY float sharedAngularDampingAndSpeechBudgetScale
    __asm__("sharedAngularDampingAndSpeechBudgetScale");
namespace raw {
extern unsigned char sharedAngularDampingAndSpeechBudgetScale[]
    __asm__("sharedAngularDampingAndSpeechBudgetScale");
}
namespace at {
inline constexpr unsigned sharedAngularDampingAndSpeechBudgetScale = 0x008ab388u;
}

}  // namespace nfs::copy
