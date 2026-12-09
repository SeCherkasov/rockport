#include "game/anim/world_scene/world_animation_event.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {

// ECX owns storage; all four words remain in the native caller's frame.
__attribute__((naked, noinline))
void* NFS_THISCALL Construct_623900(void*, const char*, unsigned, int, int) {
    __asm__ volatile("lea 4(%%esp), %%eax\n\t"
                     "push %%eax\n\t"
                     "push %%ecx\n\t"
                     "call %P0\n\t"
                     "lea 8(%%esp), %%esp\n\t"
                     "ret $16"
                     : : "i"(&WorldAnimationEvent::InitializeBorrowed) : "memory");
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x00623900, nfs::anim::Construct_623900);
NFS_DIAGNOSTIC_CODE(0x00623900, nfs::anim::Construct_623900);
