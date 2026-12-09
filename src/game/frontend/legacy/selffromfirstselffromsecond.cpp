#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape12 {

// A method of no arguments, reached through a free function that takes the
// object by hand. All sixteen targets end in a bare `ret`, which is what says
// they take nothing off the stack: the argument is the caller's to drop, and it
// stays where it is while the original jumps on.
//
// HUD resource completion owns its two callbacks separately. The remaining
// generic relays continue to dispatch to their existing targets.
template <unsigned Target>
unsigned SelfFromFirst(void* self) {
    return CodeAt<unsigned NFS_THISCALL(void*)>(Target)(self);
}

// The same, with the object second and the first argument untouched.
template <unsigned Target>
unsigned SelfFromSecond(unsigned, void* self) {
    return CodeAt<unsigned NFS_THISCALL(void*)>(Target)(self);
}

}  // namespace nfs::shape12

namespace {

NFS_BIND_CODE(0x005a1c80, nfs::shape12::SelfFromSecond<0x5a19c0u>);
NFS_DIAGNOSTIC_CODE(0x005a1c80, nfs::shape12::SelfFromSecond<0x5a19c0u>);
NFS_BIND_CODE(0x007a2d70, nfs::shape12::SelfFromFirst<0x7b18f0u>);
NFS_DIAGNOSTIC_CODE(0x007a2d70, nfs::shape12::SelfFromFirst<0x7b18f0u>);
NFS_BIND_CODE(0x007aa3b0, nfs::shape12::SelfFromFirst<0x7a6ce0u>);
NFS_DIAGNOSTIC_CODE(0x007aa3b0, nfs::shape12::SelfFromFirst<0x7a6ce0u>);

}  // namespace
