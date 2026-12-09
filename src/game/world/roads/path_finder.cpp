#include "game/world/roads/path_finder.h"
#include "game/world/roads/path_finder_publication.h"
#include "game/world/roads/astarsearch.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/memory/pools/objpool.h"
#include "platform/runtime_cleanup.h"
#include "game/world/original_data/objects.h"

namespace nfs::memory { int bCountFreeSlots(const void*); }
namespace nfs::world {
int bIsSlotPoolFull(const void*);

namespace {
struct SearchLink {
    SearchLink* next;
    SearchLink* previous;
};

template<class T> volatile T& Cell(const void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
SearchLink* Head(const PathFinder* finder) {
    return reinterpret_cast<SearchLink*>(reinterpret_cast<unsigned>(finder) + 0x4c);
}
void* Payload(SearchLink* link) {
    return link != nullptr
        ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(link) - 4)
        : Opaque<void*>(nullptr);
}
SearchLink* First(SearchLink* head) { return Cell<SearchLink*>(head, 0); }

void DeleteSearch(void* entry) {
    // The vptr is fresh before flag1 becomes a pending stack word.
    asm volatile("movl %%ebx, %%ecx\n\tmovl (%%ecx), %%eax\n\t"
                 "pushl $1\n\tcall *(%%eax)"
                 : : "b"(entry)
                 : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
                   "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
bool HasBudget(const volatile float& spent, const volatile float& allowance) {
    unsigned status;
    unsigned char less;
    asm volatile("flds %[spent]\n\tfcomps %[allowance]\n\tfnstsw %%ax\n\t"
                 "testb $5, %%ah\n\tsetnp %[less]"
                 : "=a"(status), [less] "=qm"(less)
                 : [spent] "m"(spent), [allowance] "m"(allowance)
                 : "cc", "memory", "st");
    return less != 0;
}
int StepSearch(void* entry, volatile float& spent,
               const volatile float& allowance) {
    int status;
    // RET4 consumes the pending rounded allowance. The returned ST value is
    // added wide; native reads status before rounding the accumulated total.
    asm volatile("flds (%%edi)\n\tsubl $4, %%esp\n\tfsubs (%%esi)\n\t"
                 "movl %%ebx, %%ecx\n\tfstps (%%esp)\n\tcall %P[step]\n\t"
                 "fadds (%%esi)\n\tmovl 0xc(%%ebx), %%eax\n\tfstps (%%esi)"
                 : "=a"(status)
                 : "b"(entry), "S"(&spent), "D"(&allowance),
                   [step] "i"(&AStarSearch::Service)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return status;
}
}  // namespace

void PathFinder::Cancel(const void* source) {
    SearchLink* const head = Head(this);
    void* const stop = Payload(head);
    void* entry = Payload(First(head));
    while (entry != stop) {
        // Destruction may change the queue; this walk holds its successor.
        void* const nextEntry = Payload(Cell<SearchLink*>(entry, 4));
        if (Cell<const void*>(entry, 0x2c) == source) {
            SearchLink* const next = Cell<SearchLink*>(entry, 4);
            SearchLink* const previous = Cell<SearchLink*>(entry, 8);
            Cell<SearchLink*>(previous, 0) = next;
            Cell<SearchLink*>(next, 4) = previous;
            if (entry != nullptr) DeleteSearch(entry);
        }
        entry = nextEntry;
    }
}

void* PathFinder::FindPending(const void* source) const {
    SearchLink* const head = Head(this);
    void* const stop = Payload(head);
    void* entry = Payload(First(head));
    while (entry != stop) {
        if (Cell<const void*>(entry, 0x2c) == source) return entry;
        entry = Payload(Cell<SearchLink*>(entry, 4));
    }
    return nullptr;
}

void PathFinder::Service(float allowance) { ServiceArgument(allowance); }
void PathFinder::ServiceArgument(const volatile float& allowance) {
    SearchLink* const head = Head(this);
    volatile float spent = 0.0f;
    if (First(head) == head) return;
    while (HasBudget(spent, allowance)) {
        void* const entry = Payload(First(head));
        if (StepSearch(entry, spent, allowance) > 0) {
            SearchLink* const previous = Cell<SearchLink*>(entry, 8);
            SearchLink* const next = Cell<SearchLink*>(entry, 4);
            Cell<SearchLink*>(previous, 0) = next;
            Cell<SearchLink*>(next, 4) = previous;
            if (entry != nullptr) DeleteSearch(entry);
        }
        // Unlike cancellation, servicing always starts again at the live head.
        if (First(head) == head) break;
    }
}

struct PathFinder::Submission {
    PathFinder* owner;
    volatile unsigned* arguments;
    void* result;
    volatile bool allocationArmed;
};

void PathFinder::ReleaseAllocation(void* payload) {
    auto& submission = *static_cast<Submission*>(payload);
    if (submission.allocationArmed) {
        submission.allocationArmed = false;
        // 8823D0 reloads the actual first incoming cell, including callback
        // changes made after allocation was published there at 78881B.
        void* const block = reinterpret_cast<void*>(submission.arguments[0]);
        auto* const pool = kPathFinderSearchPool.VolatileRef();
        pool->ReleaseObject(block);
    }
}
void PathFinder::ConstructAndLink(void* payload) {
    auto& submission = *static_cast<Submission*>(payload);
    PathFinder* const owner = submission.owner;
    volatile unsigned* const arguments = submission.arguments;
    void* const source = reinterpret_cast<void*>(arguments[0]);
    owner->Cancel(source);
    if (bIsSlotPoolFull(kPathFinderSearchPool.VolatileRef()) != 0) return;
    if (memory::bCountFreeSlots(kPathFinderNodePool.VolatileRef()) <= 1) return;

    void* const made = memory::ObjPool::TakeFreeFrom(kPathFinderSearchPool.VolatileRef());
    // The source stays held separately; native reuses its actual stack cell.
    arguments[0] = reinterpret_cast<unsigned>(made);
    submission.allocationArmed = true;
    void* search = nullptr;
    if (made != nullptr) {
        // The native stack cells are borrowed only after allocation succeeds.
        const auto* const allowed = reinterpret_cast<const unsigned char*>(arguments[3]);
        const auto* const heading = reinterpret_cast<const float*>(arguments[2]);
        const void* const target = reinterpret_cast<const void*>(arguments[1]);
        search = AStarSearch_AStarSearch(made, source, target, heading, allowed);
    }

    SearchLink* const node = search != nullptr
        ? reinterpret_cast<SearchLink*>(reinterpret_cast<unsigned>(search) + 4)
        : Opaque<SearchLink*>(nullptr);
    SearchLink* const head = Head(owner);
    SearchLink* const tail = Cell<SearchLink*>(head, 4);
    Cell<SearchLink*>(tail, 0) = node;
    Cell<SearchLink*>(head, 4) = node;
    Cell<SearchLink*>(node, 4) = tail;
    Cell<SearchLink*>(node, 0) = head;
    submission.result = search;
    // Native state0 remains armed throughout construction and ring publication.
    submission.allocationArmed = false;
}
void* PathFinder::SubmitArguments(volatile unsigned* arguments) {
    Submission submission{this, arguments, nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructAndLink, ReleaseAllocation, &submission);
    return submission.result;
}
void* PathFinder::Submit(void* source, const void* target, const float* heading,
                         const unsigned char* allowed) {
    volatile unsigned arguments[4] = {
        reinterpret_cast<unsigned>(source), reinterpret_cast<unsigned>(target),
        reinterpret_cast<unsigned>(heading), reinterpret_cast<unsigned>(allowed)};
    return SubmitArguments(arguments);
}

struct PathFinderEntry {
    __attribute__((noipa)) static void Service(PathFinder* owner,
                                               const volatile float& allowance) {
        owner->ServiceArgument(allowance);
    }
    __attribute__((noipa)) static void* Submit(PathFinder* owner,
                                               volatile unsigned* arguments) {
        return owner->SubmitArguments(arguments);
    }
};
void* NFS_THISCALL PathFinder_Pending(void* self, const void* source) {
    return static_cast<PathFinder*>(self)->FindPending(source);
}
__attribute__((naked)) void* NFS_THISCALL PathFinder_Submit(
    void*, void*, const void*, const float*, const unsigned char*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P0\n\tleal 8(%%esp), %%esp\n\tret $16"
                 : : "i"(&PathFinderEntry::Submit));
}
}  // namespace nfs::world

namespace nfs::sweep04 {
void NFS_THISCALL RemoveByKey_76d320(void* self, unsigned source) {
    static_cast<world::PathFinder*>(self)->Cancel(reinterpret_cast<const void*>(source));
}
}  // namespace nfs::sweep04
namespace nfs::net {
__attribute__((naked)) void NFS_THISCALL PathFinder_Service(void*, float) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P0\n\tleal 8(%%esp), %%esp\n\tret $4"
                 : : "i"(&world::PathFinderEntry::Service));
}
}  // namespace nfs::net

NFS_BIND_CODE(0x0076d320, nfs::sweep04::RemoveByKey_76d320);
NFS_DIAGNOSTIC_CODE(0x0076d320, nfs::sweep04::RemoveByKey_76d320);
NFS_BIND_CODE(0x0076d380, nfs::world::PathFinder_Pending);
NFS_DIAGNOSTIC_CODE(0x0076d380, nfs::world::PathFinder_Pending);
NFS_BIND_CODE(0x007886f0, nfs::net::PathFinder_Service);
NFS_DIAGNOSTIC_CODE(0x007886f0, nfs::net::PathFinder_Service);
NFS_BIND_CODE(0x007887c0, nfs::world::PathFinder_Submit);
NFS_DIAGNOSTIC_CODE(0x007887c0, nfs::world::PathFinder_Submit);
