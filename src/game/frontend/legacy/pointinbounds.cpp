#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// PointInBounds, zFe.obj.

namespace nfs::frontend {
// 0x0054E760. Asks whether a point falls inside the bounding box of an
// object. The box comes out of 0x00542360, which is handed a frame primed
// with plus and minus forty thousand on both axes and two zero words after
// it.
//
// The box comes back in no particular order, so the original sorts each axis
// before the four compares. Both halves of every compare are spelled the way
// the original spells them, and the halves are not the same: the low edge is
// `< low` on `test ah,1` and the high edge is "not <= high" on the parity of
// `test ah,0x41`. A point that cannot be compared at all -- which is what a
// NaN gives -- falls outside on either, and that is what the two spellings
// preserve.
bool PointInBounds_54e760(float x, float y, void* object) {
    if (object == nullptr) {
        return false;
    }

    float box[4] = {40000.0f, 40000.0f, -40000.0f, -40000.0f};
    ::nfs::CodeAt<void(void*, float*, int, int)>(0x00542360u)(object, box, 0, 0);

    if (box[0] > box[2]) {
        const float low = box[0];
        box[0] = box[2];
        box[2] = low;
    }
    if (box[1] > box[3]) {
        const float low = box[1];
        box[1] = box[3];
        box[3] = low;
    }

    if (x < box[0]) {
        return false;
    }
    if (!(x <= box[2])) {
        return false;
    }
    if (y < box[1]) {
        return false;
    }
    if (!(y <= box[3])) {
        return false;
    }
    return true;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054e760, nfs::frontend::PointInBounds_54e760);
NFS_DIAGNOSTIC_CODE(0x0054e760, nfs::frontend::PointInBounds_54e760);
