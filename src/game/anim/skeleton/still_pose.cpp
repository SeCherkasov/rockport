#include "game/anim/skeleton/skeleton_pose.h"

#include "core/hook.h"

namespace nfs::anim {
namespace {

// A borrowed view of the observed payload, not its full allocation format.
class StillPoseSource {
public:
    explicit StillPoseSource(void* payload)
        : payload_(static_cast<const unsigned char*>(payload)),
          hasSideArray_(*reinterpret_cast<const unsigned* const volatile*>(
              payload_ + 0x0c) != nullptr),
          count_(*reinterpret_cast<const volatile int*>(payload_ + 8)) {}

    int Count() const { return count_; }

    void CopyRow(int index, volatile unsigned* row) const {
        const auto* record = reinterpret_cast<const volatile unsigned*>(
            payload_ + 0x10u + static_cast<unsigned>(index) * 0x70u);
        row[0] = record[0];
        row[1] = record[1];
        row[2] = record[2];
        if (hasSideArray_) {
            // Native49FFED/4A00F0: the preceding stores can replace this
            // pointer. Presence is held, but the pointer itself is fresh.
            const auto* side = *reinterpret_cast<
                const unsigned* const volatile*>(payload_ + 0x0c);
            row[3] = static_cast<const volatile unsigned*>(side)[index];
        } else {
            row[3] = 0x3f800000u;
        }
        row[4] = record[4];
        row[5] = record[5];
        row[6] = record[6];
        row[7] = record[7];
        row[8] = record[8];
        row[9] = record[9];
        row[10] = record[10];
        row[11] = 0x3f800000u;
    }

private:
    const unsigned char* const payload_;
    const bool hasSideArray_;
    const int count_;
};

// The native front can enter with only four-byte stack alignment.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL CopyStillPose(void* skeleton, void* destination,
                              const unsigned* selection) {
    const StillPoseSource source(skeleton);
    auto* const output = static_cast<volatile unsigned*>(destination);
    const auto* const mask = static_cast<const volatile unsigned*>(selection);
    for (int index = 0; index < source.Count(); ++index) {
        if (mask != nullptr &&
            (mask[index >> 5] & (1u << (index & 31))) == 0) {
            continue;
        }
        // Rejected entries still occupy twelve words in the destination.
        source.CopyRow(index, output + index * 12);
    }
}
} // namespace

// All original exits restore ECX; ordinary thiscall alone does not do so.
__attribute__((naked)) void NFS_THISCALL SkeletonPose::GetStillPose(
    void*, void*, const unsigned*) {
    asm volatile(
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 1,-8\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[copy]\n\t.cfi_adjust_cfa_offset -8\n\t"
        "popl %%ecx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 1\n\t"
        "ret $8"
        : : [copy] "i"(&CopyStillPose) : "memory");
}
} // namespace nfs::anim

NFS_BIND_CODE(0x0049ff90, nfs::anim::SkeletonPose::GetStillPose);
NFS_DIAGNOSTIC_CODE(0x0049ff90, nfs::anim::SkeletonPose::GetStillPose);
