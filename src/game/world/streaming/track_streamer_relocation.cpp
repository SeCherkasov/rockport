#include "game/containers/partition_sort.h"
#include "game/world/streaming/streaming_memory_override.h"
#include "game/world/streaming/streaming_memory_blocks.h"
#include "game/world/streaming/streaming_memory_reservation.h"
#include "game/world/streaming/track_streamer_relocation.h"
#include "game/world/streaming/track_streamer_reservations.h"
#include "game/world/streaming/track_streaming_parameters.h"
#include "game/world/roads/trackstreamer.h"
#include "game/time/clock.h"
#include "core/hook.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace detail {
constinit const TrackStreamingParameters trackStreamingParameters{
    __builtin_bit_cast(float, 0x4332cf98u),
    "HoleMovement",
    "UndoHoleMovement",
};
}  // namespace detail

void* NFS_THISCALL Step_727b10(void*, unsigned char, void*);
void* NFS_THISCALL TSMemoryPool_GetNextAllocatedNode(void*, unsigned char, void*);
void* NFS_THISCALL TSMemoryPool_GetNextFreeNode(void*, unsigned char, void*);
void* NFS_THISCALL FindByField4c_723680(void*, void*);
namespace {
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
unsigned Bits(int value) { return __builtin_bit_cast(unsigned, value); }
struct __attribute__((may_alias)) PoolRun {
    PoolRun* next;
    PoolRun* previous;
    unsigned address;
    unsigned byteCount;
    unsigned char allocated;
};
struct __attribute__((may_alias)) SectionAllocation {
    unsigned char unk_00[0x4c];
    unsigned address;
};
static_assert(offsetof(PoolRun, address) == 8);
static_assert(offsetof(PoolRun, byteCount) == 12);
static_assert(offsetof(PoolRun, allocated) == 16);
volatile PoolRun& Run(PoolRun* run) { return *run; }
volatile TrackPoolMove& Move(TrackPoolMove* move) { return *move; }
PoolRun* FreeRun(TSMemoryPool* pool, unsigned char direction, PoolRun* after) {
    return static_cast<PoolRun*>(TSMemoryPool_GetNextFreeNode(pool, direction, after));
}
PoolRun* UsedRun(TSMemoryPool* pool, unsigned char direction, PoolRun* after) {
    return static_cast<PoolRun*>(TSMemoryPool_GetNextAllocatedNode(pool, direction, after));
}
PoolRun* Step(TSMemoryPool* pool, unsigned char direction, PoolRun* after) {
    return static_cast<PoolRun*>(Step_727b10(pool, direction, after));
}

// Trial reservations change the pool's bookkeeping, then Undo restores each
// original address. They do not copy the bytes or transfer section ownership.
class TrackPoolRelocationPlan {
public:
    TrackPoolRelocationPlan(TrackStreamer& owner,
                           volatile TrackPoolRelocationArguments& incoming,
                           volatile unsigned& continuation)
        : owner_(owner), incoming_(incoming), continuation_(continuation) {}

