#include "game/array/road_array_tables.h"
#include "game/race/status/race_publication.h"
#include "core/hook.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/spatial/wgrid_publication.h"
#include "game/world/roads/road_network_header_state.h"
#include "game/world/roads/trackpathmanager.h"
#include "game/memory/legacy/memory.h"
#include "game/world/roads/road_barrier_resolution.h"

#include "game/world/roads/road_segment_geometry.h"
#include "game/world/roads/wroadnav.h"
#include "game/race/parameters/race_parameters.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
namespace {

// Witnessed prefixes; address formation retains the native record strides.
struct BarrierSegmentPrefix {
    RoadSegmentGeometryPrefix geometry;
    unsigned short road;
    unsigned char unk_08[3];
    unsigned char flags;
};
struct ActiveBarrierPrefix {
    RoadBarrier line;
    unsigned char active;
    unsigned char unk_11;
    unsigned char kind;
};
struct CellList {
    unsigned vtable;
    unsigned* begin;
    unsigned capacity;
    unsigned count;
};
struct CandidateNode {
    CandidateNode* volatile left;
    CandidateNode* volatile parent;
    CandidateNode* volatile right;
    volatile short key;
    unsigned char unk_0e;
    volatile unsigned char sentinel;
};
struct CandidateSet {
    unsigned unk_00;
    CandidateNode* volatile head;
    volatile unsigned count;
};
struct GridBucketPrefix {
    unsigned char unk_00[0xb];
    unsigned char keyCount;
    unsigned char unk_0c[6];
    unsigned short keyOffset;
};
struct GridPrefix {
    unsigned char unk_00[0x20];
    GridBucketPrefix** buckets;
};
static_assert(sizeof(void*) == 4 && sizeof(unsigned) == 4);
static_assert(offsetof(BarrierSegmentPrefix, road) == 6);
static_assert(offsetof(BarrierSegmentPrefix, flags) == 0xb);
static_assert(sizeof(BarrierSegmentPrefix) == 0xc);
static_assert(offsetof(ActiveBarrierPrefix, active) == 0x10);
static_assert(offsetof(ActiveBarrierPrefix, kind) == 0x12);
static_assert(offsetof(CellList, begin) == 4);
static_assert(offsetof(CellList, capacity) == 8);
static_assert(offsetof(CellList, count) == 0xc && sizeof(CellList) == 0x10);
static_assert(offsetof(CandidateSet, head) == 4);
static_assert(offsetof(CandidateSet, count) == 8 && sizeof(CandidateSet) == 0xc);
static_assert(offsetof(CandidateNode, parent) == 4);
static_assert(offsetof(CandidateNode, right) == 8);
static_assert(offsetof(CandidateNode, key) == 0xc);
static_assert(offsetof(CandidateNode, sentinel) == 0xf && sizeof(CandidateNode) == 0x10);
static_assert(offsetof(GridBucketPrefix, keyCount) == 0xb);
static_assert(offsetof(GridBucketPrefix, keyOffset) == 0x12);
static_assert(offsetof(GridPrefix, buckets) == 0x20);
static_assert(offsetof(WRoadNav, position) == 0x98);

template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
template<class T> T* Offset(T* base, unsigned bytes) {
    return reinterpret_cast<T*>(reinterpret_cast<unsigned>(base) + bytes);
}
int Increment(int value) {
    return __builtin_bit_cast(int, static_cast<unsigned>(value) + 1u);
}

struct FindPacket {
    WRoadNav* navigator;
    const unsigned* position;
    const unsigned* direction;
    unsigned* along;
};
static_assert(offsetof(FindPacket, navigator) == 0);
static_assert(offsetof(FindPacket, position) == 4);
static_assert(offsetof(FindPacket, direction) == 8);
static_assert(offsetof(FindPacket, along) == 12);

// Keep the five physical words raw: the weight is not a C++ FP argument.
__attribute__((naked, noipa)) int NFS_STDCALL FindStart(
    [[maybe_unused]] const FindPacket* packet) {
    asm volatile(
        "movl 4(%esp),%eax\n\tpushl 12(%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl (%eax),%ecx\n\tleal 0x98(%ecx),%edx\n\t"
        "pushl %edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $0x3f800000\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 4(%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(7887360) "\n\t.cfi_adjust_cfa_offset -20\n\tret $4");
}

// The fixed-point branch publishes direction Z and then position Z while
// the first and second Find words respectively are already pending.
__attribute__((naked, noipa)) int NFS_STDCALL FindFallback(
    [[maybe_unused]] const FindPacket* packet) {
    asm volatile(
        "movl 4(%esp),%eax\n\tmovl 8(%eax),%edx\n\t"
        "movl $0xbf333333,(%edx)\n\tmovl $0,4(%edx)\n\t"
        "movl 4(%eax),%ecx\n\tmovl $0xc51cf000,(%ecx)\n\t"
        "movl $0x4313cccd,4(%ecx)\n\t"
        "pushl 12(%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0x3f333333,8(%edx)\n\tmovl (%eax),%ecx\n\t"
        "leal 0x98(%ecx),%edx\n\tpushl %edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl 4(%eax),%edx\n\tmovl $0x44dee000,8(%edx)\n\t"
        "pushl $0x3f800000\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call " NFS_ASM_CODE(7887360) "\n\t.cfi_adjust_cfa_offset -20\n\tret $4");
}

struct SeatPacket {
    const FindPacket* find;
    unsigned segment;
};
static_assert(offsetof(SeatPacket, find) == 0);
static_assert(offsetof(SeatPacket, segment) == 4);

__attribute__((naked, noipa)) void NFS_STDCALL SeatStart(
    [[maybe_unused]] const SeatPacket* packet) {
    asm volatile(
        "movl 4(%esp),%edx\n\tmovl (%edx),%eax\n\tmovl 12(%eax),%ecx\n\t"
        "movl (%ecx),%ecx\n\tpushl $1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 4(%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 4(%edx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl (%eax),%ecx\n\tcall " NFS_ASM_CODE(7830832) "\n\t"
        ".cfi_adjust_cfa_offset -20\n\tret $4");
}

struct EndpointPacket {
    const ActiveBarrierPrefix* barrier;
    unsigned* ends;
    unsigned rounded[4];
};
static_assert(offsetof(EndpointPacket, barrier) == 0);
static_assert(offsetof(EndpointPacket, ends) == 4);
static_assert(offsetof(EndpointPacket, rounded) == 8);

// 788C76..788D07: FLD/FCHS/FSTP32 also round the unnegated coordinates.
// Publish the eight output words in the original interleaving, not via XOR.
__attribute__((naked, noipa)) void NFS_STDCALL PublishEndpoints(
    [[maybe_unused]] EndpointPacket* packet) {
    asm volatile(
        "pushl %esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %esi,-8\n\t"
        "pushl %edi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset %edi,-12\n\t"
        "movl 12(%esp),%esi\n\tmovl (%esi),%edx\n\tmovl 4(%esi),%edi\n\t"
        "flds (%edx)\n\tflds 4(%edx)\n\tfchs\n\tmovl $0,4(%edi)\n\t"
        "fstps 8(%esi)\n\tmovl 8(%esi),%eax\n\tmovl %eax,(%edi)\n\t"
        "fstps 12(%esi)\n\tmovl 12(%esi),%eax\n\tflds 8(%edx)\n\t"
        "flds 12(%edx)\n\tfchs\n\tmovl %eax,8(%edi)\n\tfstps 16(%esi)\n\t"
        "movl 16(%esi),%eax\n\tmovl $0x3f800000,12(%edi)\n\t"
        "fstps 20(%esi)\n\tmovl 20(%esi),%edx\n\tmovl %eax,16(%edi)\n\t"
        "movl $0,20(%edi)\n\tmovl %edx,24(%edi)\n\tmovl $0x3f800000,28(%edi)\n\t"
        "popl %edi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %edi\n\t"
        "popl %esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore %esi\n\tret $4");
}

struct GatherPacket {
    GridPrefix* grid;
    unsigned* ends;
    CellList* cells;
    volatile int* stage;
};
static_assert(offsetof(GatherPacket, grid) == 0);
static_assert(offsetof(GatherPacket, ends) == 4);
static_assert(offsetof(GatherPacket, cells) == 8);
static_assert(offsetof(GatherPacket, stage) == 12);

// Both borrowed words exist before the cell-list cleanup credit becomes live.
__attribute__((naked, noipa)) void NFS_STDCALL GatherWithCredit(
    [[maybe_unused]] const GatherPacket* packet) {
    asm volatile(
        "movl 4(%esp),%eax\n\tpushl 8(%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 4(%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl (%eax),%ecx\n\tmovl 12(%eax),%edx\n\tmovl $1,(%edx)\n\t"
        "call " NFS_ASM_CODE(7843456) "\n\t.cfi_adjust_cfa_offset -8\n\tret $4");
}

// The existing boundary exposes no formal argument; native still supplies ECX.
__attribute__((naked, noipa)) CandidateNode* NFS_STDCALL AllocateHead(
    [[maybe_unused]] CandidateSet* set) {
    asm volatile("movl 4(%esp),%ecx\n\tcall " NFS_ASM_CODE(4311200) "\n\tret $4");
}

struct ErasePacket {
    CandidateSet* set;
    CandidateNode* head;
    unsigned* result;
    volatile int* stage;
};
static_assert(offsetof(ErasePacket, set) == 0);
static_assert(offsetof(ErasePacket, head) == 4);
static_assert(offsetof(ErasePacket, result) == 8);
static_assert(offsetof(ErasePacket, stage) == 12);

// Normal cleanup differs from state2 unwinding. Downgrade after all three
// outgoing words have been sampled and before Erase consumes them (RET12).
__attribute__((naked, noipa)) void NFS_STDCALL EraseWithCellCredit(
    [[maybe_unused]] const ErasePacket* packet) {
    asm volatile(
        "movl 4(%esp),%edx\n\tmovl 4(%edx),%eax\n\tmovl (%eax),%ecx\n\t"
        "pushl %eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 8(%edx)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl (%edx),%ecx\n\tmovl 12(%edx),%eax\n\tmovl $1,(%eax)\n\t"
        "call " NFS_ASM_CODE(4415824) "\n\t.cfi_adjust_cfa_offset -12\n\tret $4");
}

using DestroyCellsFn = void NFS_THISCALL(CellList* cells);
using DestroyCandidatesFn = void NFS_THISCALL(CandidateSet* set);
using InsertCandidateFn = void* NFS_THISCALL(CandidateSet* set,
                                            unsigned* result, const unsigned* key);

struct ResolutionWork {
    void* network;
    alignas(8) WRoadNav navigator;
    volatile int stage;
    // Retain the established legacy policy. Native has only four shorts;
    // neither version provides a bounds guard for an arbitrarily long list.
    volatile unsigned short startWords[32];
    int startCount;
    CellList cells;
    CandidateSet candidates;
};

BarrierSegmentPrefix* SegmentAt(int index) {
    const unsigned table = ::nfs::world::VolatileRoadNetwork().segments;
    return reinterpret_cast<BarrierSegmentPrefix*>(table + static_cast<unsigned>(index) * 0x16u);
}

void ClearSegmentBarrierBits() {
    unsigned index = 0;
    unsigned offset = 0;
    if (ReadPublishedRoadNetworkCounts().segments != 0) {
        do {
            const unsigned table = ::nfs::world::VolatileRoadNetwork().segments;
            auto& segment = *reinterpret_cast<volatile BarrierSegmentPrefix*>(table + offset);
            segment.flags = static_cast<unsigned char>(segment.flags & 0xcfu);
            const unsigned count = ReadPublishedRoadNetworkCounts().segments;
            ++index;
            offset += 0x16u;
            if (index >= count) break;
        } while (true);
    }
}

bool SeatStartSegment(ResolutionWork& work, const FindPacket& find, int index) {
    auto& nav = static_cast<volatile WRoadNav&>(work.navigator);
    if (index == -1) {
        nav.segmentIndex = 0;
        nav.field_50 = 0;
        return false;
    }
    const SeatPacket seat{&find, static_cast<unsigned>(index)};
    SeatStart(&seat);
    return nav.field_50 != 0;
}

unsigned short SeatedRoadWord(ResolutionWork& work) {
    const int index = static_cast<volatile WRoadNav&>(work.navigator).segmentIndex;
    return static_cast<volatile BarrierSegmentPrefix&>(*SegmentAt(index)).road;
}

void CollectStartSegments(ResolutionWork& work) {
    work.navigator.Initialize();
    // 788A53 samples world after ctor, before navigator field publication.
    void* const world = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    auto& nav = static_cast<volatile WRoadNav&>(work.navigator);
    nav.field_54 = 1;
    nav.navigationMode = 2;
    const auto* list = At<const race::RaceParameters*>(world, 0x1968);
    work.stage = 0;
    unsigned along;
    if (list != nullptr) {
        work.startCount = __builtin_bit_cast(int, list->Count<0xf380286bu>());
        for (int index = 0; index < work.startCount; index = Increment(index)) {
            const auto* entry = static_cast<const unsigned char*>(list->LinkedRoute(index));
            const auto* direction = reinterpret_cast<const unsigned*>(entry + 0x34);
            const auto* position = reinterpret_cast<const unsigned*>(entry + 0x28);
            const FindPacket find{&work.navigator, position, direction, &along};
            const int segment = FindStart(&find);
            if (SeatStartSegment(work, find, segment)) {
                work.startWords[index] = SeatedRoadWord(work);
            }
        }
    } else {
        unsigned position[3];
        unsigned direction[3];
        const FindPacket find{&work.navigator, position, direction, &along};
        const int segment = FindFallback(&find);
        if (SeatStartSegment(work, find, segment)) {
            work.startWords[0] = SeatedRoadWord(work);
            work.startCount = 1;
        }
    }
    work.stage = -1;
    work.navigator.Destroy();
}

void InitializeCandidates(CandidateSet& set) {
    set.head = AllocateHead(&set);
    set.head->sentinel = 1;
    CandidateNode* head = set.head;
    head->parent = head;
    head = set.head;
    head->left = head;
    head = set.head;
    head->right = head;
    set.count = 0;
}

unsigned* CellEnd(unsigned* begin, unsigned count) {
    return Offset(begin, count * 4u);
}

void CollectCandidateSegments(ResolutionWork& work, GridPrefix* grid) {
    auto& cells = static_cast<volatile CellList&>(work.cells);
    unsigned* begin = cells.begin;
    unsigned* const initialEnd = CellEnd(begin, cells.count);
    const bool hasCells = begin != initialEnd;
    // Initial begin/count have been sampled before state2 becomes live.
    work.stage = 2;
    unsigned* cell = begin;
    if (!hasCells) return;
    do {
        const unsigned cellIndex = *static_cast<volatile unsigned*>(cell);
        auto** buckets = static_cast<volatile GridPrefix&>(*grid).buckets;
        GridBucketPrefix* const bucket =
            *reinterpret_cast<GridBucketPrefix* volatile*>(
                reinterpret_cast<unsigned>(buckets) + cellIndex * 4u);
        if (bucket != nullptr) {
            const unsigned keys = static_cast<volatile GridBucketPrefix&>(*bucket).keyCount;
            if (keys != 0) {
                for (unsigned index = 0; index < keys; ++index) {
                    const unsigned relative = static_cast<volatile GridBucketPrefix&>(*bucket).keyOffset;
                    const unsigned key = At<unsigned>(bucket, relative + 0x14u + index * 4u);
                    unsigned inserted[2];
                    CodeAt<InsertCandidateFn>(0x00438750u)(&work.candidates, inserted, &key);
                }
                // Native reloads only after a nonempty bucket's insert loop.
                begin = cells.begin;
            }
        }
        cell = Offset(cell, 4u);
    } while (cell != CellEnd(begin, cells.count));
}

CandidateNode* Successor(CandidateNode* node) {
    if (node->sentinel == 0) {
        CandidateNode* right = node->right;
        if (right->sentinel == 0) {
            CandidateNode* left = right->left;
            while (left->sentinel == 0) {
                right = left;
                left = right->left;
            }
            node = right;
        } else {
            CandidateNode* parent = node->parent;
            while (parent->sentinel == 0) {
                if (node != parent->right) break;
                node = parent;
                parent = parent->parent;
            }
            node = parent;
        }
    }
    return node;
}

CandidateNode* MarkCrossingSegments(ResolutionWork& work, ActiveBarrierPrefix* barrier) {
    CandidateNode* head = work.candidates.head;
    CandidateNode* node = head->left;
    while (node != head) {
        BarrierSegmentPrefix* const segment = SegmentAt(node->key);
        if (RoadSegmentGeometry::CrossesBarrier(work.network, &segment->geometry, &barrier->line) != 0) {
            const unsigned short road = static_cast<volatile BarrierSegmentPrefix&>(*segment).road;
            unsigned char known = 0;
            if (work.startCount > 0 && road != 0xffffu) {
                for (int index = 0; index < work.startCount; index = Increment(index)) {
                    known |= road == work.startWords[index] ? 1u : 0u;
                }
            }
            if (known == 0) {
                const unsigned char kind = static_cast<volatile ActiveBarrierPrefix&>(*barrier).kind;
                auto& flags = static_cast<volatile BarrierSegmentPrefix&>(*segment).flags;
                flags = static_cast<unsigned char>(flags | (kind != 0 ? 0x20u : 0x10u));
            }
        }
        node = Successor(node);
        head = work.candidates.head;
    }
    return head;
}

void ReleaseCandidatesNormally(ResolutionWork& work, CandidateNode* head) {
    unsigned erased;
    const ErasePacket erase{&work.candidates, head, &erased, &work.stage};
    EraseWithCellCredit(&erase);
    head = work.candidates.head;
    if (head != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, head, 0x10u, nullptr);
    }
    work.candidates.head = nullptr;
    work.candidates.count = 0;
    work.stage = -1;
    CodeAt<DestroyCellsFn>(0x0042cbf0u)(&work.cells);
}

void ResolveActiveBarriers(ResolutionWork& work) {
    volatile TrackPathManager& paths = TrackPathManager::Get();
    int left = paths.barrierCount;
    GridPrefix* const grid = reinterpret_cast<GridPrefix*>(::nfs::world::PublishedWGrid().activeGrid);
    if (left <= 0) return;
    unsigned offset = 0;
    do {
        const unsigned table = reinterpret_cast<unsigned>(paths.barrierRecords);
        auto* const barrier = reinterpret_cast<ActiveBarrierPrefix*>(table + offset);
        if (static_cast<volatile ActiveBarrierPrefix&>(*barrier).active != 0) {
            alignas(8) unsigned ends[8];
            EndpointPacket endpoints{barrier, ends, {}};
            PublishEndpoints(&endpoints);
            auto& cells = static_cast<volatile CellList&>(work.cells);
            cells.begin = nullptr;
            cells.capacity = 0;
            cells.count = 0;
            cells.vtable = NFS_AT(roadCellArrayTable);
            const GatherPacket gather{grid, ends, &work.cells, &work.stage};
            GatherWithCredit(&gather);
            InitializeCandidates(work.candidates);
            CollectCandidateSegments(work, grid);
            CandidateNode* const head = MarkCrossingSegments(work, barrier);
            ReleaseCandidatesNormally(work, head);
        }
        offset += 0x18u;
        left = __builtin_bit_cast(int, static_cast<unsigned>(left) - 1u);
    } while (left != 0);
}

void ReleaseOneCredit(void* payload) {
    auto& work = *static_cast<ResolutionWork*>(payload);
    if (work.stage == 2) {
        work.stage = 1;
        CodeAt<DestroyCandidatesFn>(0x0043f0e0u)(&work.candidates);
    } else if (work.stage == 1) {
        work.stage = -1;
        CodeAt<DestroyCellsFn>(0x0042cbf0u)(&work.cells);
    } else if (work.stage == 0) {
        work.stage = -1;
        work.navigator.Destroy();
    }
}

void UnwindResolution(void* payload) {
    auto& work = *static_cast<ResolutionWork*>(payload);
    // The outer runtime frame has already disarmed before invoking cleanup.
    // Protect the remaining cell-list credit if the set destructor throws.
    while (work.stage >= 0) {
        platform::RunWithRuntimeCleanup(&ReleaseOneCredit, &UnwindResolution, payload);
    }
}

void RunResolution(void* payload) {
    auto& work = *static_cast<ResolutionWork*>(payload);
    ClearSegmentBarrierBits();
    void* const initialWorld = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    for (unsigned index = 0; index < 32u; ++index) work.startWords[index] = 0xffffu;
    work.startCount = 0;
    if (initialWorld != nullptr) CollectStartSegments(work);
    ResolveActiveBarriers(work);
}

} // namespace

void NFS_THISCALL RoadBarrierResolution::Resolve(void* network) {
    ResolutionWork work;
    work.network = network;
    work.stage = -1;
    platform::RunWithRuntimeCleanup(&RunResolution, &UnwindResolution, &work);
}

} // namespace nfs::world

NFS_BIND_CODE(0x007889d0, nfs::world::RoadBarrierResolution::Resolve);
NFS_DIAGNOSTIC_CODE(0x007889d0, nfs::world::RoadBarrierResolution::Resolve);
