#include "core/hook.h"

namespace nfs::net {
namespace {
template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
}  // namespace

// ---------------------------------------------------------------------------
// 0x00840590 -- give back one of the 32 twelve-byte slots at +0x18A0.
//
// cdecl, two stack words, `ret` bare. The answer is 1 when a slot was actually
// given back and 0 when nothing happened, and all three ways of doing nothing
// share the one exit at 0x008405BF.
//
// The mask is the interesting half. `and eax,0xffffefff` clears bit 12 of the
// handle and keeps every other bit, the sign bit included -- so bit 12 is a
// flag the caller carries inside the handle and this body is not interested
// in, while a handle that is negative for any other reason is refused. The
// refusal is the `jl` at 0x00840599, and it sits on the result of the AND
// rather than on the argument: AND clears OF, so `jl` here is simply "the
// masked handle is negative".
//
// The record is twelve bytes -- `lea eax,[eax+eax*2]` then `lea
// eax,[ecx+eax*4+0x18a0]`, that is base + index*12 + 0x18A0 -- and only its
// first word is touched. 0xFFFFFFFF is the empty marker, so a slot that is
// already empty is left alone and answered 0 rather than 1.
int ReleaseSlot_840590(void* self, int handle) {
    const int index = handle & ~0x1000;
    if (index < 0 || index >= 0x20) {
        return 0;
    }

    unsigned& first =
        At<unsigned>(self, 0x18a0u + static_cast<unsigned>(index) * 12u);
    if (first == 0xffffffffu) {
        return 0;
    }

    first = 0xffffffffu;
    return 1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00840590, nfs::net::ReleaseSlot_840590);
NFS_DIAGNOSTIC_CODE(0x00840590, nfs::net::ReleaseSlot_840590);
