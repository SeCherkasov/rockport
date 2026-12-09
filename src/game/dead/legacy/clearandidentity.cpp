#include "core/fill.h"
#include "game/render/scene/frame_matrices.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// ClearAndIdentity, zPhysicsBehaviors.obj.

namespace nfs::dead {

// 0x40 bytes at 0x009880A0 cleared, and the 4x4 at 0x00987AB0 set to the
// identity — sixteen words with 0x3F800000 every fifth, which is what an
// unrolled identity looks like when the compiler knows the stride. The
// original spells all sixteen out one after another, from 0x00987AB0 to
// 0x00987AEC inclusive, and stops there.
//
// Sixteen, not twenty: the four words after the matrix are the head of a list
// that a static constructor at 0x00888B30 has already linked to itself, and
// writing zeros over them leaves the list looking non-empty with a null tail.
// Nothing notices until the first thing is appended to it, which happens deep
// in loading — the crash lands in the original's code, on a store through the
// null, and says nothing about who cleared it.
unsigned ClearAndIdentity() {
    ::nfs::ZeroWordsBlock(reinterpret_cast<void*>(NFS_AT_INT(bss_00988050, 0x50)), 0x10u);
    auto* const world = ::nfs::render::DefaultWorldTransform();
    for (unsigned i = 0; i < ::nfs::render::kDefaultWorldTransformElements; ++i) {
        world[i] = (i % 5 == 0) ? 1.0f : 0.0f;
    }
    return 0;
}

}  // namespace nfs::dead

NFS_BIND_CODE(0x006bd830, nfs::dead::ClearAndIdentity);
NFS_DIAGNOSTIC_CODE(0x006bd830, nfs::dead::ClearAndIdentity);
