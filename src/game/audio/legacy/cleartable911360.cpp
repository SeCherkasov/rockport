#include "core/fill.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/anim/resources/sized_allocation_freelists.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
// A table of 0x100 words at 0x00911360 cleared, the twenty-six words after it
// cleared one at a time, and one word carried across from 0x009117D0 to
// 0x00911760 before any of it. The carry happens first and the clear stops
// exactly at 0x00911760, so the two do not overlap — the order is not a
// coincidence but it is also not load-bearing.
unsigned ClearTable911360() {
    ::nfs::anim::AnimationPoolCursor() = reinterpret_cast<unsigned>(::nfs::anim::AnimationPoolBase());
    ::nfs::ZeroWordsBlock(anim::SizedAllocationFreeLists(), anim::kSizedAllocationFreeListCount);
    auto* const words = reinterpret_cast<volatile unsigned*>(NFS_AT(bss_00911768));
    for (unsigned index = 0; index != ::nfs::copy::kAudioStartupClearWordCount; ++index)
        words[index] = 0;
    return 0;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0049d020, nfs::audio::ClearTable911360);
NFS_DIAGNOSTIC_CODE(0x0049d020, nfs::audio::ClearTable911360);
