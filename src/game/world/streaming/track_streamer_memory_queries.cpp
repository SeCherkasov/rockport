#include "game/world/streaming/track_streamer_memory_queries.h"

#include "core/hook.h"
#include "game/world/roads/trackstreamer.h"
#include "game/world/roads/trackstreamerboundary.h"
#include "game/world/roads/trackstreamerqueuesafety.h"
#include <cstddef>
#include <cstdlib>

namespace nfs::world {
// Accepted pool iterator entries, both thiscall2 / RET8.
void* NFS_THISCALL TSMemoryPool_GetNextAllocatedNode(void*, unsigned char, void*);
void* NFS_THISCALL TSMemoryPool_GetNextFreeNode(void*, unsigned char, void*);

namespace {
struct __attribute__((may_alias)) AllocationRecord {
    unsigned char unk_00[8];
    unsigned tag;
    unsigned bytes;
};
struct __attribute__((may_alias)) SectionOwnership {
    unsigned char unk_00[0x4c];
    unsigned tag;
};
static_assert(offsetof(AllocationRecord, tag) == 8);
static_assert(offsetof(AllocationRecord, bytes) == 12);
static_assert(offsetof(SectionOwnership, tag) == 0x4c);

unsigned TagOf(void* section) {
    return static_cast<volatile SectionOwnership*>(section)->tag;
}

[[gnu::noipa]] unsigned CountIncoming(TrackStreamer* owner,
                                      void** volatile* actualCandidate) {
    return TrackStreamerMemoryQueries(*owner).CountUnclaimedBytes(*actualCandidate);
}
}  // namespace

unsigned TrackStreamerMemoryQueries::ContainsAddress(unsigned address) const {
    auto& fields = static_cast<volatile TrackStreamer&>(owner_);
    const unsigned start = static_cast<unsigned>(fields.field_838);
    const int offset = __builtin_bit_cast(int, address - start);
    if (start == 0u || offset < 0) return 0u;
    return offset < fields.field_83c ? 1u : 0u;
}

unsigned TrackStreamerMemoryQueries::CountUnclaimedBytes(
    void** volatile& actualCandidate) {
    TrackStreamer* heldOwner = &owner_;
    __asm__ volatile("" : "+r"(heldOwner) : : "memory");
    auto& fields = static_cast<volatile TrackStreamer&>(*heldOwner);
    void** candidate = actualCandidate;
    if (candidate != nullptr) *static_cast<void* volatile*>(candidate) = nullptr;

    unsigned total = 0u;
    void* item = TSMemoryPool_GetNextAllocatedNode(fields.field_844, 0, nullptr);
    while (item != nullptr) {
        // Native 72BFB2 holds this count before loading the allocation tag.
        const int liveCount = fields.field_2c0;
        const unsigned tag = static_cast<volatile AllocationRecord*>(item)->tag;
        // Retain the already accepted physical live-table boundary guard.
        if (!TrackLiveCountValid(liveCount)) std::abort();
        bool claimed = false;
        for (int index = 0; index < liveCount; ++index) {
            if (TagOf(fields.field_2c4[index]) == tag) {
                claimed = true;
                break;
            }
        }
        // EDI doubles as the live-slot cursor in native. Only that arm reloads
        // the real output formal before the following callbacks/publication.
        if (liveCount > 0) candidate = actualCandidate;
        if (!claimed) {
            const int count = fields.field_4;
            auto* record = count > 0 ? fields.field_0 : nullptr;
            for (int index = 0; index < count; ++index, record += 0x5c) {
                if (TagOf(record) == tag) {
                    claimed = true;
                    break;
                }
            }
        }
        if (!claimed) {
            total += static_cast<volatile AllocationRecord*>(item)->bytes;
            TSMemoryPool* heldPool = fields.field_844;
            __asm__ volatile("" : "+r"(heldPool) : : "memory");
            if (TSMemoryPool_GetNextFreeNode(heldPool, 0, item) != nullptr &&
                TSMemoryPool_GetNextFreeNode(heldPool, 1, item) != nullptr &&
                candidate != nullptr) {
                *static_cast<void* volatile*>(candidate) =
                    static_cast<unsigned char*>(item) + 0x11;
            }
        }
        // The two tests share heldPool; advancing reacquires the current pool.
        item = TSMemoryPool_GetNextAllocatedNode(fields.field_844, 0, item);
    }
    return total;
}

unsigned TrackStreamerMemoryQueries::AvailableBytes() {
    TrackStreamer* heldOwner = &owner_;
    __asm__ volatile("" : "+r"(heldOwner) : : "memory");
    auto& fields = static_cast<volatile TrackStreamer&>(*heldOwner);
    volatile TSMemoryPool* pool = fields.field_844;
    const unsigned char changed = pool->field_d;
    pool->field_d = 0;
    if (changed != 0) {
        void** candidate = nullptr;
        fields.field_840 = TrackStreamerMemoryQueries(*heldOwner)
                               .CountUnclaimedBytes(candidate);
    }
    const unsigned bytes = static_cast<unsigned>(fields.field_83c);
    return bytes - fields.field_840;
}

unsigned NFS_THISCALL TrackUserMemoryContains(void* owner, unsigned address) {
    return TrackStreamerMemoryQueries(*static_cast<TrackStreamer*>(owner))
        .ContainsAddress(address);
}
unsigned NFS_THISCALL TrackUserMemoryAvailable(void* owner) {
    return TrackStreamerMemoryQueries(*static_cast<TrackStreamer*>(owner))
        .AvailableBytes();
}
// The output formal can be changed by an accepted pool callback. Borrow it.
__attribute__((naked)) unsigned NFS_THISCALL CountTrackUserMemory(void*, void**) {
    __asm__ volatile(
        "pushl %%ebp\n\t"
        ".cfi_def_cfa_offset 8\n\t"
        ".cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%ecx\n\t"
        "call %P[count]\n\t"
        "addl $8,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa %%esp,4\n\t"
        ".cfi_restore %%ebp\n\t"
        "ret $4\n\t"
        : : [count] "i" (&CountIncoming) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x00723a50, nfs::world::TrackUserMemoryContains);
NFS_DIAGNOSTIC_CODE(0x00723a50, nfs::world::TrackUserMemoryContains);
NFS_BIND_CODE(0x0072bf80, nfs::world::CountTrackUserMemory);
NFS_DIAGNOSTIC_CODE(0x0072bf80, nfs::world::CountTrackUserMemory);
NFS_BIND_CODE(0x0072da70, nfs::world::TrackUserMemoryAvailable);
NFS_DIAGNOSTIC_CODE(0x0072da70, nfs::world::TrackUserMemoryAvailable);
