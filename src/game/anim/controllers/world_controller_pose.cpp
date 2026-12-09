#if defined(__i386__)
#include "game/anim/skeleton/skeleton_pose.h"
#include "game/anim/controllers/world_controller.h"
#include "core/original.h"
#include "game/math/transforms/transform.h"
#include "game/world/render/matrix_multiply.h"
namespace nfs::anim {
namespace {
struct __attribute__((may_alias)) PoseSource { unsigned char unknown00[0x24]; unsigned char* volatile skeleton; };
struct __attribute__((may_alias)) Skeleton { unsigned unknown00[2]; int volatile boneCount; };
using Blend = void NFS_THISCALL(void*, unsigned, void*, unsigned);
void BlendChannel(void* part, unsigned time, void* samples) {
    if (part == nullptr) return;
    void* const table = *reinterpret_cast<void* volatile*>(part);
    auto* const blend = *reinterpret_cast<Blend* volatile*>(reinterpret_cast<unsigned>(table) + 0x18u);
    blend(part, time, samples, 0);
}
}
void CWorldAnimCtrl::BuildCapturedPose() {
    void* const pose = matrices;
    const unsigned time = cursorWord;
    auto* const source = static_cast<PoseSource*>(poseSource);
    void* const skeleton = source->skeleton;
    void* const first = channels[1];
    void* const capturedSamples = samples;
    BlendChannel(first, time, capturedSamples);
    BlendChannel(channels[2], time, capturedSamples);
    BlendChannel(channels[0], time, capturedSamples);
    SkeletonPose::PoseKeyedEntry(skeleton, capturedSamples, pose, nullptr);
}
void CWorldAnimCtrl::BuildPose() { BuildCapturedPose(); }
int CWorldAnimCtrl::UpdatePose() {
    BuildCapturedPose();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        auto* const source = static_cast<PoseSource*>(poseSource);
        auto* const bones = source->skeleton;
        const int count = reinterpret_cast<Skeleton*>(bones)->boneCount;
        unsigned char* matrix = matrices;
        auto* record = bones + 0x40;
        for (int left = count; left > 0; --left) {
            Named(&::nfs::world::eMulMatrix)(matrix, record, matrix);
            record += 0x70; matrix += 0x40;
        }
    }
    return 0;
}
void CWorldAnimCtrl::PoseAt(unsigned timeWord, void* matrix) {
    const volatile unsigned words[] = {timeWord, reinterpret_cast<unsigned>(matrix)};
    PoseAtArguments(words);
}
void CWorldAnimCtrl::PoseAtArguments(const volatile unsigned* words) {
    auto* const source = static_cast<PoseSource*>(poseSource);
    if (source == nullptr) {
        auto* const out = reinterpret_cast<volatile unsigned*>(words[1]);
        out[1]=0; out[2]=0; out[3]=0; out[4]=0; out[6]=0; out[7]=0;
        out[8]=0; out[9]=0; out[11]=0; out[12]=0; out[13]=0; out[14]=0;
        out[0]=0x3f800000u; out[5]=0x3f800000u; out[10]=0x3f800000u; out[15]=0x3f800000u;
        return;
    }
    unsigned char* const pose = matrices;
    void* const skeleton = source->skeleton;
    const unsigned time = words[0];
    void* const first = channels[1];
    void* const capturedSamples = samples;
    BlendChannel(first, time, capturedSamples);
    BlendChannel(channels[2], time, capturedSamples);
    BlendChannel(channels[0], time, capturedSamples);
    SkeletonPose::PoseKeyedEntry(skeleton, capturedSamples, pose, nullptr);
    void* const output = reinterpret_cast<void*>(words[1]);
    reinterpret_cast<const math::Matrix4*>(pose + 0x40)->CopyTo(*static_cast<math::Matrix4*>(output));
}
}  // namespace nfs::anim

#else
#include "game/anim/controllers/controller_pose.h"
#include "game/anim/controllers/world_controller.h"
#include "game/math/transforms/transform.h"
#include "game/world/render/matrix_multiply.h"
namespace nfs::anim {
namespace {
void BlendChannel(void* raw, unsigned time, void* samples) {
    if (!raw) return;
    auto& channel = *static_cast<NativePoseChannel*>(raw);
    channel.sample(channel.owner, time, samples, nullptr);
}
void Identity(void* destination) {
    auto* out = static_cast<volatile unsigned*>(destination);
    out[1] = 0;
    out[2] = 0;
    out[3] = 0;
    out[4] = 0;
    out[6] = 0;
    out[7] = 0;
    out[8] = 0;
    out[9] = 0;
    out[11] = 0;
    out[12] = 0;
    out[13] = 0;
    out[14] = 0;
    out[0] = 0x3f800000u;
    out[5] = 0x3f800000u;
    out[10] = 0x3f800000u;
    out[15] = 0x3f800000u;
}
void BindPose(CWorldAnimCtrl& controller) {
    auto* const source = static_cast<NativePoseSource*>(controller.poseSource);
    auto* const bones = source->skeleton;
    const int count = bones->count;
    unsigned char* matrix = controller.matrices;
    const unsigned char* record = bones->records + 0x30;
    for (int left = count; left > 0; --left) {
        world::eMulMatrix(matrix, record, matrix);
        record += 0x70;
        matrix += 0x40;
    }
}
}  // namespace
void CWorldAnimCtrl::BuildCapturedPose() {
    void* const pose = matrices;
    const unsigned time = cursorWord;
    auto* const source = static_cast<NativePoseSource*>(poseSource);
    auto* const skeleton = source->skeleton;
    void* const first = channels[1];
    void* const capturedSamples = samples;
    BlendChannel(first, time, capturedSamples);
    BlendChannel(channels[2], time, capturedSamples);
    BlendChannel(channels[0], time, capturedSamples);
    SkeletonPose::PoseKeyedView(*skeleton, capturedSamples, pose, nullptr);
}
void CWorldAnimCtrl::BuildPose() { BuildCapturedPose(); }
int CWorldAnimCtrl::UpdatePose() {
    BuildCapturedPose();
    if (flags & 1u) BindPose(*this);
    return 0;
}
void CWorldAnimCtrl::PoseAt(unsigned timeWord, void* matrix) {
    auto* const source = static_cast<NativePoseSource*>(poseSource);
    if (!source) {
        Identity(matrix);
        return;
    }
    unsigned char* const pose = matrices;
    auto* const skeleton = source->skeleton;
    void* const first = channels[1];
    void* const capturedSamples = samples;
    BlendChannel(first, timeWord, capturedSamples);
    BlendChannel(channels[2], timeWord, capturedSamples);
    BlendChannel(channels[0], timeWord, capturedSamples);
    SkeletonPose::PoseKeyedView(*skeleton, capturedSamples, pose, nullptr);
    reinterpret_cast<const math::Matrix4*>(pose + 0x40)
        ->CopyTo(*static_cast<math::Matrix4*>(matrix));
}
}  // namespace nfs::anim
#endif
