#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/camera/controllers/camera_registry.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::camera {
}  // namespace nfs::camera



// ResetBelow, zCamera.obj.

namespace nfs::camera {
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

// 0x00471C90, 49 bytes. For the director that 0x00471A70 (cdecl) finds
// for `key`, the float at +0x2B4 becomes -1.0 when it is below
// [0x00890D3C] (mask 0x5 with `jp` at 0x00471CB4: only an ordered "less"
// stores). cdecl, one stack word, bare `ret`.

void ResetBelow_471c90(unsigned key) {
    void* const director = CameraRegistry::FindForTargetEntry(__builtin_bit_cast(int, key));
    if (director != nullptr &&
        At<float>(director, 0x2b4u) < NFS_OBJ(earlySharedFloatTwo)) {
        At<unsigned>(director, 0x2b4u) = 0xbf800000u;
    }
}

}  // namespace nfs::camera

namespace nfs::camera {
// 0x004722E0, 49 bytes. The sibling of 0x00471C90 on +0x2B8 against
// [0x0089096C]: -1.0 is stored only on an ordered "less" (mask 0x5, `jp`
// at 0x00472304). cdecl, one stack word, bare `ret`.

void ResetBelow_4722e0(unsigned key) {
    void* const director = CameraRegistry::FindForTargetEntry(__builtin_bit_cast(int, key));
    if (director != nullptr &&
        At<float>(director, 0x2b8u) < NFS_OBJ(sharedUnitAndBaseInterface, .unity)) {
        At<unsigned>(director, 0x2b8u) = 0xbf800000u;
    }
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x00471C90, nfs::camera::ResetBelow_471c90);
NFS_DIAGNOSTIC_CODE(0x00471C90, nfs::camera::ResetBelow_471c90);
NFS_BIND_CODE(0x004722E0, nfs::camera::ResetBelow_4722e0);
NFS_DIAGNOSTIC_CODE(0x004722E0, nfs::camera::ResetBelow_4722e0);
