#include "game/anim/resources/animation_library_allocators.h"
#include "game/memory/runtime_memory.h"
#include "game/anim/skeleton/skeleton_pose.h"
#include "game/anim/controllers/animation_part.h"

#include "core/original.h"
#include "core/fill.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
struct __attribute__((may_alias)) SkeletonAsset {
    unsigned char unknown00[8];
    unsigned volatile bones;
};
struct __attribute__((may_alias)) SkeletonRecord {
    unsigned char unknown00[0x24];
    SkeletonAsset* volatile asset;
};
using AllocateMatrices = void*(unsigned, unsigned);
using ReleaseMatrices = void(void*, unsigned);
static_assert(offsetof(SkeletonRecord, asset) == 0x24);
static_assert(offsetof(SkeletonAsset, bones) == 8);
}

void CAnimPart::ReleaseStorage() {
    unsigned* const heldPose = pose;
    skeleton = nullptr;
    if (heldPose != nullptr) {
        ::nfs::memory::runtime::Release(heldPose);
        pose = nullptr;
    }
    void* const heldMatrices = matrices;
    poseWords = 0;
    if (heldMatrices != nullptr) {
        auto* const release = ::nfs::anim::ReadAnimationReleaser<ReleaseMatrices, true>();
        release(heldMatrices, 0x40u);
        matrices = nullptr;
    }
}

void CAnimPart::Release() {
    ReleaseStorage();
    boneCount = 0;
}

int CAnimPart::Initialize(void* description) { return InitializeArgument(description); }
int CAnimPart::InitializeArgument(void* const volatile& argument) {
    ReleaseStorage();
    // 0x0044AB45 captures the actual argument after both frees and before the
    // final count reset. A callback can replace that incoming word.
    auto* const description = static_cast<SkeletonRecord*>(argument);
    boneCount = 0;
    skeleton = description;
    SkeletonAsset* const poseAsset = description->asset;
    const unsigned words = poseAsset->bones * 12u;
    poseWords = words;
    pose = static_cast<unsigned*>(::nfs::memory::runtime::Allocate(words * 4u));
    if (static_cast<int>(words) > 0) {
        unsigned* const first = pose;
        const unsigned address = reinterpret_cast<unsigned>(first);
        const unsigned owner = reinterpret_cast<unsigned>(this);
        // The allocated row block cannot change its own published pointer.
        // Keep the native reload loop for null, wrapping or owner-aliasing spans.
        const bool bounded = first != nullptr && words <= ~0u / 4u &&
            address <= ~0u - words * 4u && owner <= ~0u - sizeof(*this);
        if (bounded && (address + words * 4u <= owner ||
                        owner + sizeof(*this) <= address)) {
            ZeroWordsBlock(first, words);
        } else {
            // Preserve the first read/store and the original null-fault point.
            *reinterpret_cast<volatile unsigned*>(first) = 0;
            for (unsigned index = 1; static_cast<int>(index) < static_cast<int>(words); ++index) {
                unsigned* const current = pose;
                *reinterpret_cast<volatile unsigned*>(reinterpret_cast<unsigned>(current) + index * 4u) = 0;
            }
        }
    }
    if (pose != nullptr) {
        SkeletonAsset* const matrixAsset = description->asset;
        const unsigned count = matrixAsset->bones;
        boneCount = count;
        auto* const allocate = ::nfs::anim::ReadAnimationAllocator<AllocateMatrices, true>();
        void* const allocated = allocate(count << 6, 0);
        matrices = allocated;
        if (allocated != nullptr) {
            unsigned* const destination = pose;
            SkeletonAsset* const stillAsset = description->asset;
            SkeletonPose::GetStillPose(stillAsset, destination, nullptr);
            return 1;
        }
    }
    Release();
    return 0;
}
}  // namespace nfs::anim
