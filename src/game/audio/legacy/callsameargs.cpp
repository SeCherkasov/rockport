#include "core/hook.h"
#include "core/original.h"

namespace nfs::shape9 {

// The object goes on and the argument does not. The original calls without
// pushing anything and ends in `ret 4`, which reads at first as a target that
// cleans nothing -- but all five targets open with `mov esi,ecx` and end in a
// bare `ret`, so they are methods of no arguments at all, and the argument on
// the stack is the wrapper's alone to drop. Written as stdcall this shape lost
// the object; `make livein` said so for four of the five, the fifth being the
// one target that loads ecx from a global before reading it.
template <unsigned Target>
unsigned NFS_THISCALL CallSameArgs(void* self, void*) {
    return CodeAt<unsigned NFS_THISCALL(void*)>(Target)(self);
}

}  // namespace nfs::shape9

namespace {

NFS_BIND_CODE(0x004e6840, nfs::shape9::CallSameArgs<0x4dad70u>);
NFS_DIAGNOSTIC_CODE(0x004e6840, nfs::shape9::CallSameArgs<0x4dad70u>);

}  // namespace
