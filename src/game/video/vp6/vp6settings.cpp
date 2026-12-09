#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep44 {
int DecodeRawBit_806f9d(void* self);
}  // namespace nfs::sweep44



// VP6 decoder, unassigned_15.obj: small setters and getters of the
// decoder instance (its +0x1AC byte and the +0x1C0/+0x1C4 pair, read
// beside +0x1E8 and +0x4510 by 0x007FC3B4), and the bit reader forward
// into unassigned_16.obj.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007FE486, 23 bytes. Puts 8 into both +0x1C0 and +0x1C4 of the
// decoder given as the only word (called by 0x007FBBE7). Cdecl, `ret`.
void SetEights_7fe486(void* decoder) {
    At<unsigned>(decoder, 0x1c0) = 8u;
    At<unsigned>(decoder, 0x1c4) = 8u;
}

// 0x00801356, 9 bytes. Forwards its one word to the bool decoder
// 0x00806F9D (cdecl, one word: the coder whose +0x4..+0x14 it advances;
// answers the bit), a tail jump. Cdecl, `ret`.
using Bit801356Fn = int(void* coder);

int ReadBit_801356(void* coder) {
    return ::nfs::Named<Bit801356Fn>(&::nfs::sweep44::DecodeRawBit_806f9d)(coder);
}

// 0x0080191A, 17 bytes. The byte of the second word goes to +0x1AC of
// the decoder given first. Cdecl, `ret`.
void SetFlag_80191a(void* decoder, unsigned value) {
    At<unsigned char>(decoder, 0x1ac) = static_cast<unsigned char>(value);
}

// 0x0080192B, 14 bytes. The byte at +0x1AC of the decoder (only `al` is
// written; the zero-extended word is a safe superset). Cdecl, `ret`.
unsigned GetFlag_80192b(void* decoder) {
    return At<unsigned char>(decoder, 0x1ac);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fe486, nfs::video::SetEights_7fe486);
NFS_DIAGNOSTIC_CODE(0x007fe486, nfs::video::SetEights_7fe486);
NFS_BIND_CODE(0x00801356, nfs::video::ReadBit_801356);
NFS_DIAGNOSTIC_CODE(0x00801356, nfs::video::ReadBit_801356);
NFS_BIND_CODE(0x0080191a, nfs::video::SetFlag_80191a);
NFS_DIAGNOSTIC_CODE(0x0080191a, nfs::video::SetFlag_80191a);
NFS_BIND_CODE(0x0080192b, nfs::video::GetFlag_80192b);
NFS_DIAGNOSTIC_CODE(0x0080192b, nfs::video::GetFlag_80192b);
