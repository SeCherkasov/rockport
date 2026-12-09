#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/stl/algorithms/byte_record_sort.h"
#include "game/ai/pursuit/pursuit_circle_assignment.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::ai::formation {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}

CircleAssignment::CircleAssignment(CirclePlacementArguments& words)
    : incoming(&words) {
    // 40ABB4 captures count before 40ABBA captures the records pointer. Neither
    // is recaptured for sorting after the comparator has run.
    int heldCount = words.cursor;
    asm volatile("" : "+r"(heldCount) : : "memory");
    count = heldCount;
    heldRecords = words.records;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void CircleAssignment::SortAndSelectAnchor() {
    CircleAssignment* state = this;
    CircleRecord* cursor = heldRecords;
    const int heldCount = count;
    const volatile unsigned frameAnchor = 0;
    // Keep the initial 4.0 wide while walking the sorted angles. Magnitude
    // is narrowed before comparison, but the comparison uses the wide value;
    // only an accepted anchor reloads the narrowed value as the new bound.
    asm volatile(
        "lea %[frame],%%eax\n\tpush %[predicate]\n\tpush $12\n\t"
        "push %%edi\n\tpush %%ebx\n\tcall %P[sort]\n\t"
        "flds %[four]\n\tadd $16,%%esp\n\tmov %%eax,16(%%esi)\n\t"
        "xor %%ecx,%%ecx\n\txor %%edx,%%edx\n\ttest %%edi,%%edi\n\tjle 4f\n\t"
        "1:\n\tflds 4(%%ebx)\n\tfcoms %[zero]\n\tfnstsw %%ax\n\t"
        "testb $5,%%ah\n\tjp 2f\n\tfchs\n\t2:\n\t"
        "fsts 20(%%esi)\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\t"
        "testb $5,%%ah\n\tjp 3f\n\tfstp %%st(0)\n\t"
        "mov %%ecx,%%edx\n\tflds 20(%%esi)\n\t3:\n\t"
        "inc %%ecx\n\tadd $12,%%ebx\n\tcmp %%edi,%%ecx\n\tjl 1b\n\t"
        "4:\n\tfstp %%st(0)\n\tmov %%edx,12(%%esi)"
        : "+S"(state), "+b"(cursor)
        : "D"(heldCount), [frame] "m"(frameAnchor),
          [predicate] "i"(&CompareCircleAngle_40ab70), [sort] "i"(&stl::ByteRecordSort::NativeEntry),
          [four] "m"(Global<const volatile float>(NFS_AT(earlySharedFloatFour))),
          [zero] "m"(Global<const volatile float>(NFS_AT(sharedFloatZero)))
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

void CircleAssignment::PrepareSpacing() {
    const int currentCount = incoming->cursor;
    incoming->cursor = 0;
    scratch.magnitudeOrStep = CircleSpacing(currentCount);
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned CircleAssignment::PlaceParticipant(CircleRecord* records, int iteration) {
    CircleRecord& record = records[(iteration + anchor) % count];
    auto* const offset = reinterpret_cast<float*>(scratch.offset);
    offset[1] = __builtin_bit_cast(float, scratch.zero);
    CircleOffset(incoming->cursor, scratch.magnitudeOrStep, incoming->radius, offset);
    TableOf<CircleParticipantTable>(record.vehicle).place(record.vehicle, offset);
    TableOf<CircleParticipantTable>(record.vehicle).clear(record.vehicle,
        reinterpret_cast<const float*>(NFS_AT(data_0090D6F0)));
    TableOf<CircleParticipantTable>(record.vehicle).commit(record.vehicle);
    return 0;
}

unsigned CircleAssignment::PlaceParticipants() {
    if (count <= 0) return sortReply;
    scratch.zero = 0;
    CircleRecord* records = heldRecords;
    int iteration = 0;
    unsigned raw;
    for (;;) {
        raw = PlaceParticipant(records, iteration);
        // Native INC wraps, and publishes the held loop index even when the
        // callbacks have replaced the floating-point cursor's incoming word.
        iteration = static_cast<int>(static_cast<unsigned>(iteration) + 1u);
        incoming->cursor = iteration;
        asm volatile("" : "+r"(iteration) : : "memory");
        if (iteration >= count) break;
        // The first iteration uses the pre-sort pointer. Only later laps read
        // the original pointer cell again, after the preceding callbacks.
        records = incoming->records;
    }
    return raw;
}

unsigned CircleAssignment::Run(CirclePlacementArguments& arguments) {
    CircleAssignment assignment(arguments);
    assignment.SortAndSelectAnchor();
    assignment.PrepareSpacing();
    return assignment.PlaceParticipants();
}

// The comparator borrows both actual incoming pointer words. It returns +1
// only for ordered greater; equality and unordered both return -1.
__attribute__((naked, noipa))
int CompareCircleAngle_40ab70(const void*, const void*) {
    asm volatile("mov 4(%%esp),%%eax\n\tflds 4(%%eax)\n\t"
        "mov 8(%%esp),%%ecx\n\tfcomps 4(%%ecx)\n\tfnstsw %%ax\n\t"
        "testb $0x41,%%ah\n\tjne 1f\n\tmov $1,%%eax\n\tret\n\t"
        "1:\n\tor $-1,%%eax\n\tret" : : : "memory");
}

__attribute__((naked, noipa))
void NFS_STDCALL AssignCopsInCircle_40abb0(
    CircleRecord*, int, unsigned, const void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $20"
        : : [body] "i"(&CircleAssignment::Run) : "memory");
}
}  // namespace nfs::ai::formation

NFS_BIND_CODE(0x0040ab70, nfs::ai::formation::CompareCircleAngle_40ab70);
NFS_DIAGNOSTIC_CODE(0x0040ab70, nfs::ai::formation::CompareCircleAngle_40ab70);
NFS_BIND_CODE(0x0040abb0, nfs::ai::formation::AssignCopsInCircle_40abb0);
NFS_DIAGNOSTIC_CODE(0x0040abb0, nfs::ai::formation::AssignCopsInCircle_40abb0);
