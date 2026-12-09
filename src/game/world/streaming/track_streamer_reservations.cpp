#include "game/world/streaming/streaming_memory_blocks.h"
#include "platform/debug_break.h"
#include "game/world/streaming/streaming_memory_reservation.h"
#include "game/world/streaming/track_streamer_reservations.h"
#include "game/world/streaming/track_streamer_dispatch.h"
#include "game/world/streaming/track_streamer_sections.h"
#include "game/world/roads/trackstreamer.h"
#include "game/memory/allocation/heap.h"
#include "core/hook.h"
#include <cstdlib>

namespace nfs::shape13 {
template <unsigned First, unsigned Second> unsigned IsOneOfTwo(int);
}
namespace nfs::world {
// Existing pool operations retain their own allocation and descriptor contracts.
namespace {
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
volatile TrackStreamer& Observe(TrackStreamer& owner) { return owner; }
struct __attribute__((may_alias)) ReservedSection {
    unsigned char unk_00[8];
    short identifier;
    unsigned char unk_0a;
    unsigned char wanted;
    unsigned state;
    unsigned char unk_10[8];
    unsigned byteCount;
    unsigned char unk_1c[0x30];
    void* allocation;
    TrackDiscBundle* bundle;
};
struct __attribute__((may_alias)) ReservationEntry {
    unsigned short key;
    short blockIndex;
    ReservedSection* section;
};
static_assert(offsetof(ReservedSection, wanted) == 0x0b);
static_assert(offsetof(ReservedSection, state) == 0x0c);
static_assert(offsetof(ReservedSection, byteCount) == 0x18);
static_assert(offsetof(ReservedSection, allocation) == 0x4c);
static_assert(offsetof(ReservedSection, bundle) == 0x50);
static_assert(sizeof(ReservationEntry) == 8);
volatile ReservedSection& Section(void* address) {
    return *reinterpret_cast<volatile ReservedSection*>(address);
}
volatile ReservationEntry* Entries(TrackDiscBundle* bundle) {
    return reinterpret_cast<volatile ReservationEntry*>(
        reinterpret_cast<unsigned char*>(bundle) + sizeof(TrackDiscBundle));
}
void* Reserve(TSMemoryPool* pool, unsigned bytes, TrackDiscBundle* bundle,
              int wholeBundle, unsigned place) {
    const char* const name = reinterpret_cast<const char*>(bundle) + 8u;
    return reinterpret_cast<void*>(ReserveStreamingMemory(
        pool, bytes, name, static_cast<unsigned>(wholeBundle), 0, place));
}
class SectionReservations {
public:
    explicit SectionReservations(TrackStreamer& owner) : owner_(owner) {}
    unsigned Prepare(int* volatile& actualTotal) {
        if (Observe(owner_).field_188 == 5u) ReserveBundles();
        if (ReserveIndividualSections()) {
            Observe(owner_).field_190 = 1u;
            return deferredBytes_;
        }
        // Native captures the pointer before clearing the flag, then publishes.
        int* const output = actualTotal;
        const unsigned total = totalBytes_;
        asm volatile("" : : "r"(output) : "memory");
        Observe(owner_).field_190 = 0u;
        *reinterpret_cast<volatile int*>(output) = Signed(total);
        return deferredBytes_;
    }
private:
    static bool IsReady(TrackDiscBundle* bundle) {
        const int count = static_cast<volatile TrackDiscBundle*>(bundle)->sectionCount;
        int ready = 0;
        volatile ReservationEntry* const entries = Entries(bundle);
        while (ready < count) {
            auto& section = Section(entries[ready].section);
            if (section.wanted == 0u || section.state != 0u) break;
            ++ready;
        }
        return ready == count;
    }
    void ReserveBundles() {
        auto* bundle = reinterpret_cast<TrackDiscBundle*>(Observe(owner_).field_8);
        while (reinterpret_cast<unsigned>(bundle) <
               reinterpret_cast<unsigned>(Observe(owner_).field_c)) {
            asm volatile("" : "+r"(bundle) : : "memory");
            auto& observed = *static_cast<volatile TrackDiscBundle*>(bundle);
            if (IsReady(bundle)) {
                TSMemoryPool* const pool = Observe(owner_).field_844;
                const unsigned bytes = observed.byteCount;
                const int available = LargestStreamingMemorySpan(pool);
                if (Signed(bytes) <= available) {
                    void* base = Reserve(Observe(owner_).field_844, bytes, bundle, 1, 0u);
                    asm volatile("" : "+r"(base) : : "memory");
                    ReleaseStreamingMemoryBlock(Observe(owner_).field_844, base);
                    volatile ReservationEntry* const entries = Entries(bundle);
                    for (int index = 0; index < observed.sectionCount; ++index) {
                        auto* section = entries[index].section;
                        asm volatile("" : "+r"(section) : : "memory");
                        auto& entry = Section(section);
                        entry.bundle = bundle;
                        const unsigned offset = static_cast<unsigned>(
                            static_cast<int>(entries[index].blockIndex)) << 7u;
                        const unsigned place = reinterpret_cast<unsigned>(base) + offset;
                        entry.allocation = reinterpret_cast<void*>(place);
                        entry.state = 1u;
                        const unsigned bytes = entry.byteCount;
                        Reserve(Observe(owner_).field_844, bytes, bundle, 0, place);
                        ++reservedCount_;
                    }
                    totalBytes_ += observed.byteCount;
                }
            }
            const int count = observed.sectionCount;
            bundle = reinterpret_cast<TrackDiscBundle*>(reinterpret_cast<unsigned>(bundle) +
                0x14u + (static_cast<unsigned>(count) << 3u));
        }
    }
    bool IsWanted(const volatile ReservedSection& entry) {
        const int identifier = entry.identifier;
        if (identifier == 0x9c4 || identifier == 0x960 || identifier == 0x8fc ||
            identifier == 0x834 || identifier == 0xa28) return true;
        // Native holds the phase across its identifier callback.
        const unsigned phase = Observe(owner_).field_188;
        if (phase == 1u && shape13::IsOneOfTwo<0x59u, 0x57u>(identifier) == 0u)
            return false;
        return phase != 3u || shape13::IsOneOfTwo<0x58u, 0x55u>(identifier) != 0u;
    }
    bool ReserveIndividualSections() {
        unsigned index = 0;
        while (Signed(index) < Observe(owner_).field_2c0) {
            auto* section = static_cast<ReservedSection*>(Observe(owner_).field_2c4[index]);
            asm volatile("" : "+r"(section) : : "memory");
            auto& entry = Section(section);
            if (entry.state == 0u && IsWanted(entry)) {
                const unsigned bytes = entry.byteCount;
                totalBytes_ += bytes;
                const unsigned available = memory::HeapLargestFreeBlock(7u);
                if (Signed(bytes) > Signed(available)) {
                    deferredBytes_ += bytes;
                    Observe(owner_).field_28 = Observe(owner_).field_28 + 1u;
                } else {
                    void* block = memory::HeapAlloc(bytes, 0x2087u);
                    asm volatile("" : "+r"(block) : : "memory");
                    if (block == nullptr) ::nfs::platform::BreakIntoDebugger();
                    ++reservedCount_;
                    entry.allocation = block;
                    entry.state = 1u;
                    if (Signed(reservedCount_) > 1) return true;
                }
            }
            ++index;
        }
        return false;
    }
    TrackStreamer& owner_;
    unsigned totalBytes_ = 0;
    unsigned reservedCount_ = 0;
    unsigned deferredBytes_ = 0;
};
unsigned __attribute__((noipa)) ReserveIncoming(TrackStreamer* owner,
                                               int* volatile* actualTotal) {
    return owner->ReservePendingSections(*actualTotal);
}
} // namespace

unsigned TrackStreamer::ReservePendingSections(int* volatile& actualTotal) {
    return SectionReservations(*this).Prepare(actualTotal);
}
void TrackStreamer::ReleaseReservedSections() {
    auto* owner = this;
    asm volatile("" : "+r"(owner) : : "memory");
    const int firstCount = Observe(*owner).field_4;
    Observe(*owner).field_28 = 0u;
    if (firstCount <= 0) return;
    unsigned offset = 0;
    unsigned index = 0;
    do {
        auto* section = reinterpret_cast<ReservedSection*>(
            reinterpret_cast<unsigned>(Observe(*owner).field_0) + offset);
        auto& entry = Section(section);
        if (entry.state == 1u) {
            asm volatile("" : "+r"(section) : : "memory");
            memory::HeapFree(entry.allocation);
            Section(section).bundle = nullptr;
            Section(section).allocation = nullptr;
            Section(section).state = 0u;
        }
        ++index;
        offset += 0x5cu;
    } while (Signed(index) < Observe(*owner).field_4);
}
void TrackStreamer::CompleteDiscBundle(TrackDiscBundle* bundle) {
    auto* owner = this;
    asm volatile("" : "+r"(owner), "+r"(bundle) : : "memory");
    auto& observed = *static_cast<volatile TrackDiscBundle*>(bundle);
    const int count = observed.sectionCount;
    const unsigned loading = Observe(*owner).field_20;
    // Retain the accepted malformed-input boundary of the existing callback.
    if (count < 0 || loading == 0u ||
        (count > 0 && loading > 0xffffffffu - (static_cast<unsigned>(count) - 1u)))
        std::abort();
    Observe(*owner).field_20 = loading + static_cast<unsigned>(count) - 1u;
    volatile ReservationEntry* const entries = Entries(bundle);
    for (int index = 0; index < observed.sectionCount; ++index) {
        auto* section = entries[index].section;
        asm volatile("" : "+r"(section) : : "memory");
        Section(section).bundle = nullptr;
        TrackSectionLoaded(owner, reinterpret_cast<TrackStreamerSectionPrefix*>(section));
    }
}
// Native 7283AC reads the original output-pointer cell after every callback.
unsigned __attribute__((naked)) NFS_THISCALL ReservePendingTrackSections(
        TrackStreamer*, int*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[invoke]\n\tleave\n\t.cfi_def_cfa %%esp,4\n\t"
        ".cfi_restore %%ebp\n\tret $4\n\t"
        : : [invoke] "i" (&ReserveIncoming) : "memory");
}
void NFS_THISCALL ReleaseReservedTrackSections(TrackStreamer* owner) {
    owner->ReleaseReservedSections();
}
void NFS_THISCALL CompleteTrackDiscBundle(TrackStreamer* owner, TrackDiscBundle* bundle) {
    owner->CompleteDiscBundle(bundle);
}
} // namespace nfs::world

NFS_BIND_CODE(0x00728170, nfs::world::ReservePendingTrackSections);
NFS_DIAGNOSTIC_CODE(0x00728170, nfs::world::ReservePendingTrackSections);
NFS_BIND_CODE(0x007239b0, nfs::world::ReleaseReservedTrackSections);
NFS_DIAGNOSTIC_CODE(0x007239b0, nfs::world::ReleaseReservedTrackSections);
NFS_BIND_CODE(0x0072c2b0, nfs::world::CompleteTrackDiscBundle);
NFS_DIAGNOSTIC_CODE(0x0072c2b0, nfs::world::CompleteTrackDiscBundle);
