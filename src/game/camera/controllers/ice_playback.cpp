#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/camera/controllers/camera_track_selection.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned);
}
namespace nfs::str { int Compare(const char*, const char*); }

namespace nfs::camera {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

struct __attribute__((may_alias)) PlaybackNode {
    ICELinks links;
    unsigned char unknown08[8];
    volatile float value;
    unsigned char unknown14[3];
    char name[1];
};
struct __attribute__((may_alias)) TrackLifetime {
    unsigned char unknown00[12];
    volatile float started;
    volatile float duration;
};
struct __attribute__((may_alias)) PlaybackSubject {
    unsigned char unknown00[12];
    volatile int kind;
    unsigned char unknown10[0x70];
    void* volatile subject;
};
static_assert(offsetof(PlaybackNode, value) == 0x10);
static_assert(offsetof(PlaybackNode, name) == 0x17);
static_assert(offsetof(TrackLifetime, started) == 0x0c);
static_assert(offsetof(PlaybackSubject, subject) == 0x80);

ICENode* NodeAt(ICERecord& record, unsigned index) {
    void* const head = &record.links;
    void* const node = stl::RingNodeAt_45d380(head, index);
    return node == head ? nullptr : static_cast<ICENode*>(node);
}

long double TickTime(bool gameTicks) {
    const int ticks = gameTicks
        ? Global<int>(NFS_AT(publishedWallClockTicks))
        : Global<int>(NFS_AT(publishedWorldClockTicks));
    return static_cast<long double>(ticks) *
        Global<float>(NFS_AT(sharedQuarterMillisecond));
}

bool TrackExpired(const TrackLifetime& track, bool gameTicks) {
    const volatile int& ticks = gameTicks
        ? Global<int>(NFS_AT(publishedWallClockTicks))
        : Global<int>(NFS_AT(publishedWorldClockTicks));
    unsigned short status;
    // FCOMP (rather than a C++ unordered comparison) preserves native invalid
    // status for NaN inputs, as well as the wide age/division until comparison.
    asm volatile("fildl %[ticks]\n\tfmuls %[scale]\n\t"
                 "fsubs %[start]\n\tfdivs %[duration]\n\t"
                 "fcomps %[one]\n\tfnstsw %%ax"
        : "=a"(status)
        : [ticks] "m"(ticks),
          [scale] "m"(Global<float>(NFS_AT(sharedQuarterMillisecond))),
          [start] "m"(track.started), [duration] "m"(track.duration),
          [one] "m"(Global<float>(NFS_AT(sharedUnitAndBaseInterface)))
        : "st");
    return (status & 0x0100u) == 0;
}

void* CurrentSubject() {
    const unsigned head = NFS_AT(bss_00919650,
        __builtin_offsetof(::nfs::copy::Bss_00919650, field_44));
    const unsigned first = Global<unsigned>(head);
    if (first == head || first == 0 || first - 4u == 0) return nullptr;
    auto* const owner = reinterpret_cast<PlaybackSubject*>(first - 4u);
    return owner->kind == 14 ? owner->subject : nullptr;
}

__attribute__((noipa)) long double ReadNamedIncoming(
    ICEManager* owner, const char* const volatile* actualName) {
    return owner->ReadNamedValue(*actualName);
}
} // namespace

ICENode* ICEManager::CurrentNode() {
    ICERecord* const record = CurrentRecord();
    if (record == nullptr) return nullptr;
    return NodeAt(*record, static_cast<unsigned>(selectedNodeIndex));
}

long double ICEManager::ReadNamedValue(const char* const volatile& actualName) {
    ICERecord* const record = CurrentRecord();
    if (record != nullptr && __builtin_bit_cast(int, static_cast<unsigned>(record->linkedCount)) > 0) {
        // The original formal is first read after CurrentRecord and the
        // initial positive-count test; comparisons then retain that pointer.
        const char* const name = actualName;
        unsigned index = 0;
        for (;;) {
            auto* node = reinterpret_cast<PlaybackNode*>(NodeAt(*record, index));
            const char* const nodeName = reinterpret_cast<const char*>(
                reinterpret_cast<unsigned>(node) + 0x17u);
            if (str::Compare(name, nodeName) == 0) {
                // Compare may mutate the ring. Fetch by the held index again.
                node = reinterpret_cast<PlaybackNode*>(NodeAt(*record, index));
                return node->value;
            }
            const int count = __builtin_bit_cast(int, static_cast<unsigned>(record->linkedCount));
            ++index;
            if (__builtin_bit_cast(int, index) >= count) break;
        }
    }
    return Global<float>(NFS_AT(earlySharedFloatNegativeOne));
}

void ICEManager::RenewHeldTrack() {
    auto* const held = static_cast<TrackLifetime*>(activeTrack);
    if (held != nullptr) {
        if (!TrackExpired(*held, useGameTicks != 0)) return;
    }
    void* const subject = CurrentSubject();
    const int count = fallbackCount;
    ICERecord* const records = fallbackRecords;
    void* const taken = CameraTrackSelection::Choose(subject, records, count);
    if (taken == nullptr) return;
    // Capture the selector before publishing the new track. The tick count
    // itself is read after publication, and the timestamp rounds once to F32.
    const bool gameTicks = useGameTicks != 0;
    activeTrack = taken;
    static_cast<TrackLifetime*>(taken)->started = static_cast<float>(TickTime(gameTicks));
}

ICENode* NFS_THISCALL CurrentNode_4782f0(ICEManager* self) {
    return self->CurrentNode();
}
void NFS_THISCALL RenewHeldEntry_483c90(ICEManager* self) {
    self->RenewHeldTrack();
}
__attribute__((naked, noipa)) long double NFS_THISCALL FindValue_478670(
    [[maybe_unused]] ICEManager* self, [[maybe_unused]] const char* name) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset %%ebp,-8\n\tmovl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register %%ebp\n\tleal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\tpushl %%ecx\n\tcall %c[read]\n\t"
        "addl $8,%%esp\n\tpopl %%ebp\n\t.cfi_restore %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\tret $4\n\t"
        : : [read] "i"(&ReadNamedIncoming));
}
} // namespace nfs::camera

NFS_BIND_CODE(0x004782F0, nfs::camera::CurrentNode_4782f0);
NFS_DIAGNOSTIC_CODE(0x004782F0, nfs::camera::CurrentNode_4782f0);
NFS_BIND_CODE(0x00478670, nfs::camera::FindValue_478670);
NFS_DIAGNOSTIC_CODE(0x00478670, nfs::camera::FindValue_478670);
NFS_BIND_CODE(0x00483C90, nfs::camera::RenewHeldEntry_483c90);
NFS_DIAGNOSTIC_CODE(0x00483C90, nfs::camera::RenewHeldEntry_483c90);
