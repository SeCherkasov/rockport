#include "game/world/streaming/track_streamer_live_regions.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/world/streaming/track_streamer_region.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/roads/trackstreamerqueuesafety.h"
#include "game/file/async/queued_file_service.h"
#include "game/string/string.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"
#include <cstdlib>

namespace nfs::memory { void HeapFree(void*); }
namespace nfs::world {
int Get1PlayerSectionNumber(int code, const char* platform);
namespace {
struct __attribute__((may_alias)) SceneryBindingNode {
    SceneryBindingNode* next;
    SceneryBindingNode* previous;
    short identifier;
};
static_assert(offsetof(SceneryBindingNode, identifier) == 8);
struct __attribute__((may_alias)) RegionName {
    char text[0x40];
};
RegionName& StoredName(TrackStreamer& owner) {
    return *reinterpret_cast<RegionName*>(
        reinterpret_cast<unsigned char*>(&owner) + 0x70);
}
unsigned NameLength(const char* name) {
    // Retain the existing bounded-name policy; native CopyString had no bound.
    if (name == nullptr) std::abort();
    unsigned length = 0;
    while (length < sizeof(RegionName) && name[length] != '\0') ++length;
    if (length == sizeof(RegionName)) std::abort();
    return length;
}
SceneryBindingNode* FindScenery(SceneryBindingNode* sentinel, int identifier) {
    for (auto* node = static_cast<volatile SceneryBindingNode*>(sentinel)->next;
         node != sentinel;
         node = static_cast<volatile SceneryBindingNode*>(node)->next) {
        if (static_cast<volatile SceneryBindingNode*>(node)->identifier == identifier)
            return node;
    }
    return nullptr;
}
class RegionBindings {
public:
    explicit RegionBindings(TrackStreamer& owner) : owner_(owner) {}
    void ResetRequestedZones() {
        auto& fields = Observed();
        fields.field_dc = 0; fields.field_dd = 0;
        fields.field_140 = 0; fields.field_141 = 0;
        fields.field_e0 = 0; fields.field_e4 = 0;
        fields.field_104 = 0;
        fields.field_108 = 0; fields.field_10c = 0; fields.field_110 = 0;
        fields.field_114 = 0;
        fields.field_118 = 0; fields.field_11c = 0; fields.field_120 = 0;
        fields.field_144 = 0; fields.field_148 = 0;
        fields.field_168 = 0;
        fields.field_16c = 0; fields.field_170 = 0; fields.field_174 = 0;
        fields.field_178 = 0;
        fields.field_17c = 0; fields.field_180 = 0; fields.field_184 = 0;
    }
    void RebindScenery(volatile unsigned& actualIndex) {
        // Native captures the initial bound before publishing zero to S+8.
        const int initialCount = Observed().field_4;
        actualIndex = 0;
        if (initialCount <= 0) return;
        unsigned offset = 0;
        for (;;) {
            auto* section = reinterpret_cast<TrackStreamerSectionPrefix*>(
                Observed().field_0 + offset);
            const int raw = static_cast<volatile TrackStreamerSectionPrefix*>(section)->identifier;
            const int identifier = Get1PlayerSectionNumber(raw,
                reinterpret_cast<const char*>(NFS_AT(rdata_008A87A4)));
            const int band = *reinterpret_cast<volatile int*>(NFS_AT(data_00903164));
            const int within = identifier % 100;
            const int twiceBand = __builtin_bit_cast(int, static_cast<unsigned>(band) * 2u);
            const int wanted = within >= band && within < twiceBand
                ? __builtin_bit_cast(int, static_cast<unsigned>(identifier) - static_cast<unsigned>(band))
                : identifier;
            auto* first = reinterpret_cast<SceneryBindingNode*>(&VisibleSectionManager::Shared());
            auto* found = FindScenery(first, wanted);
            if (found == nullptr) {
                auto* second = reinterpret_cast<SceneryBindingNode*>(
                    reinterpret_cast<unsigned char*>(first) + 8);
                found = FindScenery(second, wanted);
            }
            static_cast<volatile TrackStreamerSectionPrefix*>(section)->scenery_section = found;
            const unsigned index = actualIndex;
            const int count = Observed().field_4;
            const unsigned next = index + 1u;
            offset += sizeof(TrackStreamerSectionPrefix);
            actualIndex = next;
            if (__builtin_bit_cast(int, next) >= count) break;
        }
    }
private:
    volatile TrackStreamer& Observed() { return owner_; }
    TrackStreamer& owner_;
};
} // namespace

void TrackStreamer::InitializeRegion(volatile TrackRegionArguments& incoming) {
    const unsigned char flag = *reinterpret_cast<volatile unsigned char*>(&incoming.flagAndIndex);
    // Validation remains before state publication, as in the accepted body.
    NameLength(incoming.name);
    auto& fields = static_cast<volatile TrackStreamer&>(*this);
    const bool flagChanged = fields.field_b0 != flag;
    if (flagChanged) fields.field_b0 = flag;
    // Capture name after flag publication: original S+4 may alias that byte.
    const char* const name = incoming.name;
    const unsigned length = NameLength(name);
    char* const stored = StoredName(*this).text;
    const bool nameChanged = str::CompareNoCase(stored, name) != 0;
    if (nameChanged) {
        for (unsigned index = 0; index <= length; ++index) stored[index] = name[index];
    }
    if (flagChanged || nameChanged) FlushHibernatingSections();
    if (fields.field_b1 != 0) file::QueuedFileService::BlockWhileBusy();
    ClearCurrentZones();
    RegionBindings bindings(*this);
    bindings.ResetRequestedZones();
    bindings.RebindScenery(incoming.flagAndIndex);
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009A3A2C)) = 0;
}
void TrackStreamer::ClearCurrentZones() {
    auto& fields = static_cast<volatile TrackStreamer&>(*this);
    fields.field_de = 0;
    fields.field_f0 = 0; fields.field_e8 = 0; fields.field_ec = 0;
    fields.field_f4 = 0; fields.field_f8 = 0; fields.field_fc = 0; fields.field_100 = 0;
    fields.field_142 = 0;
    fields.field_154 = 0; fields.field_14c = 0; fields.field_150 = 0;
    fields.field_158 = 0; fields.field_15c = 0; fields.field_160 = 0; fields.field_164 = 0;
    fields.field_188 = 0;
    ::nfs::StoreWord<unsigned>(&field_18c, 0, 0u);
    fields.field_191 = 0; fields.field_190 = 0; fields.field_192 = 0; fields.field_193 = 1;
    fields.field_194[0] = '\0';
    ::nfs::StoreWord<unsigned>(&field_19c, 0, 0u);
    fields.field_1a0 = 0; fields.field_1a8 = 0; fields.field_1ac = 0;
    for (auto& entry : fields.field_1b0) entry = nullptr;
    TrackStreamerLiveRegions(*this).DeactivateAll();
}
void TrackStreamer::FlushHibernatingSections() {
    auto& fields = static_cast<volatile TrackStreamer&>(*this);
    unsigned index = 0;
    int count = fields.field_6c4;
    for (;;) {
        // Retain the accepted four-record bounds check, including callback changes.
        if (static_cast<unsigned>(count) > kTrackPendingCapacity) std::abort();
        if (index >= static_cast<unsigned>(count)) break;
        memory::HeapFree(fields.field_6c8[index].data);
        ++index;
        count = fields.field_6c4;
    }
    fields.field_6c4 = 0;
}
void TrackStreamer::SetLoadingPhase(unsigned phase) {
    __asm__ volatile("" : "+r"(phase) : : "memory");
    static_cast<volatile TrackStreamer&>(*this).field_188 = phase;
    const unsigned progress = phase == 0 || phase == 6 ? 0u
        : *reinterpret_cast<volatile unsigned*>(NFS_AT(defaultStreamingPriority));
    file::QueuedFileService::SetPriorityThreshold(progress);
}
void TrackStreamer::RestoreJettisonedSections() {
    auto& fields = static_cast<volatile TrackStreamer&>(*this);
    const unsigned finished = fields.field_1ac;
    const int liveCount = fields.field_2c0;
    if (finished > kTrackFinishedCapacity || !TrackLiveCountValid(liveCount) ||
        finished > kTrackLiveCapacity - static_cast<unsigned>(liveCount)) return;
    for (unsigned index = 0; __builtin_bit_cast(int, index) <
             __builtin_bit_cast(int, static_cast<unsigned>(fields.field_1ac)); ++index) {
        void* const entry = fields.field_1b0[index];
        const int live = fields.field_2c0;
        fields.field_2c4[static_cast<unsigned>(live)] = entry;
        const unsigned before = __builtin_bit_cast(unsigned, static_cast<int>(fields.field_2c0));
        fields.field_2c0 = __builtin_bit_cast(int, before + 1u);
        *reinterpret_cast<volatile unsigned char*>(static_cast<unsigned char*>(entry) + 0x0b) = 1;
    }
    fields.field_1ac = 0;
    fields.field_1a8 = 0;
}
static __attribute__((noipa)) void InitializeTrackRegionIncoming(
    TrackStreamer* owner, volatile TrackRegionArguments* incoming) {
    owner->InitializeRegion(*incoming);
}
// Borrow the real two-word packet, including the flag/index publication cell.
__attribute__((naked)) void NFS_THISCALL InitializeTrackRegion(
    TrackStreamer*, const char*, unsigned) {
    __asm__ volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp, -8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "andl $-16, %%esp\n\tsubl $8, %%esp\n\t"
        "leal 8(%%ebp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[initialize]\n\taddl $8, %%esp\n\tleave\n\t"
        ".cfi_restore %%ebp\n\t.cfi_def_cfa %%esp, 4\n\tret $8\n\t"
        : : [initialize] "i"(&InitializeTrackRegionIncoming) : "memory");
}
void NFS_THISCALL ClearTrackCurrentZones(TrackStreamer* owner) { owner->ClearCurrentZones(); }
void NFS_THISCALL FlushTrackHibernatingSections(TrackStreamer* owner) { owner->FlushHibernatingSections(); }
void NFS_THISCALL SetTrackLoadingPhase(TrackStreamer* owner, unsigned phase) { owner->SetLoadingPhase(phase); }
void NFS_THISCALL RestoreTrackJettisonedSections(TrackStreamer* owner) { owner->RestoreJettisonedSections(); }
} // namespace nfs::world
NFS_BIND_CODE(0x0072c070, nfs::world::InitializeTrackRegion);
NFS_DIAGNOSTIC_CODE(0x0072c070, nfs::world::InitializeTrackRegion);
NFS_BIND_CODE(0x00727c40, nfs::world::ClearTrackCurrentZones);
NFS_DIAGNOSTIC_CODE(0x00727c40, nfs::world::ClearTrackCurrentZones);
NFS_BIND_CODE(0x00727da0, nfs::world::FlushTrackHibernatingSections);
NFS_DIAGNOSTIC_CODE(0x00727da0, nfs::world::FlushTrackHibernatingSections);
NFS_BIND_CODE(0x00727f80, nfs::world::SetTrackLoadingPhase);
NFS_DIAGNOSTIC_CODE(0x00727f80, nfs::world::SetTrackLoadingPhase);
NFS_BIND_CODE(0x00728000, nfs::world::RestoreTrackJettisonedSections);
NFS_DIAGNOSTIC_CODE(0x00728000, nfs::world::RestoreTrackJettisonedSections);
