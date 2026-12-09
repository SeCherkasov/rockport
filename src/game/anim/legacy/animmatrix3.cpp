#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep39 {
}  // namespace nfs::sweep39



// Unreferenced leaves next to the matrix helpers of anim/animmatrix.cpp
// (zEagl4Anim.obj and zEAXSound.obj; nothing in the image calls them).

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0048FCB0, 7 bytes. The halfword the pointer at +0x4 points at, zero
// extended. Thiscall, `ret`.
unsigned NFS_THISCALL Head_48fcb0(void* self) {
    return *At<const unsigned short*>(self, 0x4u);
}

// 0x00493B00, InvertMatrixFour: cdecl (matrix, result), answers a float
// on st(0).
using Invert4a2920Fn = long double(const void* matrix, void* result);

// 0x004A2920, 19 bytes. Inverts this 4x4 matrix into the argument
// (0x00493B00 with this first) and drops the answer (`fstp st(0)`); the
// twin 0x004A2940 inverts in place. Thiscall, one stack word, `ret 0x4`.
void NFS_THISCALL InvertInto_4a2920(void* self, void* result) {
    static_cast<void>(::nfs::CodeAt<Invert4a2920Fn>(0x00493b00u)(self, result));
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0048fcb0, nfs::anim::Head_48fcb0);
NFS_DIAGNOSTIC_CODE(0x0048fcb0, nfs::anim::Head_48fcb0);
NFS_BIND_CODE(0x004a2920, nfs::anim::InvertInto_4a2920);
NFS_DIAGNOSTIC_CODE(0x004a2920, nfs::anim::InvertInto_4a2920);
