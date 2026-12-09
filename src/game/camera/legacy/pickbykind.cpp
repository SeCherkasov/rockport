#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Pick, zCamera.obj.

// Camera bodies of wave 3, queue 2.

namespace nfs::camera {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0046E650, 36 bytes. Answers one of four words by the kind at +0x44:
// 0..3 pick +0x14, +0x18, +0x1C, +0x20 (`jmp [eax*4+0x46E674]`, the table
// right after the body); any larger kind (unsigned `ja`) answers 0. No
// callers in the image. Thiscall, no stack words, `ret`.
unsigned NFS_THISCALL Pick_46e650(void* self) {
    switch (At<unsigned>(self, 0x44)) {
    case 0:
        return At<unsigned>(self, 0x14);
    case 1:
        return At<unsigned>(self, 0x18);
    case 2:
        return At<unsigned>(self, 0x1c);
    case 3:
        return At<unsigned>(self, 0x20);
    default:
        return 0;
    }
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x0046e650, nfs::camera::Pick_46e650);
NFS_DIAGNOSTIC_CODE(0x0046e650, nfs::camera::Pick_46e650);
