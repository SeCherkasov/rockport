#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/containers/word_range.h"
#include "game/ai/pursuit/formation_assignment.h"

#include "core/hook.h"
#include "game/math/legacy/rawmath.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::ai {
namespace {
using formation::ScratchVector;
using Word __attribute__((may_alias)) = unsigned;
constexpr unsigned kUsed = 0xbf800000u;
volatile Word& Cell(unsigned address) { return *reinterpret_cast<volatile Word*>(address); }
template<class T> T* Pointer(unsigned address) { return reinterpret_cast<T*>(address); }
int Signed(unsigned word) { return __builtin_bit_cast(int, word); }
unsigned Bits(int value) { return __builtin_bit_cast(unsigned, value); }
int Count(const ScratchVector* vector, int stride) {
    const unsigned first = vector->first;
    return first == 0u ? 0 : Signed(vector->last - first) / stride;
}
unsigned Element(const ScratchVector& vector, unsigned index) {
    return vector.first + index * 4u;
}
unsigned MatrixIndex(int row, int columns, int column) {
    return Bits(row) * Bits(columns) + Bits(column);
}

// Only the four written slots are described; all other interface words remain unknown.
using SetVector = void NFS_THISCALL(void*, const float*);
using SetGoal = void NFS_THISCALL(void*, const unsigned*);
using SetMode = void NFS_THISCALL(void*, int);
struct CopAssignmentTable {
    void* unknown00[12]; SetMode* mode;
    void* unknown34[3]; SetVector* position;
    void* unknown44; SetGoal* goal; void* unknown4c; SetVector* direction;
};
static_assert(offsetof(CopAssignmentTable, mode) == 0x30);
static_assert(offsetof(CopAssignmentTable, position) == 0x40);
static_assert(offsetof(CopAssignmentTable, goal) == 0x48);
static_assert(offsetof(CopAssignmentTable, direction) == 0x50);
const CopAssignmentTable& Table(void* cop) {
    return **reinterpret_cast<const CopAssignmentTable* const volatile*>(cop);
}
using Reserve = void NFS_THISCALL(ScratchVector*, unsigned);
using Insert = void NFS_THISCALL(ScratchVector*, void*, unsigned, const unsigned*);

bool HasCapacity(const ScratchVector& vector, unsigned first, unsigned last) {
    return first != 0u &&
        static_cast<unsigned>(Signed(last - first) >> 2) <
        static_cast<unsigned>(Signed(vector.capacity - first) >> 2);
}
unsigned AllocatorWord(volatile unsigned& word) {
    unsigned result;
    // The allocator's low byte alone is initialized by each native fast append.
    asm volatile("movb $0,%0\n\tmovl %0,%1"
        : "+m"(word), "=r"(result) : : "memory");
    return result;
}
void FreeVector(const ScratchVector& vector) {
    const unsigned first = vector.first;
    if (first == 0u) return;
    const unsigned bytes = static_cast<unsigned>(Signed(vector.capacity - first) >> 2) << 2;
    memory::FastMemFree(memory::kFastMem, Pointer<void>(first), bytes, nullptr);
}

// Explicit status predicates retain unordered behavior and avoid a C++ NaN policy.
bool Greater(const volatile unsigned& value, const volatile unsigned& bound) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
        : "=a"(status) : "m"(value), "m"(bound) : "st", "memory");
    return (status & 0x4100u) == 0u;
}
bool Less(const volatile unsigned& value, const volatile unsigned& bound) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax"
        : "=a"(status) : "m"(value), "m"(bound) : "st", "memory");
    return (status & 0x0500u) == 0x0100u;
}
bool Equal(const volatile unsigned& value, const volatile unsigned& bound) {
    unsigned short status;
    asm volatile("flds %2\n\tflds %1\n\tfucompp\n\tfnstsw %%ax"
        : "=a"(status) : "m"(value), "m"(bound) : "st", "st(1)", "memory");
    return (status & 0x4400u) == 0x4000u;
}
void RoundWord(const volatile unsigned& source, volatile unsigned& destination) {
    asm volatile("flds %1\n\tfstps %0" : "=m"(destination)
        : "m"(source) : "st", "memory");
}
void KeepGreater(const volatile unsigned& value, volatile unsigned& maximum) {
    if (Greater(value, maximum)) RoundWord(value, maximum);
    else RoundWord(maximum, maximum);
}

struct WeightedPoint { unsigned x, y, z; };
static_assert(sizeof(WeightedPoint) == 12);
WeightedPoint CapturePoint(unsigned address) {
    WeightedPoint point;
    const unsigned x = Cell(address);
    const unsigned y = Cell(address + 4u);
    const unsigned z = Cell(address + 8u);
    point.z = z;
    const float weighted = formation::WeightedAssignmentDepth(__builtin_bit_cast(float, point.z));
    point.z = __builtin_bit_cast(unsigned, weighted);
    point.x = x;
    point.y = y;
    return point;
}
struct DistanceFrame {
    unsigned spotX, spotY, spotZ, square;
    volatile unsigned* answer;
};
static_assert(offsetof(DistanceFrame, answer) == 16);

