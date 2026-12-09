#include "core/field.h"
#include "game/anim/skeleton/skeleton_pose.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// Bodies of zEAXSound.obj that have no file of their own yet.

namespace nfs::audio {

// 0x004A1130, 20 bytes. Poses the bones through 0x0049FCF0 (thiscall
// `ret 0xc`, same ecx) with no mask. Thiscall, two stack words, `ret 0x8`.
void NFS_THISCALL Pose_4a1130(void* self, void* records, void* matrices) {
    ::nfs::anim::SkeletonPose::PoseKeyedEntry(self, records, matrices, nullptr);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004A1150, 20 bytes. Same as 0x004A1130 with 0x0049FE50. Thiscall, two
// stack words, `ret 0x8`.
unsigned NFS_THISCALL Compose_4a1150(void* self, void* first, void* out) {
    return ::nfs::anim::SkeletonPose::ComposeTransposed(
        self, static_cast<unsigned char*>(first),
        static_cast<unsigned char*>(out), nullptr);
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {using Pose4Fn_4a6c80 = void NFS_THISCALL(void* self, unsigned first,
                                         unsigned second, void* out);

}  // namespace

// 0x004A6C80, 17 bytes. Poses through 0x004A6BA0 (thiscall `ret 0xc`,
// same ecx) with two zero words and the argument as output. Thiscall,
// one stack word, `ret 0x4`.
void NFS_THISCALL Pose_4a6c80(void* self, void* out) {
    ::nfs::CodeAt<Pose4Fn_4a6c80>(0x004a6ba0u)(self, 0u, 0u, out);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a1130, nfs::audio::Pose_4a1130);
NFS_DIAGNOSTIC_CODE(0x004a1130, nfs::audio::Pose_4a1130);
NFS_BIND_CODE(0x004a1150, nfs::audio::Compose_4a1150);
NFS_DIAGNOSTIC_CODE(0x004a1150, nfs::audio::Compose_4a1150);
NFS_BIND_CODE(0x004a6c80, nfs::audio::Pose_4a6c80);
NFS_DIAGNOSTIC_CODE(0x004a6c80, nfs::audio::Pose_4a6c80);
