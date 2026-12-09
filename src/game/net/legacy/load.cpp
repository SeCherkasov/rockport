#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"

namespace nfs::sweep11 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ------------------------------------------------------------- twins --

// The remaining generic loads. `void* Load(void* p) { return *(void**)p; }` --
// a bare pointer dereference, cdecl, one stack argument, plain `ret`.
// AddressLookupRecord now owns the former 0x0084B5C0 poll entry.
void* Load(void* p) {
    return *static_cast<void**>(p);
}

// 0x007F3D1A. Resets three fields on a thiscall object: +0x00 to all-ones,
// +0x08 to zero, and the byte at +0x04 to zero.
void NFS_THISCALL ResetTriple_f3d1a(void* self) {
    At<unsigned>(self, 0x00) = 0xffffffffu;
    At<unsigned>(self, 0x08) = 0u;
    At<unsigned char>(self, 0x04) = 0u;
}

// 0x00850EA0. `int MinusOne() { return -1; }` -- cdecl, no arguments,
// `or eax,0xffffffff` in the original.
int ReturnMinusOne_50ea0() {
    return -1;
}

}  // namespace nfs::sweep11

NFS_BIND_CODE(0x00648ee0, nfs::sweep11::Load);
NFS_DIAGNOSTIC_CODE(0x00648ee0, nfs::sweep11::Load);
NFS_BIND_CODE(0x00852d50, nfs::sweep11::Load);
NFS_DIAGNOSTIC_CODE(0x00852d50, nfs::sweep11::Load);
NFS_BIND_CODE(0x007f3d1a, nfs::sweep11::ResetTriple_f3d1a);
NFS_DIAGNOSTIC_CODE(0x007f3d1a, nfs::sweep11::ResetTriple_f3d1a);
NFS_BIND_CODE(0x00850ea0, nfs::sweep11::ReturnMinusOne_50ea0);
NFS_DIAGNOSTIC_CODE(0x00850ea0, nfs::sweep11::ReturnMinusOne_50ea0);
