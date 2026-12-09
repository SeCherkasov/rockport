#include "game/ai/pursuit/aipursuit.h"
#include "game/containers/pair_range.h"
#include "game/containers/pair_sequence.h"
#include "core/hook.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::ai {
namespace {
struct VehicleNameTable {
    unsigned char unk_00[0x4c];
    const char* NFS_THISCALL (*name)(void*);
};
static_assert(offsetof(VehicleNameTable, name) == 0x4c);
unsigned RecordSpan(const void* last, const void* first) {
    // SUB/SAR3 is signed, then the capacity comparison uses unsigned JAE.
    const unsigned bytes = reinterpret_cast<unsigned>(last) - reinterpret_cast<unsigned>(first);
    return static_cast<unsigned>(static_cast<int>(bytes) >> 3);
}
unsigned CountedVehicleKey(void* vehicle) {
    const auto* table = *static_cast<const VehicleNameTable* const volatile*>(vehicle);
    return ::nfs::HashString(table->name(vehicle));
}
}  // namespace

bool AIPursuit::IncrementContingentKey(unsigned key, unsigned& reply) {
    PursuitContingentPair* entry = contingent.first;
    PursuitContingentPair* const end = contingent.last;
    for (; entry != end; entry = reinterpret_cast<PursuitContingentPair*>(
             reinterpret_cast<unsigned>(entry) + 8u)) {
        if (static_cast<const volatile unsigned&>(entry->key) == key) {
            reply = static_cast<const volatile unsigned&>(entry->weight) + 1u;
            static_cast<volatile unsigned&>(entry->weight) = reply;
            return true;
        }
    }
    return false;
}

unsigned AIPursuit::AppendContingentKey(unsigned key, const volatile unsigned& vehicle) {
    PursuitContingentPair* first = contingent.first;
    asm volatile("" : "+r"(first) : : "memory");
    PursuitContingentPair pair{key, 1u};
    unsigned size = 0;
    if (first != nullptr) size = RecordSpan(contingent.last, first);
    if (first != nullptr && size < RecordSpan(contingent.capacity, first)) {
        // Native4402D7 rereads genuine S4 for an extra unread FillCount word.
        // Keep that load, while the accepted provider consumes only3 words.
        const unsigned extraVehicle = vehicle;
        asm volatile("" : : "r"(extraVehicle) : "memory");
        PursuitContingentPair* last = contingent.last;
        asm volatile("" : "+r"(last) : : "memory");
        void* const reply = containers::PairRange::FillCount(last, 1u, &pair);
        contingent.last = reinterpret_cast<PursuitContingentPair*>(
            reinterpret_cast<unsigned>(last) + 8u);
        return reinterpret_cast<unsigned>(reply);
    }
    void* const last = contingent.last;
    return containers::PairSequence::InsertPooled(
        reinterpret_cast<containers::PairSequenceState*>(&contingent), last, 1u, &pair);
}

unsigned AIPursuit::CountContingentArgument(const volatile unsigned& vehicle) {
    void* heldVehicle = reinterpret_cast<void*>(vehicle);
    asm volatile("" : "+r"(heldVehicle) : : "memory");
    const unsigned key = CountedVehicleKey(heldVehicle);
    unsigned reply;
    if (IncrementContingentKey(key, reply)) return reply;
    return AppendContingentKey(key, vehicle);
}

unsigned AIPursuit::CountContingentVehicle(void* vehicle) {
    volatile unsigned argument = reinterpret_cast<unsigned>(vehicle);
    return CountContingentArgument(argument);
}

struct PursuitContingentEntry {
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned Run(IPursuitPrefix* addressPoint, const volatile unsigned* vehicle) {
        auto* const self = reinterpret_cast<AIPursuit*>(
            reinterpret_cast<unsigned>(addressPoint) - offsetof(AIPursuit, field_48));
        return self->CountContingentArgument(*vehicle);
    }
};

__attribute__((naked, noipa))
unsigned NFS_THISCALL AIPursuit::CountContingentEntry(IPursuitPrefix*, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&PursuitContingentEntry::Run) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00440260, nfs::ai::AIPursuit::CountContingentEntry);
NFS_DIAGNOSTIC_CODE(0x00440260, nfs::ai::AIPursuit::CountContingentEntry);
