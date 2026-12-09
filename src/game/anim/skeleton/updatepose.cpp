#include "game/anim/skeleton/skeleton_pose.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/sequences/canimctrl.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep06 {
void Shuffle_45ecf0(void* a, void* b, void* c);;
using Shuffle_45ecf0Fn = void(void* a, void* b, void* c);;
}  // namespace nfs::sweep06

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::anim {
}  // namespace nfs::anim
namespace nfs::sim {
}  // namespace nfs::sim
namespace nfs::sweep06 {
}  // namespace nfs::sweep06



namespace nfs::anim {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// Animation controller pose updates. The three blend parts +0x4C, +0x50,
// +0x48 (in that order) get their slot +0x18 (thiscall: time, the
// controller +0x24, 0) when set; the skeleton ([+0x20]+0x24) then builds
// the pose +0x2C (0x0049FCF0, thiscall, `ret 0xc`: controller, pose, 0).
// The skeleton, controller and pose words are read before the parts run.
using Pose445f30PartFn = void NFS_THISCALL(void* part, unsigned time,
                                           unsigned controller,
                                           unsigned zero);
namespace {

void BlendPart445f30(void* part, unsigned time, unsigned controller) {
    if (part != nullptr) {
        Slot<Pose445f30PartFn>(part, 0x18)(part, time, controller, 0u);
    }
}

}  // namespace

// 0x00445F30, 105 bytes. Pose update at the time +0x68. Thiscall, bare
// `ret`.
void NFS_THISCALL UpdatePose_445f30(void* self) {
    void* const pose = At<void*>(self, 0x2c);
    const unsigned time = At<unsigned>(self, 0x68);
    void* const skeleton = At<void*>(At<void*>(self, 0x20), 0x24);
    const unsigned controller = At<unsigned>(self, 0x24);
    BlendPart445f30(At<void*>(self, 0x4c), time, controller);
    BlendPart445f30(At<void*>(self, 0x50), time, controller);
    BlendPart445f30(At<void*>(self, 0x48), time, controller);
    SkeletonPose::PoseKeyedEntry(
        skeleton, reinterpret_cast<const void*>(controller), pose, nullptr);
}

// 0x00445FA0, 222 bytes. Per-frame pose update: without the force byte
// and with the stamp +0x78 equal to the frame counter at 0x00982B78 it
// answers 1 at once. Otherwise the stamp is taken, +0x74 gets the time
// +0x68, the parts run only while their switches at 0x008EC2B0 (+0x4C),
// 0x008EC2B4 (+0x50) and 0x008EC2AC (+0x48) are set, the pose is built,
// and with bit 0 of +0x34 every bone matrix of the pose (0x40 bytes each,
// count at the reread skeleton's +0x8, signed `jle`) is multiplied in
// place by the skeleton's 0x70-byte records from +0x40 (bMulMatrix
// 0x0045ECF0, cdecl: pose, pose, record). Answers 0. Thiscall, `ret 0x4`.



// 0x00446080, 195 bytes. Pose at a time into a matrix: with no skeleton
// owner (+0x20) the matrix is the identity (1.0 as the word 0x3F800000 on
// the diagonal); otherwise the parts run at that time, the pose is built
// and its root (+0x40) is converted into the matrix (0x00444FE0, cdecl:
// matrix, root). Thiscall, `ret 0x8`.



// 0x004481A0, 105 bytes. Pose update of a second controller layout: the
// parts are +0x48, +0x4C, +0x44 (in that order), the time +0x64; as
// 0x00445F30 otherwise. Thiscall, bare `ret`.


// 0x004482B0, 195 bytes. Pose at a time into a matrix for the second
// layout (parts +0x48, +0x4C, +0x44); as 0x00446080 otherwise. Thiscall,
// `ret 0x8`.


// 0x0044CFE0, 215 bytes. CAnimScene::AnimatedCars_Bind: when the scene's
// property 1 (CAnimScene::FindProperty 0x0044AE10, thiscall, `ret 0x4`)
// exists with +0x10 set, every one of the sixteen 0x10-byte car slots from
// 0x0090DBA4 below 0x0090DCA4 whose +0x8 is not negative gets its car's
// slot +0x94 with 0 (thiscall); then the car's object list (+0x4) is
// searched (0x005D59F0) for 0x004039F0, whose slots +0x60 and +0x64 both
// take the same zeroed three-word frame vector, and for 0x00403F90, whose
// slots +0x24 (1.0), +0x18 (0) and +0x1C (1.0) run in that order.
// Thiscall, bare `ret`.
using Bind44cfe0PropertyFn = void* NFS_THISCALL(void* self, int id);



}  // namespace nfs::anim

NFS_BIND_CODE(0x00445f30, nfs::anim::UpdatePose_445f30);
NFS_DIAGNOSTIC_CODE(0x00445f30, nfs::anim::UpdatePose_445f30);
