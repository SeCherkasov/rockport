#include "game/audio/music/pursuit_music_plan.h"
#include "core/hook.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
typedef unsigned Word __attribute__((may_alias));

Word GlobalWord(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
Word ObjectWord(Word object, Word offset) {
    return *reinterpret_cast<volatile Word*>(object + offset);
}

class PlanSelection {
public:
    static bool ReadingIsNonPositive() {
        const Word root = GlobalWord(NFS_AT(bss_0091CF90));
        const Word readingOwner = ObjectWord(root, 0x10);
        const auto* const reading = reinterpret_cast<const float*>(readingOwner + 0x4cu);
        const auto* const zero = reinterpret_cast<const float*>(NFS_AT(sharedFloatZero));
        unsigned short status;
        // Keep the F32 x87 comparison and unordered status at this boundary.
        asm volatile("flds (%1)\n\tfcomps (%2)\n\tfnstsw %%ax"
            : "=a"(status) : "r"(reading), "r"(zero) : "st", "memory");
        const unsigned relation = status & 0x4100u;
        return relation == 0x0100u || relation == 0x4000u;
    }
    static int WorldPlan() {
        // This global is read only after the reading accepts a plan.
        const Word world = GlobalWord(NFS_AT(bss_00911FA8));
        return ObjectWord(world, 0x70) == 1u ? 0 : 1;
    }
};
static_assert(sizeof(Word) == 4);
} // namespace

__attribute__((noipa))
int NFS_THISCALL PursuitMusicPlan::Select(SFXObj_PFEATrax*) {
    if (PlanSelection::ReadingIsNonPositive()) return -1;
    return PlanSelection::WorldPlan();
}
} // namespace nfs::audio

NFS_BIND_CODE(0x004df460, nfs::audio::PursuitMusicPlan::Select);
NFS_DIAGNOSTIC_CODE(0x004df460, nfs::audio::PursuitMusicPlan::Select);
