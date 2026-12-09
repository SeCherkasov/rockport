#include "game/world/streaming/track_streamer_reservations.h"
#include "game/world/streaming/track_streamer_memory_budget.h"
#include "game/world/streaming/track_streamer_sections.h"
#include "game/world/roads/trackstreamerqueuesafety.h"
#include "game/memory/allocation/heap.h"
#include "core/hook.h"

namespace nfs::world {
// Accepted immediate services; their algorithms and ownership stay in their TUs.
void* NFS_THISCALL PickBestRecord_72c410(void*);
namespace {
volatile TrackStreamer& Fields(TrackStreamer& owner) { return owner; }
volatile TrackStreamerSectionPrefix& Fields(TrackStreamerSectionPrefix& section) {
    return section;
}
struct __attribute__((may_alias)) SectionBudgetEntry {
    unsigned char unk_00[0x20];
    unsigned accountedBytes;
};
static_assert(offsetof(SectionBudgetEntry, accountedBytes) == 0x20);
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
class MemoryPressure {
public:
    explicit MemoryPressure(TrackStreamer& owner) : owner_(owner) {}
    unsigned char Settle() {
        // A zero result means either no eligible section or a zero-size release.
        while (owner_.ReleaseOldestSection() != 0u) {}
        Fields(owner_).field_2c = 0u;
        unsigned reclaimed = 0;
        unsigned carried;
        for (;;) {
            Refresh();
            carried = Ask();
            if (carried == 0u) break;
            if (Signed(Fields(owner_).field_2c) >= 16) return 0;
            Refresh();
            const unsigned released = owner_.ReleaseOldestSection();
            reclaimed += released;
            if (Signed(released) > 0) continue;
            int free = Signed(memory::HeapTotalFree(7u));
            while (Signed(reclaimed + 0x4000u) > free) {
                if (!EvictOne()) break;
                Ask();
                Refresh();
                free = Signed(memory::HeapTotalFree(7u));
            }
            if (EvictOne()) continue;
            Ask();
            break;
        }
        PublishBudget(carried);
        return 1;
    }
private:
    void Refresh() { owner_.ReleaseReservedSections(); }
    unsigned Ask() {
        // Native reuses one uninitialized output cell across every query.
        return ReservePendingTrackSections(&owner_, &scratch_);
    }
    bool EvictOne() {
        Fields(owner_).field_191 = 1u;
        auto* section = static_cast<TrackStreamerSectionPrefix*>(
            PickBestRecord_72c410(&owner_));
        if (!TrackCanJettison(&owner_, section)) return false;
        owner_.JettisonSection(section);
        return true;
    }
    void PublishBudget(unsigned carried) {
        auto& owner = Fields(owner_);
        carried += owner.field_1a8;
        owner.field_1a0 = 0u;
        unsigned budget = memory::HeapTotalFree(7u) - carried;
        const int count = owner.field_4;
        if (count > 0) {
            auto* cursor = owner.field_0;
            for (int left = count; left > 0; --left, cursor += 0x5cu) {
                auto& section = Fields(*reinterpret_cast<TrackStreamerSectionPrefix*>(cursor));
                if (section.flags == 0u && section.state != 0u)
                    budget += reinterpret_cast<volatile SectionBudgetEntry*>(cursor)->accountedBytes;
            }
        }
        owner.field_1a0 = budget;
    }
    TrackStreamer& owner_;
    int scratch_;
};
}
unsigned char TrackStreamer::SettleMemoryBudget() {
    return MemoryPressure(*this).Settle();
}
unsigned TrackStreamer::JettisonSection(TrackStreamerSectionPrefix* section) {
    // Preserve the previously accepted capacity/membership policy before effects.
    if (!TrackCanJettison(this, section)) return 0u;
    auto* heldSection = section;
    // Native retains this identity across release callbacks and queue publications.
    asm volatile("" : "+r"(heldSection) : : "memory");
    auto& owner = Fields(*this);
    auto& entry = Fields(*heldSection);
    const unsigned bytes = owner.field_1a8;
    const unsigned finished = owner.field_1ac;
    owner.field_1a8 = bytes + entry.byte_size;
    owner.field_1b0[finished] = heldSection;
    owner.field_1ac = owner.field_1ac + 1u;
    if (entry.state == 4u) UnactivateSection(*heldSection);
    if (entry.state == 3u) ReleaseSection(*heldSection);
    entry.flags = 0u;
    const int index = TrackFindLive(this, heldSection);
    if (index < 0) return 0u;
    // Volatile accesses preserve fresh count and the advancing pointer publications.
    int position = index;
    while (position < Signed(static_cast<unsigned>(owner.field_2c0) - 1u)) {
        void* const next = owner.field_2c4[position + 1];
        owner.field_2c4[position] = next;
        ++position;
    }
    const unsigned remaining = static_cast<unsigned>(owner.field_2c0) - 1u;
    owner.field_2c0 = Signed(remaining);
    return remaining;
}
bool TrackStreamer::JettisonLeastImportantSection() {
    auto* section = static_cast<TrackStreamerSectionPrefix*>(PickBestRecord_72c410(this));
    if (!TrackCanJettison(this, section)) return false;
    JettisonSection(section);
    return true;
}
unsigned char NFS_THISCALL SettleTrackMemoryBudget(TrackStreamer* owner) {
    return owner->SettleMemoryBudget();
}
unsigned NFS_THISCALL JettisonTrackSection(TrackStreamer* owner,
        TrackStreamerSectionPrefix* section) { return owner->JettisonSection(section); }
bool NFS_THISCALL JettisonLeastImportantTrackSection(TrackStreamer* owner) {
    return owner->JettisonLeastImportantSection();
}
} // namespace nfs::world

NFS_BIND_CODE(0x0072fba0, nfs::world::SettleTrackMemoryBudget);
NFS_DIAGNOSTIC_CODE(0x0072fba0, nfs::world::SettleTrackMemoryBudget);
NFS_BIND_CODE(0x0072c370, nfs::world::JettisonTrackSection);
NFS_DIAGNOSTIC_CODE(0x0072c370, nfs::world::JettisonTrackSection);
NFS_BIND_CODE(0x0072db60, nfs::world::JettisonLeastImportantTrackSection);
NFS_DIAGNOSTIC_CODE(0x0072db60, nfs::world::JettisonLeastImportantTrackSection);
