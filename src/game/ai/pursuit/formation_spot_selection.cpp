#include "game/containers/word_range.h"
#include "game/ai/pursuit/formation_spot_selection.h"

#include "core/hook.h"
#include "game/math/legacy/rawmath.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::stl { void NFS_THISCALL PushBack_43c6b0(void*, const void*); }

namespace nfs::ai {
namespace {
using formation::ScratchVector;
using Word __attribute__((may_alias)) = unsigned;
volatile Word& PointerCell(unsigned address) {
    return *reinterpret_cast<volatile Word*>(address);
}
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
template<class T> T* Pointer(unsigned address) { return reinterpret_cast<T*>(address); }

// Existing private vector specializations: reserve RET4, insert RET12 and
// fill reads three words; allocator scratch publication is retained.
using ReservePointers = void NFS_THISCALL(ScratchVector*, int);
using InsertPointers = void NFS_THISCALL(ScratchVector*, void*, int, const void*);

struct DistanceFrame {
    unsigned spot[3];
    unsigned point[3];
    unsigned squared;
    volatile unsigned* totalCell;
    const ScratchVector* candidates;
    unsigned stop;
};
static_assert(offsetof(DistanceFrame, totalCell) == 0x1c);
static_assert(offsetof(DistanceFrame, candidates) == 0x20);
static_assert(offsetof(DistanceFrame, stop) == 0x24);

// The root argument rounds once, then its wide answer adds to the actual
// incoming source cell. Reload the live source end after each point.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void SumDistances(const FormationCandidate* spot, const ScratchVector* sources,
                  DistanceFrame& frame) {
    __builtin_memcpy(frame.spot, spot->position, sizeof frame.spot);
    unsigned cursor = sources->first;
    *frame.totalCell = 0;
    if (cursor == sources->last) return;
    do {
        __builtin_memcpy(frame.point, Pointer<const void>(cursor), sizeof frame.point);
        formation::AccumulateSpotDistance(reinterpret_cast<const float*>(frame.spot),
            reinterpret_cast<const float*>(frame.point),
            *reinterpret_cast<volatile float*>(frame.totalCell));
        cursor += 12u;
    } while (cursor != sources->last);
    frame.stop = frame.candidates->last;
}

bool AtMostTotal(const volatile unsigned& total, const volatile unsigned& best) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
        : "=a"(status) : "m"(total), "m"(best) : "st", "memory");
    // Native44071C accepts less/equal/unordered; greater alone is rejected.
    return (status & 0x4100u) != 0u;
}

