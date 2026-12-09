#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "core/original_data/unreferenced/objects.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/postracepursuitscreen.h"

#include "core/hook.h"
#include "core/original_data/location.h"
#include "game/race/parameters/race_parameters.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend { bool VersionMatches_56dc00(); }
namespace nfs::attrib { unsigned NFS_THISCALL GMilestone_GetLocalizationTag(const void*); }
namespace nfs::str { unsigned HashFormatted(const char*, ...); }
namespace nfs::shape19 {
template<auto Text> unsigned NFS_STDCALL HashFormattedWith(unsigned);
}
namespace nfs::race {
template<unsigned Field> float NFS_THISCALL GetValue_5edc00(void*, unsigned);
float NFS_THISCALL GetValue_5ee220(void*);
}

namespace nfs::frontend {
namespace {
using Word = unsigned __attribute__((may_alias));
template<class T> T Read(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> T Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
unsigned Bits(const volatile float& value) {
    return *reinterpret_cast<const volatile Word*>(&value);
}
unsigned ReachedMilestone(const volatile float& best,
                          const volatile float& current) {
    unsigned reached;
    // Native 5A2447 compares both rounded words before allocating the row,
    // even on allocation failure. Keep FCOMP's unordered/status behaviour;
    // a C++ comparison can move past the allocator and later callbacks.
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax\n\t"
                 "testb $1,%%ah\n\tsete %%al\n\tmovzbl %%al,%%eax"
                 : "=a"(reached) : "m"(best), "m"(current)
                 : "cc", "memory", "st");
    return reached;
}
unsigned KindOfName(unsigned name) {
    if (name == 0x5392e4fdu) return 4;
    return name == 0x033fa23au ? 3u : 2u;
}
}

struct PostRacePursuitScreen::MilestoneFrame {
    PostRacePursuitScreen* owner;
    void* allocation;
    volatile int stage = -1;
};

void NFS_THISCALL PostRacePursuitScreen::SetupMilestones(PostRacePursuitScreen* self) {
    MilestoneFrame state{self, nullptr};
    platform::RunWithRuntimeCleanup(BuildMilestones, ReleaseMilestone, &state);
}
void PostRacePursuitScreen::ReleaseMilestone(void* payload) {
    auto& state = *static_cast<MilestoneFrame*>(payload);
    const int stage = state.stage;
    state.stage = -1;
    if (stage == 0 || stage == 1)
        CleanupAllocation(state.allocation, NFS_AT(rdata_008A26CC), 0);
}
void PostRacePursuitScreen::BuildMilestones(void* payload) {
    auto& state = *static_cast<MilestoneFrame*>(payload);
    void* const world = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (world == nullptr) return;
    auto* const list = &state.owner->scroller;
    const auto* const parameters = static_cast<const race::RaceParameters*>(Read<void*>(world, 0x1968));
    if (parameters != nullptr && parameters->ReadFlag(0x2b1f54f6u, 7u) != 0 &&
        !VersionMatches_56dc00()) {
        const unsigned firstName = parameters->NameHash();
        unsigned kind = (firstName == 0x033fa23au || firstName == 0x5392e4fdu) ? 3u : 2u;
        void* const manager = ::nfs::attrib::GameplayManager::Current();
        const unsigned name = parameters->NameHash();
        const volatile float best = race::GetValue_5edc00<0x18u>(manager, name);
        const volatile float current = static_cast<float>(parameters->RecordScalar());
        if (parameters->NameHash() == 0x5392e4fdu) kind = 4;
        const unsigned reached = ReachedMilestone(best, current);
        void* const storage = ::nfs::memory::runtime::Allocate(0x2c);
        state.allocation = storage;
        state.stage = 0;
        void* datum = nullptr;
        if (storage != nullptr) {
            // These float32 words are captured before the integer reader and
            // formatted-name callback, as in the pending native argument packet.
            const unsigned currentBits = Bits(current);
            const unsigned bestBits = Bits(best);
            const unsigned record = static_cast<unsigned>(parameters->RecordInteger());
            const unsigned key =
                shape19::HashFormattedWith<NFS_COPY_LOCATION(rdata_008A1068)>(record);
            datum = ConstructDatum(storage, kind, key, bestBits, currentBits, reached);
        }
        state.stage = -1;
        list->AppendDatum(datum);
        return;
    }

    const unsigned stage = Read<unsigned char>(Read<void*>(
        Global<void*>(NFS_AT(bss_0091CF90)), 0x10), 0xb0);
    void* const manager = ::nfs::attrib::GameplayManager::Current();
    void* milestone = static_cast<attrib::GameplayManager*>(manager)->FirstMilestone(0, stage);
    while (milestone != nullptr) {
        const unsigned kind = KindOfName(Read<unsigned>(milestone, 0));
        const unsigned char sort = Read<unsigned char>(milestone, 8);
        const unsigned flag = sort == 3 ? 1u : (sort == 4 ? 2u : 0u);
        void* const storage = ::nfs::memory::runtime::Allocate(0x2c);
        state.allocation = storage;
        state.stage = 1;
        void* datum = nullptr;
        if (storage != nullptr) {
            const unsigned tag = attrib::GMilestone_GetLocalizationTag(milestone);
            const unsigned key = str::HashFormatted(
                reinterpret_cast<const char*>(NFS_AT(rdata_008A10F4)), tag);
            const unsigned fourth = Read<unsigned>(milestone, 0xc);
            const volatile float value = race::GetValue_5ee220(milestone);
            datum = ConstructDatum(storage, kind, key, Bits(value), fourth, flag);
        }
        state.stage = -1;
        AppendDatum(list, datum);
        milestone = ::nfs::attrib::GameplayManager::Current()->NextMilestone(
            static_cast<attrib::MilestoneRecord*>(milestone), 0, stage);
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005a2390, nfs::frontend::PostRacePursuitScreen::SetupMilestones);
NFS_DIAGNOSTIC_CODE(0x005a2390, nfs::frontend::PostRacePursuitScreen::SetupMilestones);
