#include "game/world/effects/skid_set.h"
#include "game/math/geometry/skidsegment.h"
#include "core/hook.h"

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x00726750. thiscall; a tail jump onto 0x00722030, whose `ret 0x8` is the
// one this answers with. The index at +0xF0 picks a sixteen-byte record six
// records past the object's own head, and that record is what the unpack
// reads. 0x00722030 is ours, so it is called by name.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL SkidSet::ReadLastSegment(void* self, void* point, float* scaled) {
    const unsigned offset =
        static_cast<unsigned>((At<int>(self, 0xf0) + 6) << 4);
    nfs::math::SkidSegment::ReadPointAndOffset(
        reinterpret_cast<const nfs::math::SkidSegment*>(
            &At<unsigned char>(self, offset)), point, scaled);
}

// 0x00726780. thiscall, plain `ret`, no callers in the image.
//
// The slot at +0x2C holds a pointer whose own first word points back. Both
// ends are cleared, and the old pointer is what stays in eax -- zero when
// there was none, because the load happens before the test.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL SkidSet::DetachMaker(void* self) {
    void* const held = At<void*>(self, 0x2c);
    if (held != nullptr) {
        At<void*>(held, 0x0) = nullptr;
        At<void*>(self, 0x2c) = nullptr;
    }
    return held;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00726750, nfs::world::SkidSet::ReadLastSegment);
NFS_DIAGNOSTIC_CODE(0x00726750, nfs::world::SkidSet::ReadLastSegment);
NFS_BIND_CODE(0x00726780, nfs::world::SkidSet::DetachMaker);
NFS_DIAGNOSTIC_CODE(0x00726780, nfs::world::SkidSet::DetachMaker);
