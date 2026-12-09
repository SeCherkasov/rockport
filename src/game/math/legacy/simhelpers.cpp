#include "core/hook.h"
#include "core/original.h"

namespace nfs::math {
bool TurnedBoxesOverlap(const void* first, const void* second, void* answer);;
using TurnedBoxesOverlapFn = bool(const void* first, const void* second, void* answer);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
bool SphereAgainstOrientedBox_6ec5c0(void* sphere, void* box, void* contact);
}  // namespace nfs::math



// Bodies of zSim.obj that have no file of their own yet.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x006ECAB0, 121 bytes. thiscall, `ret 0x4`. The contact depth at +0x90 is
// reset to -100000 (0xC7C35000) first; then the kinds at +0x94 of the two
// shapes pick the test: both 1, 0x006E7D20; both 2, 0x006EC950; one of
// each, 0x006EC5C0 with the kind-2 shape first. Any other pair is false.
// The object is the third argument of every test as well.
bool NFS_THISCALL Collide_6ecab0(void* self, void* other) {
    using TestFn = bool(void*, void*, void*);
    const unsigned char mine = At<unsigned char>(self, 0x94);
    At<unsigned>(self, 0x90) = 0xc7c35000u;
    if (mine == 1) {
        const unsigned char theirs = At<unsigned char>(other, 0x94);
        if (theirs == 1) {
            return ::nfs::Named<::nfs::math::TurnedBoxesOverlapFn>(&::nfs::math::TurnedBoxesOverlap)(self, other, self);
        }
        if (theirs == 2) {
            return ::nfs::Named<TestFn>(&::nfs::math::SphereAgainstOrientedBox_6ec5c0)(other, self, self);
        }
        return false;
    }
    if (mine == 2) {
        const unsigned char theirs = At<unsigned char>(other, 0x94);
        if (theirs == 2) {
            return ::nfs::CodeAt<TestFn>(0x006ec950u)(self, other, self);
        }
        if (theirs == 1) {
            return ::nfs::Named<TestFn>(&::nfs::math::SphereAgainstOrientedBox_6ec5c0)(self, other, self);
        }
    }
    return false;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006ecab0, nfs::math::Collide_6ecab0);
NFS_DIAGNOSTIC_CODE(0x006ecab0, nfs::math::Collide_6ecab0);