// The Z weighting is wide for the spot, rounded for the cop. The squared
// distance rounds before the root, whose wide result rounds into the shared cell.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void MeasureDistance(unsigned spot, const WeightedPoint& point, DistanceFrame& frame) {
    frame.spotX = Cell(spot);
    frame.spotZ = Cell(spot + 8u);
    frame.spotY = Cell(spot + 4u);
    const float answer = formation::MeasureAssignmentDistance(
        reinterpret_cast<const float*>(&frame.spotX), reinterpret_cast<const float*>(&point));
    *frame.answer = __builtin_bit_cast(unsigned, answer);
}

// The refresh path publishes the loaded distance with FST before comparing,
// even when it will not replace the maximum (440FBE..440FF5).
void RefreshMaximum(const volatile unsigned& value, volatile unsigned& scratch,
                    volatile unsigned& maximum) {
    unsigned short status;
    asm volatile("flds %2\n\tflds %3\n\tfsts %1\n\tfcomp %%st(1)\n\t"
                 "fnstsw %%ax\n\tfstp %%st(0)"
        : "=a"(status), "=m"(scratch)
        : "m"(maximum), "m"(value) : "st", "st(1)", "memory");
    if ((status & 0x4100u) == 0u) maximum = scratch;
}
}  // namespace

FormationAssignment::FormationAssignment(BorrowedArguments* arguments)
    : arguments_(arguments), cleanupCredit_(-1) {
    copCount_ = Count(Pointer<const ScratchVector>(arguments_->placesOrRow), 12);
    spotsForRounds_ = Pointer<const ScratchVector>(arguments_->spots);
    spotCount_ = Count(spotsForRounds_, 28);
    distances_.Initialize();
    cleanupCredit_ = 0;
    maxima_.Initialize();
    cleanupCredit_ = 1;
}

void FormationAssignment::Execute(volatile unsigned* arguments) {
    FormationAssignment assignment(reinterpret_cast<BorrowedArguments*>(const_cast<unsigned*>(arguments)));
    platform::RunWithRuntimeCleanup(Run, Release, &assignment);
}
void FormationAssignment::Run(void* payload) {
    auto& self = *static_cast<FormationAssignment*>(payload);
    CodeAt<Reserve>(0x00438da0u)(&self.distances_, Bits(self.copCount_) * Bits(self.spotCount_));
    CodeAt<Reserve>(0x00438ea0u)(&self.maxima_, Bits(self.copCount_));
    self.BuildDistances();
    self.AssignRemainingSpots();
    Release(payload);
}
void FormationAssignment::Release(void* payload) {
    auto& self = *static_cast<FormationAssignment*>(payload);
    if (self.cleanupCredit_ == 1) {
        self.cleanupCredit_ = 0;
        FreeVector(self.maxima_);
    }
    if (self.cleanupCredit_ == 0) {
        self.cleanupCredit_ = -1;
        FreeVector(self.distances_);
    }
}

void FormationAssignment::AppendDistance(unsigned& first, unsigned& last) {
    if (HasCapacity(distances_, first, last)) {
        const unsigned allocator = AllocatorWord(distanceAllocator_);
        containers::FillWords(Pointer<unsigned>(last), 1u,
            const_cast<const unsigned*>(&distance_));
        last += 4u;
        distances_.last = last;
    } else {
        CodeAt<Insert>(0x00437550u)(&distances_, Pointer<void>(last), 1,
            const_cast<const unsigned*>(&distance_));
        last = distances_.last;
        first = distances_.first;
    }
}
void FormationAssignment::AppendMaximum() {
    const unsigned first = maxima_.first;
    const unsigned last = maxima_.last;
    if (HasCapacity(maxima_, first, last)) {
        const unsigned allocator = AllocatorWord(maximumAllocator_);
        containers::FillWords(Pointer<unsigned>(last), 1u,
            const_cast<const unsigned*>(&farthest_));
        maxima_.last = last + 4u;
    } else {
        CodeAt<Insert>(0x004377e0u)(&maxima_, Pointer<void>(last), 1,
            const_cast<const unsigned*>(&farthest_));
    }
}
void FormationAssignment::BuildDistances() {
    unsigned last = distances_.last;
    for (int row = 0; row < copCount_; ++row) {
        const auto* const places = Pointer<const ScratchVector>(arguments_->placesOrRow);
        const WeightedPoint point = CapturePoint(places->first + Bits(row) * 12u);
        farthest_ = 0u;
        if (spotCount_ > 0) {
            unsigned first = distances_.first;
            const auto* const spots = Pointer<const ScratchVector>(arguments_->spots);
            for (int column = 0; column < spotCount_; ++column) {
                DistanceFrame frame;
                frame.answer = &distance_;
                MeasureDistance(spots->first + Bits(column) * 28u, point, frame);
                AppendDistance(first, last);
                KeepGreater(distance_, farthest_);
            }
        }
        AppendMaximum();
    }
    // With no rows the original keeps the pre-reserve spots receiver instead.
    if (copCount_ > 0) spotsForRounds_ = Pointer<const ScratchVector>(arguments_->spots);
}

