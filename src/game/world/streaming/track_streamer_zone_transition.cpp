#include "game/file/async/queued_file_service.h"
#include "game/render/scene/render_frame_stamp.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/world/streaming/track_streamer_zone_transition.h"
#include "game/world/streaming/track_section_labels.h"
#include "game/world/streaming/track_streamer_live_regions.h"
#include "game/world/streaming/track_streamer_loading.h"
#include "game/world/streaming/track_streamer_reservations.h"
#include "game/world/streaming/track_streamer_sections.h"
#include "game/world/roads/trackstreamerboundary.h"
#include "game/init/game_frame_pump.h"
#include "game/file/archives/chunk_loader.h"
#include "game/string/string.h"
#include "core/hook.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

#include <cstddef>

namespace nfs::world {
long double FrameBudget_65c770();

// The remaining motion fields belong to the accepted prediction service.
struct __attribute__((may_alias)) TrackZoneTransitionSlot {
    unsigned positionX;
    float positionY;
    unsigned char unk08[0x16];
    short wanted;
    unsigned char unk20[8];
    unsigned previousX;
    float previousY;
    float changedAt;
    unsigned pending[4];
    unsigned char unk44[0x20];
};
static_assert(sizeof(TrackZoneTransitionSlot) == 0x64);
static_assert(offsetof(TrackZoneTransitionSlot, wanted) == 0x1e);
static_assert(offsetof(TrackZoneTransitionSlot, previousX) == 0x28);
static_assert(offsetof(TrackZoneTransitionSlot, previousY) == 0x2c);
static_assert(offsetof(TrackZoneTransitionSlot, changedAt) == 0x30);
static_assert(offsetof(TrackZoneTransitionSlot, pending) == 0x34);

namespace {
struct __attribute__((may_alias)) TransitionFields {
    TrackStreamerSectionPrefix* sections;
    int sectionCount;
    unsigned char unk08[0x1c];
    unsigned loadedCount;
    unsigned char unk28[0x98];
    TrackZoneTransitionSlot slots[2];
    unsigned phase;
    unsigned char unk18c[4];
    unsigned char flags190;
    unsigned char flags191;
    unsigned char unk192;
    unsigned char boundaryChanged;
    char label[8];
    float changedAt;
    unsigned remaining;
    unsigned char unk1a4[4];
    unsigned queued;
    unsigned finishedCount;
    unsigned finished[64];
    unsigned char refreshPending;
    unsigned char unk2b1[0xb];
    unsigned char releasedSections;
};
static_assert(offsetof(TransitionFields, loadedCount) == 0x24);
static_assert(offsetof(TransitionFields, slots) == 0xc0);
static_assert(offsetof(TransitionFields, phase) == 0x188);
static_assert(offsetof(TransitionFields, boundaryChanged) == 0x193);
static_assert(offsetof(TransitionFields, label) == 0x194);
static_assert(offsetof(TransitionFields, changedAt) == 0x19c);
static_assert(offsetof(TransitionFields, remaining) == 0x1a0);
static_assert(offsetof(TransitionFields, queued) == 0x1a8);
static_assert(offsetof(TransitionFields, finished) == 0x1b0);
static_assert(offsetof(TransitionFields, refreshPending) == 0x2b0);
static_assert(offsetof(TransitionFields, releasedSections) == 0x2bc);

volatile TransitionFields& Fields(TrackStreamer& owner) {
    return *reinterpret_cast<volatile TransitionFields*>(&owner);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
using BoundaryScore = long double NFS_THISCALL(TrackStreamerBoundaryPrefix*,
                                               const void*, float);

TrackStreamerBoundaryPrefix* FindBoundary(TrackStreamerBoundaryPrefix* first,
                                          int key) {
    auto& sections = VisibleSectionManager::Shared();
    const unsigned firstAddress = reinterpret_cast<unsigned>(&sections.field_0);
    const unsigned secondAddress = reinterpret_cast<unsigned>(&sections.field_8);
    auto* end = reinterpret_cast<TrackStreamerBoundaryPrefix*>(firstAddress);
    for (auto* node = first; node != end;
         node = static_cast<TrackStreamerBoundaryPrefix*>(
             reinterpret_cast<volatile TrackStreamerBoundaryPrefix*>(node)->next)) {
        if (reinterpret_cast<volatile TrackStreamerBoundaryPrefix*>(node)->identifier == key)
            return node;
    }
    end = reinterpret_cast<TrackStreamerBoundaryPrefix*>(secondAddress);
    for (auto* node = Global<TrackStreamerBoundaryPrefix*>(secondAddress); node != end;
         node = static_cast<TrackStreamerBoundaryPrefix*>(
             reinterpret_cast<volatile TrackStreamerBoundaryPrefix*>(node)->next)) {
        if (reinterpret_cast<volatile TrackStreamerBoundaryPrefix*>(node)->identifier == key)
            return node;
    }
    return nullptr;
}

// Native FCOMP compares the F32 least against a wide ST0 reply; unordered
// replaces the least too. Only the selected reply is rounded to F32.
void KeepLesser(volatile float& least, long double sample) {
    __asm__ volatile(
        "fldt %[sample]\n\tflds %[least]\n\tfcomp %%st(1)\n\t"
        "fnstsw %%ax\n\ttestb $5,%%ah\n\tjnp 1f\n\t"
        "fstps %[least]\n\tjmp 2f\n1:\tfstp %%st(0)\n2:"
        : [least] "+m"(least)
        : [sample] "m"(sample)
        : "eax", "st", "cc", "memory");
}
bool BeyondResetDistance(volatile float& least) {
    unsigned char status;
    __asm__ volatile(
        "flds %[least]\n\tfcomps %[threshold]\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tsetz %[status]"
        : [status] "=qm"(status)
        : [least] "m"(least),
          [threshold] "m"(Global<float>(NFS_AT(rdata_008B27D0)))
        : "eax", "st", "cc", "memory");
    return status != 0;
}

// The Y history is an x87 F32 store (including its NaN behavior), while X is
// raw transport. Both source words are captured before publishing wanted.
void CaptureHistory(volatile TrackZoneTransitionSlot& slot, short wanted) {
    __asm__ volatile(
        "flds %[y]\n\tmovl %[x],%%eax\n\tmovw %w[wanted],%[id]\n\t"
        "fstps %[previousY]\n\tmovl %%eax,%[previousX]"
        : [id] "=m"(slot.wanted), [previousY] "=m"(slot.previousY),
          [previousX] "=m"(slot.previousX)
        : [y] "m"(slot.positionY), [x] "m"(slot.positionX), [wanted] "r"(wanted)
        : "eax", "st", "memory");
}
} // namespace

bool TrackStreamerZoneTransition::NeedsBoundaryReset(
    TrackStreamerBoundaryPrefix* previous, TrackStreamerBoundaryPrefix* next) {
    if (!previous || !next) return true;
    auto* old = reinterpret_cast<volatile TrackStreamerBoundaryPrefix*>(previous);
    if (old->point_count <= 0) return true;
    volatile float least = 10000.0f;
    auto* point = reinterpret_cast<const unsigned char*>(previous) +
                  sizeof(TrackStreamerBoundaryPrefix);
    for (int index = 0; index < old->point_count; ++index, point += 8) {
        const long double sample = CodeAt<BoundaryScore>(0x007247e0u)(next, point, 999.0f);
        KeepLesser(least, sample);
    }
    return BeyondResetDistance(least);
}

void TrackStreamerZoneTransition::ReplaceSlot(TrackStreamer& owner,
                                             TrackZoneTransitionSlot& slot,
                                             short wanted) {
    const int showing = reinterpret_cast<volatile TrackZoneTransitionSlot*>(&slot)->wanted;
    if (showing == wanted) return;
    auto* first = static_cast<TrackStreamerBoundaryPrefix*>(
        static_cast<void* volatile&>(VisibleSectionManager::Shared().field_0));
    auto* previous = FindBoundary(first, showing);
    auto* next = FindBoundary(first, wanted);
    if (NeedsBoundaryReset(previous, next)) Fields(owner).boundaryChanged = 1;
    auto& history = *reinterpret_cast<volatile TrackZoneTransitionSlot*>(&slot);
    CaptureHistory(history, wanted);
    history.changedAt = static_cast<float>(FrameBudget_65c770());
    for (unsigned index = 0; index < 4; ++index) history.pending[index] = 0;
}

void TrackStreamerZoneTransition::NameSlot(TrackStreamer& owner, unsigned index,
                                          int wanted) {
    // This intentionally aliases destination/source and can extend into19C,
    // as the native diagnostic label does. It is not a bounded new string.
    auto* label = reinterpret_cast<char*>(&owner) + offsetof(TransitionFields, label);
    if (index == 0) {
        if (wanted > 0) {
            str::Format(label, Text(NFS_AT(rdata_008B2A68)),
                        static_cast<signed char>(wanted / 100 + 0x40), wanted % 100);
        } else {
            auto* bytes = reinterpret_cast<volatile char*>(label);
            bytes[0] = '-'; bytes[1] = '-'; bytes[2] = '\0';
        }
    } else if (wanted > 0) {
        auto* spare = AcquireTrackSectionLabelBuffer();
        str::Format(spare, Text(NFS_AT(rdata_008B2A68)),
                    static_cast<signed char>(wanted / 100 + 0x40), wanted % 100);
        str::Format(label, Text(NFS_AT(rdata_008B2B38)), label, spare);
    }
}

void TrackStreamerZoneTransition::ReleaseInactive(TrackStreamer& owner) {
    volatile auto& maintenanceGate = TrackLoadingMaintenanceGate();
    maintenanceGate = 1;
    auto& state = Fields(owner);
    unsigned released = 0;
    unsigned offset = 0;
    int index = 0;
    int count = state.sectionCount;
    while (index < count) {
        auto* section = reinterpret_cast<TrackStreamerSectionPrefix*>(
            reinterpret_cast<unsigned char*>(state.sections) + offset);
        auto& fields = *reinterpret_cast<volatile TrackStreamerSectionPrefix*>(section);
        if (fields.state == 4 && fields.flags == 0) {
            const signed char letter = static_cast<signed char>(fields.identifier / 100 + 0x40);
            if (letter != 'Y' && letter != 'W' && letter != 'X' && letter != 'U') {
                fields.field_3c = nullptr;
                const unsigned stamp = ::nfs::render::RenderFrameStamp();
                Global<unsigned char>(NFS_AT(bss_00915F78)) = 1;
                const unsigned bytes = fields.field_54;
                void* data = fields.data;
                __asm__ volatile("" : "+r"(section), "+r"(data) : : "memory");
                fields.field_3c = reinterpret_cast<void*>(stamp);
                file::ChunkRun::Unload(data, bytes);
                Global<unsigned char>(NFS_AT(bss_00915F78)) = 0;
                state.loadedCount = state.loadedCount - 1u;
                reinterpret_cast<volatile TrackStreamerSectionPrefix*>(section)->state = 3;
                ReleaseTrackSection(&owner, section);
                ++released;
            }
        }
        count = state.sectionCount;
        ++index;
        offset += 0x5cu;
    }
    maintenanceGate = 0;
    if (static_cast<int>(released) > 0) {
        init::GameFramePump::PollIdle();
        state.releasedSections = 1;
    }
}

void TrackStreamerZoneTransition::StartLoading(TrackStreamer& owner) {
    ReleaseReservedTrackSections(&owner);
    auto& state = Fields(owner);
    state.phase = 1;
    file::QueuedFileService::SetPriorityThreshold(Global<unsigned>(NFS_AT(defaultStreamingPriority)));
    state.flags191 = 0;
    state.flags190 = 0;
    state.remaining = 0;
    state.queued = 0;
    state.finishedCount = 0;
    for (unsigned index = 0; index < 64; ++index) state.finished[index] = 0;
    TrackStreamer::UpdateRegionSortKeys(&owner);
    TrackStreamerLiveRegions(owner).RecalculateWeight();
}

void TrackStreamerZoneTransition::Switch(const short* volatile& actualZones) {
    auto* owner = &owner_;
    __asm__ volatile("" : "+r"(owner) : : "memory");
    Fields(*owner).changedAt = static_cast<float>(FrameBudget_65c770());
    Fields(*owner).refreshPending = 0;
    for (unsigned index = 0; index < 2; ++index) {
        int wanted = actualZones[index];
        __asm__ volatile("" : "+r"(wanted) : : "memory");
        auto* slot = reinterpret_cast<TrackZoneTransitionSlot*>(
            reinterpret_cast<unsigned char*>(owner) + 0xc0u + index * 0x64u);
        ReplaceSlot(*owner, *slot, static_cast<short>(wanted));
        NameSlot(*owner, index, wanted);
    }
    TrackStreamer::SubmitRegionIdentifiers(owner);
    ReleaseInactive(*owner);
    StartLoading(*owner);
}

__attribute__((noipa)) void TrackStreamerZoneTransition::SwitchIncoming(
    TrackStreamer* owner, const short* volatile* actualZones) {
    TrackStreamerZoneTransition(*owner).Switch(*actualZones);
}

__attribute__((naked)) void NFS_THISCALL SwitchTrackStreamingZones(
    TrackStreamer*, const short*) {
    __asm__ volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[run]\n\taddl $8,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_restore %%ebp\n\t.cfi_def_cfa %%esp,4\n\tret $4"
        : : [run] "i"(&TrackStreamerZoneTransition::SwitchIncoming) : "memory");
}
} // namespace nfs::world

NFS_BIND_CODE(0x00730460, nfs::world::SwitchTrackStreamingZones);
NFS_DIAGNOSTIC_CODE(0x00730460, nfs::world::SwitchTrackStreamingZones);
