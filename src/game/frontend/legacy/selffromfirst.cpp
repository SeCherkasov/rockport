#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape12 {

// A method of no arguments, reached through a free function that takes the
// object by hand. All sixteen targets end in a bare `ret`, which is what says
// they take nothing off the stack: the argument is the caller's to drop, and it
// stays where it is while the original jumps on.
//
// `CodeAt`, not `OriginalAt`: one of the sixteen targets, 0x005A0710, is ours
// (frontend/hudload.cpp), so the jump at that address leads to our body. What
// the original does here is call whatever lives at the address, and that is
// what `CodeAt` says; the other fifteen are unaffected, because for an address
// still the game's the two spellings compile to the same cast.
template <unsigned Target>
unsigned SelfFromFirst(void* self) {
    return CodeAt<unsigned NFS_THISCALL(void*)>(Target)(self);
}

}  // namespace nfs::shape12

namespace {

NFS_BIND_CODE(0x00546480, nfs::shape12::SelfFromFirst<0x52c2c0u>);
NFS_DIAGNOSTIC_CODE(0x00546480, nfs::shape12::SelfFromFirst<0x52c2c0u>);

}  // namespace
