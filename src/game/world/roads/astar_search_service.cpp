#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/clock.h"
#include "game/world/roads/road_profile_storage.h"
#include "game/world/roads/road_network_publication.h"
#include "game/input/replay/session.h"
#include "game/memory/legacy/memory.h"
#include "game/containers/ordered_tree_sentinels.h"
#include "game/world/roads/astarsearch.h"
#include "game/world/roads/path_finder_publication.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/pools/objpool.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::memory { int bCountFreeSlots(const void*); }
namespace nfs::frontend { long double SecondsSinceReading(unsigned); }
namespace nfs::world {
bool NFS_THISCALL RecordIsVisible_773b60(void*, const void*, unsigned char, unsigned);
void NFS_THISCALL Reverse_77bac0(void*);

namespace {
template<class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

struct RoadPrefix {
    float point[3];
    short index;
    unsigned char unk_e[2];
    unsigned char count;
    unsigned char unk_11;
};
struct LinkRecord {
    unsigned short ends[2];
    unsigned short length;
    unsigned char unk_6[4];
    unsigned char flags;
    unsigned char unk_b[11];
};
struct DuplicateNode {
    DuplicateNode* first;
    DuplicateNode* parent;
    DuplicateNode* last;
    unsigned char unk_c[3];
    unsigned char sentinel;
};
struct DuplicateSet {
    unsigned unk_0;
    DuplicateNode* head;
    unsigned count;
};
static_assert(offsetof(RoadPrefix, index) == 0xc);
static_assert(offsetof(RoadPrefix, count) == 0x10);
static_assert(sizeof(RoadPrefix) == 0x14); // Links begin at byte 0x12, not sizeof.
static_assert(sizeof(LinkRecord) == 0x16);
static_assert(offsetof(LinkRecord, flags) == 0xa);
static_assert(sizeof(DuplicateNode) == 0x10);
static_assert(offsetof(DuplicateNode, sentinel) == 0xf);
static_assert(sizeof(DuplicateSet) == 0xc);
static_assert(offsetof(DuplicateSet, head) == 4);
static_assert(offsetof(DuplicateSet, count) == 8);

using ReadLog = unsigned(int, int);
using WriteLog = void(unsigned, int, int);
using Slot = SearchNode* NFS_THISCALL(void*, int);
using SetInsert = void* NFS_THISCALL(void*, void*, const void*);

unsigned char* NodeTable() { return reinterpret_cast<unsigned char*>(::nfs::world::VolatileRoadNetwork().nodes); }
LinkRecord* LinkTable() { return reinterpret_cast<LinkRecord*>(::nfs::world::VolatileRoadNetwork().segments); }
RoadPrefix* RoadAt(unsigned char* table, int index) {
    return reinterpret_cast<RoadPrefix*>(table + index * 32);
}
SearchNodeLink* OpenHead(AStarSearch* owner) {
    return reinterpret_cast<SearchNodeLink*>(reinterpret_cast<unsigned char*>(owner) + 0x44);
}
SearchNodeLink* ClosedHead(AStarSearch* owner) {
    return reinterpret_cast<SearchNodeLink*>(reinterpret_cast<unsigned char*>(owner) + 0x4c);
}
void Unlink(SearchNode* node) {
    SearchNodeLink* const next = node->links.next;
    SearchNodeLink* const previous = node->links.previous;
    previous->next = next;
    next->previous = previous;
}

bool BudgetExceeded(unsigned start, volatile unsigned& budget) {
    unsigned status;
    unsigned char greater;
    // The elapsed result stays in ST(0) until FCOMP of the actual S+4 cell.
    asm volatile("pushl %%edi\n\tcall %P[elapsed]\n\tfcomps (%%esi)\n\t"
                 "addl $4, %%esp\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\tsete %[greater]"
                 : "=a"(status), [greater] "=qm"(greater)
                 : "S"(&budget), "D"(start),
                   [elapsed] "i"(&frontend::SecondsSinceReading)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return greater != 0;
}
bool Visible(AStarSearch* owner, RoadPrefix* road, LinkRecord* record, int mode) {
    unsigned answer;
    // Native SETAL preserves the road pointer's upper 24 bits in this word.
    asm volatile("pushl %[mode]\n\tmovl %%edi, %%eax\n\tmovswl 12(%%eax), %%ecx\n\t"
                 "movzwl (%%ebx), %%edx\n\tcmpl %%edx, %%ecx\n\tsete %%al\n\t"
                 "pushl %%eax\n\tpushl %%ebx\n\tmovl %%esi, %%ecx\n\tcall %P[visible]"
                 : "=a"(answer)
                 : "S"(owner), "D"(road), "b"(record), [mode] "m"(mode),
                   [visible] "i"(&RecordIsVisible_773b60)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return static_cast<unsigned char>(answer) != 0;
}
RoadPrefix* LinkCost(RoadPrefix* road, LinkRecord* ends, int length, int carried,
                     volatile float& cost) {
    RoadPrefix* far;
    // Keep endpoint/global reads interleaved with the two native FILDs.
    asm volatile("movzwl (%%ebx), %%eax\n\tfildl %[length]\n\t"
                 "movzwl 2(%%ebx), %%ecx\n\tmovl " NFS_ASM_AT(nfs_world_road_network_publication, +0x08, 0x009b38bc) ", %%edx\n\t"
                 "shll $5, %%ecx\n\tfmuls " NFS_ASM_AT(roadSegmentLengthScale, +0x0, 0x009b3a14) "\n\t"
                 "addl %%edx, %%ecx\n\tfildl %[carried]\n\tshll $5, %%eax\n\t"
                 "fmuls " NFS_ASM_AT(sharedWritableQuarter, +0x0, 0x00905ce4) "\n\taddl %%edx, %%eax\n\t"
                 "cmpl %%eax, %%esi\n\tfaddp %%st, %%st(1)\n\tfstps (%%edi)\n\t"
                 "cmovel %%ecx, %%eax"
                 : "=a"(far)
                 : "S"(road), "b"(ends), "D"(&cost),
                   [length] "m"(length), [carried] "m"(carried)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)");
    return far;
}
bool NoDearer(int carried, const volatile float& cost) {
    unsigned status;
    unsigned char keep;
    // JNP after TEST41 keeps ordered less/equal, but not unordered.
    asm volatile("fildl %[carried]\n\tfmuls " NFS_ASM_AT(sharedWritableQuarter, +0x0, 0x00905ce4) "\n\t"
                 "fcomps %[cost]\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\tsetnp %[keep]"
                 : "=a"(status), [keep] "=qm"(keep)
                 : [carried] "m"(carried), [cost] "m"(cost)
                 : "cc", "memory", "st");
    return keep != 0;
}
void* MeasureAndAllocate(AStarSearch* owner, RoadPrefix* far, volatile float& reach) {
    void* allocation;
    // Both distance words are still pending when the pool word is pushed.
    asm volatile("leal 0x38(%%esi), %%eax\n\tpushl %%eax\n\tpushl %%ebx\n\t"
                 "call " NFS_ASM_CODE(4260000) "\n\tfstps (%%edi)\n\t"
                 "pushl %[nodePool]\n\t"
                 "call %P[allocate]\n\taddl $12, %%esp"
                 : "=a"(allocation)
                 : "S"(owner), "b"(far), "D"(&reach),
                   [nodePool] "m"(kPathFinderNodePool.VolatileRef()),
                   [allocate] "i"(&memory::ObjPool::TakeFreeFrom)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return allocation;
}
void InsertOpen(AStarSearch* owner, void* answer, volatile int& stage) {
    // Transfer the raw allocation only after answer/comparator are pending.
    asm volatile("pushl %%ebx\n\tpushl $" NFS_ASM_CODE(7753600) "\n\t"
                 "leal 0x44(%%esi), %%ecx\n\tmovl $-1, (%%edi)\n\t"
                 "call " NFS_ASM_CODE(7807824)
                 : : "S"(owner), "b"(answer), "D"(&stage)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
DuplicateNode* MakeDuplicateHead(DuplicateSet* set) {
    DuplicateNode* head;
    asm volatile("movl %%esi, %%ecx\n\tcall %P[make]"
                 : "=a"(head) : "S"(set), [make] "i"(&::nfs::containers::AllocateSentinel_771f50)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return head;
}
void EraseDuplicateSet(DuplicateSet* set, void* result, volatile int& stage) {
    // Native relinquishes its set credit with all three erase words pending.
    asm volatile("movl 4(%%esi), %%eax\n\tmovl (%%eax), %%edx\n\t"
                 "pushl %%eax\n\tpushl %%edx\n\tpushl %%ebx\n\t"
                 "movl %%esi, %%ecx\n\tmovl $-1, (%%edi)\n\t"
                 "call " NFS_ASM_CODE(7868960)
                 : : "S"(set), "b"(result), "D"(&stage)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
bool FacingAway(AStarSearch* owner, void* nav) {
    unsigned status;
    unsigned char away;
    asm volatile("flds 0x38(%%esi)\n\tfsubs 0x98(%%edi)\n\t"
                 "flds 0x3c(%%esi)\n\tfsubs 0x9c(%%edi)\n\t"
                 "flds 0x40(%%esi)\n\tfsubs 0xa0(%%edi)\n\t"
                 "fmuls 0xc4(%%edi)\n\tfxch %%st(1)\n\tfmuls 0xc0(%%edi)\n\t"
                 "faddp %%st, %%st(1)\n\tfxch %%st(1)\n\tfmuls 0xbc(%%edi)\n\t"
                 "faddp %%st, %%st(1)\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
                 "fnstsw %%ax\n\ttestb $5, %%ah\n\tsetnp %[away]"
                 : "=a"(status), [away] "=qm"(away)
                 : "S"(owner), "D"(nav)
                 : "cc", "memory", "st", "st(1)", "st(2)");
    return away != 0;
}
void Abandon(AStarSearch* owner) {
    volatile unsigned discarded[4];
    // The discarded negations still have native x87 effects and store order.
    asm volatile("flds 0x38(%%esi)\n\tmovl 0x40(%%esi), %%edx\n\t"
                 "movl 0x2c(%%esi), %%eax\n\tfchs\n\tfstps (%%edi)\n\t"
                 "movl %%edx, 4(%%edi)\n\tflds 0x98(%%eax)\n\t"
                 "movl 0xa0(%%eax), %%ecx\n\tfchs\n\tmovl %%ecx, 8(%%edi)\n\t"
                 "fstps 12(%%edi)\n\tmovl $2, 0x78(%%eax)\n\t"
                 "movl 0x2c(%%esi), %%edx\n\txorl %%eax, %%eax\n\t"
                 "movl %%eax, 0x2e0(%%edx)\n\tmovl $3, 0xc(%%esi)\n\t"
                 "movl %%eax, 0x10(%%esi)"
                 : : "S"(owner), "D"(discarded)
                 : "eax", "ecx", "edx", "cc", "memory", "st");
}
void StoreElapsed(unsigned start, volatile unsigned& budget) {
    asm volatile("pushl %%edi\n\tcall %P[elapsed]\n\tfstps (%%esi)\n\taddl $4, %%esp"
                 : : "S"(&budget), "D"(start), [elapsed] "i"(&frontend::SecondsSinceReading)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

// Route publication retains at most 0x1fe links. Only duplicate membership is
// consumed here, so this query-private table needs neither ordering nor nodes.
__attribute__((noinline)) bool HasDuplicateRouteLinks(AStarSearch* owner, int count) {
    unsigned short keys[1024];
    unsigned occupied[32]{};
    bool duplicate = false;
    auto* const search = static_cast<volatile AStarSearch*>(owner);
    for (int index = 0; index < count; ++index) {
        // Retain every original late route-pointer/word read, even after a hit.
        unsigned short* const route = At<unsigned short*>(search->field_2c, 0x2e4);
        const unsigned short key = *static_cast<volatile unsigned short*>(route + index);
        unsigned slot = (static_cast<unsigned>(key) * 0x9e3779b9u) >> 22;
        for (;;) {
            const unsigned mask = 1u << (slot & 31u);
            unsigned& word = occupied[slot >> 5];
            if ((word & mask) == 0) {
                keys[slot] = key;
                word |= mask;
                break;
            }
            if (keys[slot] == key) {
                duplicate = true;
                break;
            }
            slot = (slot + 1u) & 1023u;
        }
    }
    return duplicate;
}
} // namespace

SearchNode* AStarSearch::SetupNodeWords(SearchNode* allocation, SearchNode* parent, const void* road,
                                 int link, const volatile void* cost,
                                 const volatile void* reach) {
    struct Arguments {
        SearchNode* parent;
        const void* road;
        int link;
        const volatile void* cost;
        const volatile void* reach;
    };
    static_assert(offsetof(Arguments, parent) == 0);
    static_assert(offsetof(Arguments, road) == 4);
    static_assert(offsetof(Arguments, link) == 8);
    static_assert(offsetof(Arguments, cost) == 12);
    static_assert(offsetof(Arguments, reach) == 16);
    const Arguments arguments{parent, road, link, cost, reach};
    SearchNode* answer;
    // Setup owns the first FLD, after its parent callback. RET20 consumes
    // these raw reach/cost/link/road/parent words and answers in EAX.
    asm volatile("movl 16(%%esi), %%eax\n\tpushl (%%eax)\n\t"
                 "movl 12(%%esi), %%eax\n\tpushl (%%eax)\n\t"
                 "pushl 8(%%esi)\n\tpushl 4(%%esi)\n\tpushl (%%esi)\n\t"
                 "movl %%ebx, %%ecx\n\tcall %P[setup]"
                 : "=a"(answer)
                 : "S"(&arguments), "b"(allocation), [setup] "i"(&SearchNode::Setup)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return answer;
}

struct AStarSearch::Working {
    AStarSearch* owner;
    volatile unsigned* budget;
    unsigned start;
    int mode;
    unsigned char dragged;
    unsigned limit;
    unsigned steps;
    volatile int stage;
    void* volatile allocation;
    DuplicateSet duplicates;
};

void AStarSearch::BeginService(Working& work) {
    auto* const search = static_cast<volatile AStarSearch*>(work.owner);
    search->field_14 = search->field_14 + 1u;
    work.start = ::nfs::time::ReadTicker();
    work.mode = At<int>(search->field_2c, 0x7c);
    work.dragged = work.mode == 6;
    work.limit = 0x7fffffffu;
    if (::nfs::replay::PlaybackStateWord() != 0) work.limit = CodeAt<ReadLog>(0x00660100u)(0x20, 0xd);
    work.steps = 0;
}

void AStarSearch::RelaxLink(Working& work, void* current, void* road_entry, int link) {
    auto* const node = static_cast<SearchNode*>(current);
    auto* const road = static_cast<RoadPrefix*>(road_entry);
    const int here = node->incoming_link;
    if (link == here) return;
    LinkRecord* const records = LinkTable();
    LinkRecord* const record = records + link;
    if ((At<unsigned char>(records + here, 0xa) & 1) != 0 &&
        (At<unsigned char>(record, 0xa) & 1) != 0 && work.mode != 0) return;
    if (!Visible(work.owner, road, record, work.mode)) return;

    const int length = At<unsigned short>(record, 4);
    const int carried = node->travelled_cost;
    LinkRecord* const ends = LinkTable() + link;
    volatile float cost;
    RoadPrefix* const far = LinkCost(road, ends, length, carried, cost);
    SearchNode* const opened = FindOpenNode(work.owner, far, link);
    if (opened != nullptr && NoDearer(opened->travelled_cost, cost)) return;
    SearchNode* const closed = FindClosedNode(work.owner, far, link);
    if (closed != nullptr && NoDearer(closed->travelled_cost, cost)) return;
    if (opened != nullptr) {
        Unlink(opened);
        memory::ObjPool::ReleaseObjectTo(kPathFinderNodePool.VolatileRef(), opened);
    }
    if (closed != nullptr) {
        Unlink(closed);
        memory::ObjPool::ReleaseObjectTo(kPathFinderNodePool.VolatileRef(), closed);
    }
    volatile float reach;
    void* const allocation = MeasureAndAllocate(work.owner, far, reach);
    work.allocation = allocation;
    work.stage = 0;
    SearchNode* answer = nullptr;
    if (allocation != nullptr) {
        answer = SetupNodeWords(static_cast<SearchNode*>(allocation), node, far, link, &cost, &reach);
    }
    InsertOpen(work.owner, answer, work.stage);
}

void AStarSearch::ExpandOpenNodes(Working& work) {
    auto* const search = static_cast<volatile AStarSearch*>(work.owner);
    if (search->field_c == 0) {
        for (;;) {
            if (search->field_44 == reinterpret_cast<unsigned char*>(OpenHead(work.owner))) break;
            if (::nfs::replay::PlaybackStateWord() != 0) {
                if (work.steps == work.limit) break;
            } else if (BudgetExceeded(work.start, *work.budget)) break;
            search->field_18 = search->field_18 + 1u;
            ++work.steps;
            auto* const node = reinterpret_cast<SearchNode*>(search->field_48);
            Unlink(node);
            unsigned char* const nodes = NodeTable();
            if (search->field_34 == node->incoming_link) {
                RoadPrefix* const aim = reinterpret_cast<RoadPrefix*>(search->field_30);
                if (aim == nullptr || aim == RoadAt(nodes, node->road_index)) {
                    search->field_c = 1;
                    search->result_node = node;
                    break;
                }
            }
            RoadPrefix* const road = RoadAt(nodes, node->road_index);
            void* const pool = kPathFinderNodePool.VolatileRef();
            const int links = At<unsigned char>(road, 0x10);
            if (memory::bCountFreeSlots(pool) < links - 1) {
                search->field_c = work.dragged ? 3u : 2u;
                search->result_node = work.dragged ? nullptr : node;
                break;
            }
            auto* entry = reinterpret_cast<unsigned short*>(reinterpret_cast<unsigned char*>(road) + 0x12);
            for (int left = links; left > 0; --left, ++entry) {
                RelaxLink(work, node, road, *static_cast<volatile unsigned short*>(entry));
            }
            SearchNodeLink* const head = ClosedHead(work.owner);
            SearchNodeLink* const first = head->next;
            head->next = &node->links;
            first->previous = &node->links;
            node->links.previous = head;
            node->links.next = first;
            if (search->field_c != 0) break;
        }
    }
    if (search->field_c == 0 &&
        search->field_44 == reinterpret_cast<unsigned char*>(OpenHead(work.owner))) {
        search->field_c = 3;
        search->result_node = nullptr;
    }
}

void AStarSearch::CheckDuplicateLinks(Working& work, int count) {
    if (static_cast<unsigned>(count) <= 0x1feu) {
        if (HasDuplicateRouteLinks(work.owner, count)) {
            *reinterpret_cast<volatile unsigned char*>(work.budget) = 1;
        }
        return;
    }
    auto* const search = static_cast<volatile AStarSearch*>(work.owner);
    DuplicateSet* const set = &work.duplicates;
    At<DuplicateNode*>(set, 4) = MakeDuplicateHead(set);
    At<unsigned char>(At<DuplicateNode*>(set, 4), 0xf) = 1;
    At<DuplicateNode*>(At<DuplicateNode*>(set, 4), 4) = At<DuplicateNode*>(set, 4);
    At<DuplicateNode*>(At<DuplicateNode*>(set, 4), 0) = At<DuplicateNode*>(set, 4);
    At<DuplicateNode*>(At<DuplicateNode*>(set, 4), 8) = At<DuplicateNode*>(set, 4);
    At<unsigned>(set, 8) = 0;
    work.stage = 1;
    for (int i = 0; i < count; ++i) {
        unsigned short* const route = At<unsigned short*>(search->field_2c, 0x2e4);
        unsigned key = *static_cast<volatile unsigned short*>(route + i);
        unsigned inserted[2];
        CodeAt<SetInsert>(0x007801b0u)(set, inserted, &key);
    }
    if (At<unsigned>(set, 8) < static_cast<unsigned>(count)) {
        *reinterpret_cast<volatile unsigned char*>(work.budget) = 1;
    }
    unsigned erased;
    EraseDuplicateSet(set, &erased, work.stage);
    DuplicateNode* const head = At<DuplicateNode*>(set, 4);
    if (head != nullptr) {
        ::nfs::memory::FastMemFree(::nfs::memory::kFastMem, head, 0x10, nullptr);
    }
}

void AStarSearch::PublishRoute(Working& work) {
    auto* const search = static_cast<volatile AStarSearch*>(work.owner);
    if (static_cast<int>(search->field_c) <= 0) return;
    int depth = 0;
    for (auto* step = static_cast<SearchNode*>(search->result_node); step != nullptr;) {
        const short parent = step->parent_slot;
        ++depth;
        if (parent < 0) break;
        step = CodeAt<Slot>(0x0045f210u)(kPathFinderNodePool.VolatileRef(), parent);
    }
    auto* tail = static_cast<SearchNode*>(search->result_node);
    while (tail != nullptr && depth > 0x1fe) {
        const short parent = tail->parent_slot;
        --depth;
        if (parent < 0) { tail = nullptr; break; }
        tail = CodeAt<Slot>(0x0045f210u)(kPathFinderNodePool.VolatileRef(), parent);
    }
    auto& abandon = *reinterpret_cast<volatile unsigned char*>(work.budget);
    abandon = work.dragged;
    if (depth > 0) {
        At<int>(search->field_2c, 0x78) = 3;
        void* const nav = search->field_2c;
        const int standing_link = At<short>(nav, 0x8e);
        abandon = 0;
        if (standing_link == search->field_34 && FacingAway(work.owner, nav)) {
            abandon = work.dragged;
            Reverse_77bac0(nav);
        }
    }
    At<int>(search->field_2c, 0x2e0) = depth;
    unsigned short* const route = At<unsigned short*>(search->field_2c, 0x2e4);
    while (tail != nullptr && depth > 0) {
        const int link = tail->incoming_link;
        --depth;
        *static_cast<volatile unsigned short*>(route + depth) = static_cast<unsigned short>(link);
        void* const nav = search->field_2c;
        if (link == At<short>(nav, 0x8e)) {
            LinkRecord* const record = LinkTable() + link;
            const int direction = At<signed char>(nav, 0x8c);
            const unsigned index = At<unsigned short>(record, direction * 2u);
            RoadPrefix* const standing = RoadAt(NodeTable(), index);
            RoadPrefix* const reached = RoadAt(NodeTable(), At<short>(tail, 0xc));
            if (reached != standing) {
                abandon = work.dragged;
                Reverse_77bac0(nav);
            }
        }
        const short parent = tail->parent_slot;
        if (parent < 0) break;
        tail = CodeAt<Slot>(0x0045f210u)(kPathFinderNodePool.VolatileRef(), parent);
    }
    void* const nav = search->field_2c;
    const int mode = At<int>(nav, 0x7c);
    const int count = At<int>(nav, 0x2e0);
    if (mode == 3 && search->field_c != 1) At<int>(nav, 0x2e0) = 0;
    if (work.dragged != 0) CheckDuplicateLinks(work, count);
    if (abandon != 0) Abandon(work.owner);
    if (Global<unsigned char>(NFS_AT(bss_009B38E8)) != 0) {
        // Native discards this extra elapsed result without rounding it.
        asm volatile("pushl %%esi\n\tcall %P[elapsed]\n\tfstp %%st(0)\n\taddl $4, %%esp"
                     : : "S"(work.start), [elapsed] "i"(&frontend::SecondsSinceReading)
                     : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                       "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    }
}

void AStarSearch::FinishTiming(Working& work) {
    StoreElapsed(work.start, *work.budget);
    if (::nfs::replay::CaptureStateWord() != 0) CodeAt<WriteLog>(0x00660200u)(work.steps, 0x20, 0xd);
    if (::nfs::replay::CaptureStateWord() != 0) {
        CodeAt<WriteLog>(0x00660200u)(*work.budget, 0x20, 0xd);
    } else if (::nfs::replay::PlaybackStateWord() != 0) {
        *work.budget = CodeAt<ReadLog>(0x00660100u)(0x20, 0xd);
    }
    asm volatile("flds (%%esi)\n\tfadds 0x1c(%%edi)\n\tfstps 0x1c(%%edi)"
                 : : "S"(work.budget), "D"(work.owner) : "memory", "st");
}
void AStarSearch::ReleaseServiceCredit(void* payload) {
    auto& work = *static_cast<Working*>(payload);
    const int stage = work.stage;
    if (stage == 0) {
        work.stage = -1;
        void* const block = work.allocation;
        auto* const pool = kPathFinderNodePool.VolatileRef();
        pool->ReleaseObject(block);
    } else if (stage == 1) {
        work.stage = -1;
        CodeAt<void NFS_THISCALL(void*)>(0x007859c0u)(&work.duplicates);
    }
}
void AStarSearch::RunService(void* payload) {
    auto& work = *static_cast<Working*>(payload);
    BeginService(work);
    ExpandOpenNodes(work);
    PublishRoute(work);
    FinishTiming(work);
}
float AStarSearch::ServiceArgument(volatile unsigned& budget) {
    Working work;
    work.owner = this;
    work.budget = &budget;
    work.stage = -1;
    platform::RunWithRuntimeCleanup(RunService, ReleaseServiceCredit, &work);
    float answer;
    asm volatile("flds %[budget]" : "=t"(answer) : [budget] "m"(budget) : "memory");
    return answer;
}
namespace {
__attribute__((noipa)) float RunServiceArgument(AStarSearch* owner, volatile unsigned* budget) {
    return owner->ServiceArgument(*budget);
}
}
// Physical thiscall front: the helper borrows the actual incoming S+4 word.
__attribute__((naked)) float NFS_THISCALL AStarSearch::Service(
    [[maybe_unused]] AStarSearch* owner, [[maybe_unused]] float budget) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P[run]\n\tleal 8(%%esp), %%esp\n\tret $4"
                 : : [run] "i"(&RunServiceArgument));
}
} // namespace nfs::world

NFS_BIND_CODE(0x00788040, nfs::world::AStarSearch::Service);
NFS_DIAGNOSTIC_CODE(0x00788040, nfs::world::AStarSearch::Service);