// Native440776 puts &record on the stack before reading the live sink formal
// and publishing the last two words. Keep that borrowed packet physically live.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AppendRecord(const FormationCandidate* spot, formation::Spot& record,
                  volatile unsigned* sinkCell) {
    volatile unsigned anchor = 0;
    asm volatile("" : : "m"(anchor) : "memory");
    asm volatile(
        "movl (%%esi),%%edx\n\tmovl %%edx,(%%edi)\n\t"
        "movl 4(%%esi),%%edx\n\tmovl 8(%%esi),%%ecx\n\t"
        "movl %%edx,4(%%edi)\n\tmovl %%ecx,8(%%edi)\n\t"
        "movl 12(%%esi),%%edx\n\tmovl 28(%%esi),%%eax\n\t"
        "movl %%edx,12(%%edi)\n\tmovl 16(%%esi),%%ecx\n\t"
        "movl 20(%%esi),%%edx\n\tmovl %%ecx,16(%%edi)\n\t"
        "pushl %%edi\n\tmovl (%%ebx),%%ecx\n\t"
        "movl %%edx,20(%%edi)\n\tmovl %%eax,24(%%edi)\n\tcall %P[append]"
        : : "S"(spot), "D"(&record), "b"(sinkCell),
          [append] "i"(&stl::PushBack_43c6b0)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}

FormationSpotSelection::FormationSpotSelection(AIPursuit& pursuit,
                                               volatile unsigned* arguments)
    : pursuit_(pursuit), arguments_(arguments), armed_(true) {
    // Allocator and the adjacent shared scratch words are not initialized.
    candidates_.Initialize();
}

void FormationSpotSelection::Execute(AIPursuit& pursuit, volatile unsigned* arguments) {
    FormationSpotSelection selection(pursuit, arguments);
    platform::RunWithRuntimeCleanup(Run, Release, &selection);
}

void FormationSpotSelection::Run(void* payload) {
    auto& self = *static_cast<FormationSpotSelection*>(payload);
    self.GatherCandidates();
    // Native4405B9 captures sources only after reserve/fill/insert callbacks.
    self.sources_ = Pointer<const ScratchVector>(self.arguments_[0]);
    self.SelectSpots();
    Release(payload);
}

void FormationSpotSelection::Release(void* payload) {
    auto& self = *static_cast<FormationSpotSelection*>(payload);
    if (!self.armed_) return;
    const unsigned first = self.candidates_.first;
    self.armed_ = false;  // Native credit0 -> -1 precedes allocator callback.
    if (first == 0u) return;
    const unsigned bytes = self.candidates_.capacity - first;
    const unsigned capacity = static_cast<unsigned>(Signed(bytes) >> 2) << 2;
    memory::FastMemFree(memory::kFastMem, Pointer<void>(first), capacity, nullptr);
}

void FormationSpotSelection::GatherCandidates() {
    auto* const definition = static_cast<formation::Definition*>(pursuit_.formationDefinition);
    const unsigned first = definition->first;
    const int count = first == 0u ? 0 : Signed(definition->last - first) >> 5;
    CodeAt<ReservePointers>(0x00438a20u)(&candidates_, count);
    unsigned walk = definition->first;
    if (walk == definition->last) return;
    do {
        const unsigned begin = candidates_.first;
        const unsigned last = candidates_.last;
        cells_.valueOrTotal = walk;
        bool hasRoom = false;
        if (begin != 0u) {
            const unsigned size = static_cast<unsigned>(Signed(last - begin) >> 2);
            const unsigned room = static_cast<unsigned>(Signed(candidates_.capacity - begin) >> 2);
            hasRoom = size < room;
        }
        if (hasRoom) {
            unsigned allocator;
            //440576 clears only the allocator byte; its other three are raw.
            asm volatile("movb $0,%0\n\tmovl %0,%1"
                : "+m"(cells_.allocatorOrPriority), "=r"(allocator) : : "memory");
            containers::FillWords(Pointer<unsigned>(last), 1u,
                const_cast<const unsigned*>(&cells_.valueOrTotal));
            candidates_.last = last + 4u;
        } else {
            CodeAt<InsertPointers>(0x00436c80u)(&candidates_, Pointer<void>(last), 1,
                const_cast<const unsigned*>(&cells_.valueOrTotal));
        }
        walk += sizeof(FormationCandidate);
    } while (walk != definition->last);
}

bool FormationSpotSelection::HasRoom() const {
    const unsigned sourceFirst = sources_->first;
    const unsigned wanted = sourceFirst == 0u ? 0u :
        static_cast<unsigned>(Signed(sources_->last - sourceFirst) / 12);
    const auto* const sink = Pointer<const ScratchVector>(arguments_[1]);
    const unsigned sinkFirst = sink->first;
    const unsigned held = sinkFirst == 0u ? 0u :
        static_cast<unsigned>(Signed(sink->last - sinkFirst) / 28);
    if (wanted <= held) return false;
    // Native reads last again for the independent definition-limit comparison.
    const unsigned current = sinkFirst == 0u ? 0u :
        static_cast<unsigned>(Signed(sink->last - sinkFirst) / 28);
    const auto* const definition = static_cast<formation::Definition*>(pursuit_.formationDefinition);
    return current < definition->selectionLimit;
}

unsigned FormationSpotSelection::ChooseCandidate() {
    unsigned stop = candidates_.last;
    unsigned cursor = candidates_.first;
    unsigned best = stop;
    cells_.allocatorOrPriority = 0u;
    cells_.valueOrTotal = 0u;
    if (cursor == stop) return 0u;
    do {
        const auto* const spot = Pointer<const FormationCandidate>(PointerCell(cursor));
        if (spot != nullptr &&
            (best == stop || spot->priority <= Signed(cells_.allocatorOrPriority))) {
            DistanceFrame frame;
            frame.totalCell = arguments_;
            frame.candidates = &candidates_;
            frame.stop = stop;
            SumDistances(spot, sources_, frame);
            stop = frame.stop;
            if (best == stop || AtMostTotal(arguments_[0], cells_.valueOrTotal)) {
                const unsigned total = arguments_[0];
                const auto* const chosen = Pointer<const FormationCandidate>(PointerCell(cursor));
                cells_.valueOrTotal = total;
                const int priority = chosen->priority;
                best = cursor;
                cells_.allocatorOrPriority = __builtin_bit_cast(unsigned, priority);
            }
        }
        cursor += 4u;
    } while (cursor != stop);
    return best == stop ? 0u : best;
}

void FormationSpotSelection::AppendCandidate(unsigned cursor) {
    const auto* const chosen = Pointer<const FormationCandidate>(PointerCell(cursor));
    formation::Spot record;
    AppendRecord(chosen, record, arguments_ + 1);
    PointerCell(cursor) = 0u;
}

void FormationSpotSelection::SelectSpots() {
    while (HasRoom()) {
        const unsigned chosen = ChooseCandidate();
        if (chosen == 0u) return;
        AppendCandidate(chosen);
    }
}

void AIPursuit::SelectFormationSpotsArguments(AIPursuit* self, volatile unsigned* arguments) {
    FormationSpotSelection::Execute(*self, arguments);
}

void NFS_THISCALL AIPursuit::SelectFormationSpots(
        AIPursuit*, const formation::ScratchVector*, formation::ScratchVector*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : "i"(&SelectFormationSpotsArguments) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x004404f0, nfs::ai::AIPursuit::SelectFormationSpots);
NFS_DIAGNOSTIC_CODE(0x004404f0, nfs::ai::AIPursuit::SelectFormationSpots);
