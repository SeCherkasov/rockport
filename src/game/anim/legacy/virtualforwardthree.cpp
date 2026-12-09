#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape4 {

// The seventh virtual of the object, with the second and third arguments and a
// zero. The first argument is not looked at, and neither does the original.
//
// `make abi` cannot check this one and says so: GCC makes it a sibling call,
// so there is no `ret` of ours to compare. Read by hand instead. Our code
// writes the three words the target wants over its own incoming slots -- the
// second argument, the third, and a zero -- and jumps. The target is thiscall
// and takes those twelve bytes off itself on the way back to our caller, who
// pushed exactly twelve. That is what the original's `ret 0xc` does after its
// own call, so the stack balances the same way by a different road.
inline unsigned NFS_THISCALL VirtualForwardThree(void* self, void*, void* b,
                                                 void* c) {
    void** vtable = *reinterpret_cast<void***>(self);
    return reinterpret_cast<unsigned NFS_THISCALL (*)(void*, void*, void*,
                                                      unsigned)>(vtable[6])(
        self, b, c, 0u);
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x0048fec0, nfs::shape4::VirtualForwardThree);
NFS_DIAGNOSTIC_CODE(0x0048fec0, nfs::shape4::VirtualForwardThree);
NFS_BIND_CODE(0x0048fee0, nfs::shape4::VirtualForwardThree);
NFS_DIAGNOSTIC_CODE(0x0048fee0, nfs::shape4::VirtualForwardThree);
NFS_BIND_CODE(0x004950f0, nfs::shape4::VirtualForwardThree);
NFS_DIAGNOSTIC_CODE(0x004950f0, nfs::shape4::VirtualForwardThree);
NFS_BIND_CODE(0x00495d90, nfs::shape4::VirtualForwardThree);
NFS_DIAGNOSTIC_CODE(0x00495d90, nfs::shape4::VirtualForwardThree);
NFS_BIND_CODE(0x00497160, nfs::shape4::VirtualForwardThree);
NFS_DIAGNOSTIC_CODE(0x00497160, nfs::shape4::VirtualForwardThree);
NFS_BIND_CODE(0x0049c270, nfs::shape4::VirtualForwardThree);
NFS_DIAGNOSTIC_CODE(0x0049c270, nfs::shape4::VirtualForwardThree);

}  // namespace
