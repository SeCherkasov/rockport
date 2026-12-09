#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
void NFS_THISCALL PublishUprightNormal_402690(void* self, float* result);
}  // namespace nfs::world



// UpVector, zWorld2.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00762B10, 52 bytes. The up vector of a road position: with bit 0x1 of
// +0x30 set, the surface normal (WWorldPos::UNormal 0x00402690, thiscall
// on this, `ret 0x4`) with its fourth word cleared; otherwise (0, 1, 0, 0).
// thiscall, `ret 0x4`.
using Normal762b10Fn = void NFS_THISCALL(void* self, float* out);

void NFS_THISCALL UpVector_762b10(void* self, float* out) {
    if ((At<unsigned char>(self, 0x30) & 1) != 0) {
        ::nfs::Named<Normal762b10Fn>(&::nfs::world::PublishUprightNormal_402690)(self, out);
        At<unsigned>(out, 0xc) = 0;
        return;
    }
    At<unsigned>(out, 0x8) = 0;
    At<unsigned>(out, 0x0) = 0;
    At<unsigned>(out, 0x4) = 0x3f800000u;
    At<unsigned>(out, 0xc) = 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00762b10, nfs::world::UpVector_762b10);
NFS_DIAGNOSTIC_CODE(0x00762b10, nfs::world::UpVector_762b10);
