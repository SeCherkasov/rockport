#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Construct, Delete, FreeSlots, Rotate, zCamera.obj.

namespace nfs::camera {
namespace {using RotateFn_4868c0 = void(void* first, void* second, void* third,
                             void* fourth);

}  // namespace

// 0x004868C0, 29 bytes. Calls 0x005CB0B0 (cdecl, four words) with the
// first two arguments swapped: pushes are the fourth, third, first and
// second words (0x004868C0..0x004868D3). Cdecl, `ret`.
void Rotate_4868c0(void* first, void* second, void* third, void* fourth) {
    ::nfs::CodeAt<RotateFn_4868c0>(0x005cb0b0u)(second, first, third,
                                                fourth);
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x004868c0, nfs::camera::Rotate_4868c0);
NFS_DIAGNOSTIC_CODE(0x004868c0, nfs::camera::Rotate_4868c0);