    int Build() {
        (void)time::bGetTicker();
        TSMemoryPool* const pool = Pool();
        cursor_ = incoming_.moves;
        asm volatile("" : "+r"(cursor_) : : "memory");
        static_cast<volatile TSMemoryPool*>(pool)->field_c = 0u;
        for (;;) {
            const int target = incoming_.target;
            if (target != 0) {
                if (LargestStreamingMemorySpan(Pool()) >= target) break;
            } else {
                const unsigned deferred = ReservePendingTrackSections(&owner_, &pendingBytes_);
                owner_.ReleaseReservedSections();
                if (deferred == 0u) break;
            }
            if (incoming_.mode != 0) {
                TSMemoryPool* const heldPool = Pool();
                // Keep the established omission of the native no-op ring walk.
                const int known = static_cast<volatile TSMemoryPool*>(heldPool)->field_14;
                if (known == LargestStreamingMemorySpan(heldPool)) break;
            }
            const int mode = incoming_.mode;
            if (count_ == Bits(incoming_.limit)) { failed_ = true; break; }
            Move(cursor_).source = 0u;
            Selection selected;
            switch (mode) {
            case 0: case 2: case 3: selected = SelectAdjacent(); break;
            case 1: selected = SelectWindow(); break;
            case 4: case 5: selected = SelectWidest(); break;
            default: selected = Selection::Failed; break;
            }
            if (selected == Selection::Finished) break;
            if (selected == Selection::Failed || !Apply()) { failed_ = true; break; }
        }
        Undo();
        static_cast<volatile TSMemoryPool*>(Pool())->field_c = 1u;
        int* const output = incoming_.movedBytes;
        if (output != nullptr) *reinterpret_cast<volatile int*>(output) = Signed(totalBytes_);
        return failed_ ? -1 : Signed(count_);
    }
private:
    enum class Selection { Candidate, Finished, Failed };
    volatile TrackStreamer& Owner() { return owner_; }
    TSMemoryPool* Pool() { return Owner().field_844; }
    bool HasSection(unsigned address) {
        return FindByField4c_723680(&owner_, reinterpret_cast<void*>(address)) != nullptr;
    }
    void WriteChoice(PoolRun* node, PoolRun* hole, bool backwards) {
        Move(cursor_).byteCount = Run(node).byteCount;
        Move(cursor_).source = Run(node).address;
        unsigned destination;
        if (backwards) destination = Run(hole).address;
        else {
            const unsigned bytes = Run(hole).byteCount;
            const unsigned address = Run(hole).address;
            destination = bytes + address - Move(cursor_).byteCount;
        }
        Move(cursor_).destination = destination;
    }
    Selection SelectAdjacent() {
        TSMemoryPool* const pool = Pool();
        const unsigned char backwards = incoming_.mode == 3 ? 1u : 0u;
        auto* hole = FreeRun(pool, backwards, nullptr);
        asm volatile("" : "+r"(hole) : : "memory");
        auto* node = UsedRun(pool, backwards, hole);
        if (node == nullptr)
            return incoming_.mode == 0 ? Selection::Finished : Selection::Failed;
        WriteChoice(node, hole, backwards != 0u);
        if (incoming_.mode == 0 && !HasSection(Move(cursor_).source))
            return Selection::Finished;
        return Selection::Candidate;
    }
    Selection SelectWidest() {
        const unsigned char backwards = incoming_.mode == 5 ? 1u : 0u;
        TSMemoryPool* pool = Pool();
        auto* hole = FreeRun(pool, backwards, nullptr);
        asm volatile("" : "+r"(hole) : : "memory");
        auto* node = UsedRun(pool, backwards, hole);
        if (node == nullptr) return Selection::Failed;
        unsigned widest = 0u;
        bool first = true;
        do {
            asm volatile("" : "+r"(node) : : "memory");
            if (FreeRun(pool, backwards, node) != nullptr &&
                (first || Signed(Run(node).byteCount) <= Signed(Run(hole).byteCount))) {
                auto* before = Step(pool, backwards == 0u ? 1u : 0u, node);
                asm volatile("" : "+r"(before) : : "memory");
                auto* after = Step(pool, backwards, node);
                first = false;
                unsigned span = Run(node).byteCount;
                if (before != nullptr && Run(before).allocated == 0u) span += Run(before).byteCount;
                if (after != nullptr && Run(after).allocated == 0u) span += Run(after).byteCount;
                if (Signed(span) > Signed(widest)) {
                    widest = span;
                    WriteChoice(node, hole, backwards != 0u);
                }
            }
            pool = Pool();
            node = UsedRun(pool, backwards, node);
        } while (node != nullptr);
        return Selection::Candidate;
    }
    struct Window {
        PoolRun* left = nullptr;
        PoolRun* right = nullptr;
        PoolRun* biggest = nullptr;
        unsigned freeBytes = 0u;
        unsigned usedBytes = 0u;
        unsigned keptBytes = 0u;
        int count = 0;
        // Native has 32 scratch words, followed by its original return cell.
        // The extra sort item borrows that word when all 32 runs are present.
        int sizes[33]{};
    };
    static Window MeasureWindow(TSMemoryPool* pool, PoolRun* left, PoolRun* right) {
        Window window;
        window.left = left;
        window.right = right;
        const unsigned leftBytes = Run(left).byteCount;
        window.freeBytes = leftBytes + Run(right).byteCount;
        auto* node = Step(pool, 1u, left);
        asm volatile("" : "+r"(node) : : "memory");
        window.usedBytes = Run(node).byteCount;
        window.sizes[0] = Signed(Run(node).byteCount);
        window.count = 1;
        window.biggest = node;
        window.keptBytes = window.usedBytes;
        if (Step(pool, 1u, node) != right) {
            for (;;) {
                if (node == nullptr || window.count >= 32) break;
                node = Step(pool, 1u, node);
                asm volatile("" : "+r"(node) : : "memory");
                if (node != nullptr) {
                    window.usedBytes += Run(node).byteCount;
                    window.sizes[window.count] = Signed(Run(node).byteCount);
                    ++window.count;
                    if (Signed(Run(node).byteCount) > Signed(Run(window.biggest).byteCount))
                        window.biggest = node;
                }
                if (Step(pool, 1u, node) == right) break;
            }
            window.keptBytes = window.usedBytes;
        }
        return window;
    }
    int ReadWindowSlot(const Window& window, int slot) {
        return slot == 32 ? Signed(continuation_) : window.sizes[slot];
    }
    void WriteWindowSlot(Window& window, int slot, int value) {
        if (slot == 32) continuation_ = Bits(value);
        else window.sizes[slot] = value;
    }
    bool CanPlaceWindow(Window& window, unsigned& firstFree) {
        auto* begin = reinterpret_cast<unsigned char*>(window.sizes);
        auto* end = reinterpret_cast<unsigned char*>(window.sizes + window.count + 1);
        if (window.count == 32) window.sizes[32] = Signed(continuation_);
        nfs::containers::PartitionSort::SortAllRelocations(begin, end);
        if (window.count == 32) continuation_ = Bits(window.sizes[32]);
        TSMemoryPool* const pool = Pool();
        auto* hole = FreeRun(pool, 1u, nullptr);
        int placed = 0;
        bool seen = false;
        int index = 0;
        if (window.count > 0) {
            int remaining = window.count;
            int slot = window.count;
            while (hole != nullptr) {
                const bool taken = window.count > 0 && ReadWindowSlot(window, slot) == index;
                if (hole != window.left && hole != window.right && !taken &&
                    Signed(Run(hole).byteCount) >= ReadWindowSlot(window, slot)) {
                    ++placed;
                    WriteWindowSlot(window, slot, index);
                    --slot;
                    --remaining;
                    if (!seen) { firstFree = Run(hole).address; seen = true; }
                    hole = FreeRun(pool, 1u, nullptr);
                }
                ++index;
                hole = FreeRun(pool, 1u, hole);
                if (remaining <= 0) break;
            }
            if (placed < window.count) return false;
            window.usedBytes = window.keptBytes;
        }
        return true;
    }
    Selection SelectWindow() {
        bool settled = false;
        bool firstPass = true;
        bool have = false;
        unsigned bestGap = 0u;
        unsigned firstFree = 0u;
        unsigned destination = 0u;
        unsigned limitBytes = 0x3e8000u;
        PoolRun* left = nullptr;
        PoolRun* chosen = nullptr;
        for (;;) {
            TSMemoryPool* const pool = Pool();
            left = firstPass ? static_cast<PoolRun*>(FindStreamingPoolEnd(pool, 1u))
                             : FreeRun(pool, 1u, left);
            firstPass = false;
            if (left == nullptr) break;
            asm volatile("" : "+r"(left) : : "memory");
            auto* right = FreeRun(pool, 1u, left);
            if (right == nullptr) break;
            asm volatile("" : "+r"(right) : : "memory");
            Window window = MeasureWindow(pool, left, right);
            if (!settled) {
                if (Signed(window.freeBytes - window.usedBytes) <= Signed(bestGap)) continue;
            } else if (Signed(window.freeBytes + window.usedBytes) < pendingBytes_ ||
                       Signed(window.usedBytes) >= Signed(limitBytes)) continue;
            if (!CanPlaceWindow(window, firstFree)) continue;
            chosen = window.biggest;
            asm volatile("" : "+r"(chosen) : : "memory");
            bestGap = window.freeBytes - window.usedBytes;
            destination = firstFree;
            have = true;
            if (Signed(window.freeBytes + window.usedBytes) < pendingBytes_) continue;
            settled = true;
            limitBytes = window.usedBytes;
        }
        if (have && HasSection(Run(chosen).address)) {
            Move(cursor_).byteCount = Run(chosen).byteCount;
            Move(cursor_).source = Run(chosen).address;
            Move(cursor_).destination = destination;
        }
        return Selection::Candidate;
    }
    bool Apply() {
        const unsigned source = Move(cursor_).source;
        if (source == 0u) return false;
        Move(cursor_).applied = 0u;
        ReleaseStreamingMemoryBlock(Pool(), reinterpret_cast<void*>(source));
        const unsigned destination = Move(cursor_).destination;
        const unsigned bytes = Move(cursor_).byteCount;
        const auto* name = TrackStreamingParameters::Current().moveAllocationName;
        ReserveStreamingMemory(Pool(), bytes, name, 0, 0, destination);
        totalBytes_ += Move(cursor_).byteCount;
        ++count_;
        cursor_ = reinterpret_cast<TrackPoolMove*>(reinterpret_cast<unsigned>(cursor_) + 16u);
        return Signed(totalBytes_) <= incoming_.budget;
    }
    const char* FindOwner(unsigned source, int liveCount) {
        for (int i = 0; i < liveCount; ++i) {
            auto* section = static_cast<SectionAllocation*>(Owner().field_2c4[i]);
            if (static_cast<volatile SectionAllocation*>(section)->address == source)
                return reinterpret_cast<const char*>(section);
        }
        const int count = Owner().field_4;
        auto* section = reinterpret_cast<SectionAllocation*>(Owner().field_0);
        for (int i = 0; i < count; ++i) {
            if (static_cast<volatile SectionAllocation*>(section)->address == source)
                return reinterpret_cast<const char*>(section);
            section = reinterpret_cast<SectionAllocation*>(reinterpret_cast<unsigned>(section) + 0x5cu);
        }
        return TrackStreamingParameters::Current().undoAllocationName;
    }
    void Undo() {
        if (Signed(count_ - 1u) < 0) return;
        auto* record = reinterpret_cast<TrackPoolMove*>(
            reinterpret_cast<unsigned>(incoming_.moves) + ((count_ - 1u) << 4u));
        unsigned remaining = count_;
        do {
            asm volatile("" : "+r"(record) : : "memory");
            const unsigned destination = Move(record).destination;
            ReleaseStreamingMemoryBlock(Pool(), reinterpret_cast<void*>(destination));
            const int liveCount = Owner().field_2c0;
            const unsigned source = Move(record).source;
            const char* const name = FindOwner(source, liveCount);
            const unsigned bytes = Move(record).byteCount;
            ReserveStreamingMemory(Pool(), bytes, name, 0, 0, source);
            record = reinterpret_cast<TrackPoolMove*>(reinterpret_cast<unsigned>(record) - 16u);
        } while (--remaining != 0u);
    }
    TrackStreamer& owner_;
    volatile TrackPoolRelocationArguments& incoming_;
    volatile unsigned& continuation_;
    TrackPoolMove* cursor_ = nullptr;
    unsigned count_ = 0u;
    unsigned totalBytes_ = 0u;
    int pendingBytes_ = -1;
    bool failed_ = false;
};
int __attribute__((noipa)) BuildIncoming(TrackStreamer* owner,
        volatile TrackPoolRelocationArguments* incoming, volatile unsigned* continuation) {
    return TrackPoolRelocationPlan(*owner, *incoming, *continuation).Build();
}
} // namespace

// Original cells remain borrowed across callbacks; no eager six-argument copy.
int __attribute__((naked)) NFS_THISCALL PlanTrackPoolRelocation(
        TrackStreamer*, TrackPoolMove*, int, int, int, int*, int) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %%ebp,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register %%ebp\n\t"
        "leal 4(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "call %P[invoke]\n\tleave\n\t.cfi_def_cfa %%esp,4\n\t"
        ".cfi_restore %%ebp\n\tret $24\n\t"
        : : [invoke] "i" (&BuildIncoming) : "memory");
}
} // namespace nfs::world

NFS_BIND_CODE(0x0072f400, nfs::world::PlanTrackPoolRelocation);
NFS_DIAGNOSTIC_CODE(0x0072f400, nfs::world::PlanTrackPoolRelocation);