int FormationAssignment::FindFarthestRow(unsigned& maximum) {
    int chosen = -1;
    maximum = *Pointer<const unsigned>(NFS_AT(sharedFloatZero));
    const unsigned bulk = copCount_ < 4 ? 0u : Bits(copCount_) & ~3u;
    const unsigned first = maxima_.first;
    const volatile unsigned used = kUsed;
    for (int row = 0; row < copCount_; ++row) {
        const volatile Word& value = Cell(first + Bits(row) * 4u);
        if (Bits(row) < bulk) arguments_->placesOrRow = value;
        else RoundWord(value, arguments_->placesOrRow);
        if (!Equal(arguments_->placesOrRow, used) && Greater(arguments_->placesOrRow, maximum)) {
            maximum = arguments_->placesOrRow;
            chosen = row;
        }
    }
    return chosen;
}
int FormationAssignment::FindMaximumColumn(int row, unsigned maximum) const {
    const volatile unsigned used = kUsed;
    const unsigned first = distances_.first;
    for (int column = 0; column < spotCount_; ++column) {
        const volatile Word& value = Cell(first + MatrixIndex(row, spotCount_, column) * 4u);
        if (!Equal(value, used) && Equal(maximum, value)) return column;
    }
    return -1;
}
int FormationAssignment::FindNearestCop(int column) const {
    unsigned nearest = *Pointer<const unsigned>(NFS_AT(sharedFloat100000));
    const volatile unsigned used = kUsed;
    const unsigned first = distances_.first;
    const unsigned maximaFirst = maxima_.first;
    int chosen = -1;
    for (int row = 0; row < copCount_; ++row) {
        const volatile unsigned value = Cell(first + MatrixIndex(row, spotCount_, column) * 4u);
        if (!Equal(value, used) && Cell(maximaFirst + Bits(row) * 4u) != kUsed && Less(value, nearest)) {
            nearest = value;
            chosen = row;
        }
    }
    return chosen;
}
void FormationAssignment::ApplySpot(int copIndex, int column) {
    const auto* const spots = Pointer<const ScratchVector>(arguments_->spots);
    const unsigned spotFirst = spots->first;
    const auto* const cops = Pointer<const ScratchVector>(arguments_->cops);
    const unsigned copFirst = cops->first;
    const unsigned spot = spotFirst + Bits(column) * 28u;
    const int count = copFirst == 0u ? 0 :
        Signed(Pointer<const ScratchVector>(arguments_->cops)->last - copFirst) >> 2;
    if (copIndex >= count) return;
    void* const cop = Pointer<void>(Cell(copFirst + Bits(copIndex) * 4u));
    const formation::AssignmentPublication publication{
        nullptr,
        +[](void*, void* object, const float* value) { Table(object).direction(object, value); },
        +[](void*, void* object, const float* value) { Table(object).position(object, value); },
        +[](void*, void* object, int value) { Table(object).mode(object, value); },
        +[](void*, void* object, const unsigned* value) { Table(object).goal(object, value); }};
    formation::PublishAssignment(cop, *Pointer<const formation::Spot>(spot),
                                  arguments_->mode, publication);
}
void FormationAssignment::CloseAssignment(int cop, int column) {
    Cell(Element(maxima_, Bits(cop))) = kUsed;
    const volatile unsigned zero = *Pointer<const unsigned>(NFS_AT(sharedFloatZero));
    for (int row = 0; row < copCount_; ++row) {
        Cell(Element(distances_, MatrixIndex(row, spotCount_, column))) = kUsed;
        volatile Word& maximumCell = Cell(Element(maxima_, Bits(row)));
        if (Less(maximumCell, zero)) continue;
        unsigned maximum = zero;
        for (int item = 0; item < spotCount_; ++item) {
            const volatile Word& value = Cell(Element(distances_, MatrixIndex(row, spotCount_, item)));
            RefreshMaximum(value, distance_, maximum);
        }
        RoundWord(maximum, maximumCell);
    }
}
void FormationAssignment::AssignRemainingSpots() {
    unsigned rounds = Bits(Count(spotsForRounds_, 28));
    do {
        unsigned maximum;
        const int row = FindFarthestRow(maximum);
        if (row >= 0) {
            const int column = FindMaximumColumn(row, maximum);
            if (column >= 0) {
                const int cop = FindNearestCop(column);
                if (cop >= 0) {
                    ApplySpot(cop, column);
                    CloseAssignment(cop, column);
                }
            }
        }
        rounds -= 1u;
    } while (Signed(rounds) > 0);
}

void NFS_STDCALL FormationAssignment::Assign(const ScratchVector*, const ScratchVector*,
                                             const ScratchVector*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $16"
        : : "i"(&Execute) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x004407e0, nfs::ai::FormationAssignment::Assign);
NFS_DIAGNOSTIC_CODE(0x004407e0, nfs::ai::FormationAssignment::Assign);
