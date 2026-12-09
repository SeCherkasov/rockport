#include "game/ai/racing/race_potential_roster.h"
#include "game/ai/racing/vehicle_nos_potential.h"
#include "game/ai/racing/vehicle_speed_limit.h"
#include "game/car/physics/vehicle_grip_query.h"
#include "core/hook.h"
#include "core/original.h"
#if defined(__i386__)
#include "core/original_data/shared/objects.h"
#endif

#include <cstddef>
#include <bit>
#include "game/math/calculation.h"

#if defined(__i386__)
#define NFS_ROSTER_QUERY_PARAMETER
#define NFS_ROSTER_QUERY_ARGUMENT
#else
#define NFS_ROSTER_QUERY_PARAMETER , const RaceRosterQueries& queries
#define NFS_ROSTER_QUERY_ARGUMENT , queries
#endif

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {

namespace {
union __attribute__((may_alias)) Word {
    unsigned bits;
    float value;
};
static_assert(sizeof(Word) == 4);

template<class T> volatile T& Cell(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

using ReadExtents = unsigned char NFS_THISCALL(void*, float*);
struct __attribute__((may_alias)) ExtentsTable {
    void* unk_00[53];
    ReadExtents* volatile read;
};
struct __attribute__((may_alias)) ExtentsSubject { ExtentsTable* volatile table; };
using ReadSpeed = math::Calculation NFS_THISCALL(void*);
struct __attribute__((may_alias)) SpeedTable {
    void* unk_00[29];
    ReadSpeed* volatile maximum;
};
struct __attribute__((may_alias)) SpeedSubject { SpeedTable* volatile table; };
static_assert(offsetof(ExtentsTable, read) == 53 * sizeof(void*));
static_assert(offsetof(SpeedTable, maximum) == 29 * sizeof(void*));

#if defined(__i386__)
// FCOMP deliberately consumes the loaded binary32 cell, as at each fold.
__attribute__((always_inline)) inline unsigned short CompareCells(
    const volatile float& left, const volatile float& right) {
    unsigned short status;
    asm volatile("flds %[left]\n\tfcomps %[right]\n\tfnstsw %%ax"
                 : "=a"(status) : [left] "m"(left), [right] "m"(right)
                 : "st", "memory");
    return status;
}
// The speed provider's answer stays wide across both comparisons.
__attribute__((always_inline)) inline unsigned short CompareTop(
    long double& value, const volatile float& right) {
    unsigned short status;
    asm volatile("fcoms %[right]\n\tfnstsw %%ax"
                 : "+t"(value), "=a"(status) : [right] "m"(right)
                 : "memory");
    return status;
}
__attribute__((always_inline)) inline void ReloadStore(
    volatile float& destination, const volatile float& selected) {
    asm volatile("flds %[selected]\n\tfstps %[destination]"
                 : [destination] "=m"(destination)
                 : [selected] "m"(selected) : "st", "memory");
}
__attribute__((always_inline)) inline void RoundStore(
    volatile float& destination, long double value) {
    asm volatile("fstps %[destination]" : [destination] "=m"(destination)
                 : "t"(value) : "st", "memory");
}
__attribute__((always_inline)) inline void Discard(long double value) {
    asm volatile("fstp %%st(0)" : : "t"(value) : "st", "memory");
}

inline void KeepMaximum(volatile Word& accumulator, const volatile Word& measured) {
    if ((CompareCells(accumulator.value, measured.value) & 0x4100u) == 0)
        ReloadStore(accumulator.value, accumulator.value);
    else
        ReloadStore(accumulator.value, measured.value);
}
inline void KeepGripMinimum(volatile Word& accumulator, const volatile Word& measured) {
    if ((CompareCells(measured.value, accumulator.value) & 0x0500u) == 0x0100u)
        ReloadStore(accumulator.value, measured.value);
    else
        ReloadStore(accumulator.value, accumulator.value);
}
inline void KeepNosMinimum(volatile Word& accumulator, const volatile Word& measured) {
    if ((CompareCells(accumulator.value, measured.value) & 0x0500u) == 0x0100u)
        ReloadStore(accumulator.value, accumulator.value);
    else
        ReloadStore(accumulator.value, measured.value);
}
#else
float QuietLoad(const volatile float& value) {
    volatile double wide = value;
    return static_cast<float>(wide);
}
void KeepMaximum(volatile Word& accumulator, const volatile Word& measured) {
    accumulator.value = QuietLoad(accumulator.value > measured.value ? accumulator.value : measured.value);
}
void KeepGripMinimum(volatile Word& accumulator, const volatile Word& measured) {
    accumulator.value = QuietLoad(measured.value < accumulator.value ? measured.value : accumulator.value);
}
void KeepNosMinimum(volatile Word& accumulator, const volatile Word& measured) {
    accumulator.value = QuietLoad(accumulator.value < measured.value ? accumulator.value : measured.value);
}
#endif
}  // namespace

struct __attribute__((may_alias)) RacePotentialRoster::ExtentsArguments {
    void* output;
    void** begin;
    void** end;
    Word first;
    Word second;
    Word third;
    unsigned found;
};
struct __attribute__((may_alias)) RacePotentialRoster::GripArguments {
    void* output;
    void** begin;
    void** end;
    Word first;
    Word second;
    unsigned validity;
};
struct __attribute__((may_alias)) RacePotentialRoster::NosArguments {
    void* output;
    void** begin;
    void** end;
    Word first;
    Word second;
};
struct __attribute__((may_alias)) RacePotentialRoster::SpeedArguments {
    void* output;
    void** begin;
    void** end;
    Word speed;
};
void* RacePotentialRoster::FoldExtents(volatile ExtentsArguments& arguments) {
#if defined(__i386__)
    static_assert(sizeof(ExtentsArguments) == 28);
    static_assert(offsetof(ExtentsArguments, first) == 12);
    static_assert(offsetof(ExtentsArguments, found) == 24);
#endif
    void* const volatile* current = arguments.begin;
    void* const volatile* const end = arguments.end;
    Word measured[3];
    while (current != end) {
        auto* const subject = static_cast<ExtentsSubject*>(*current);
        ExtentsTable* const table = subject->table;
        Cell<Word>(measured, 0).bits = 0;
        Cell<Word>(measured, 4).bits = 0;
        Cell<Word>(measured, 8).bits = 0;
        if (table->read(subject, reinterpret_cast<float*>(measured)) != 0) {
            KeepMaximum(arguments.first, measured[0]);
            KeepMaximum(arguments.second, measured[1]);
            KeepMaximum(arguments.third, measured[2]);
            *reinterpret_cast<volatile unsigned char*>(&arguments.found) = 1;
        }
        ++current;
    }
    void* const output = arguments.output;
    Cell<Word>(output, 0).bits = arguments.first.bits;
    Cell<Word>(output, 4).bits = arguments.second.bits;
    Cell<Word>(output, 8).bits = arguments.third.bits;
    Cell<unsigned>(output, 12) = arguments.found;
    return output;
}

void* RacePotentialRoster::FoldGrip(volatile GripArguments& arguments NFS_ROSTER_QUERY_PARAMETER) {
#if defined(__i386__)
    static_assert(sizeof(GripArguments) == 24);
    static_assert(offsetof(GripArguments, first) == 12);
    static_assert(offsetof(GripArguments, validity) == 20);
#endif
    void* const volatile* current = arguments.begin;
    void* const volatile* const end = arguments.end;
    Word measured[3];
    while (current != end) {
#if defined(__i386__)
        car::VehicleGripQuery::Measure(measured, *current);
#else
        queries.grip(queries.context, *current, measured);
#endif
        if (*reinterpret_cast<volatile unsigned char*>(measured + 2) != 0) {
            KeepGripMinimum(arguments.first, measured[0]);
            KeepGripMinimum(arguments.second, measured[1]);
        }
        ++current;
    }
    void* const output = arguments.output;
    Cell<Word>(output, 0).bits = arguments.first.bits;
    Cell<Word>(output, 4).bits = arguments.second.bits;
    Cell<unsigned>(output, 8) = arguments.validity;
    return output;
}

void* RacePotentialRoster::FoldNos(volatile NosArguments& arguments NFS_ROSTER_QUERY_PARAMETER) {
#if defined(__i386__)
    static_assert(sizeof(NosArguments) == 20);
    static_assert(offsetof(NosArguments, first) == 12);
#endif
    void* const volatile* current = arguments.begin;
    void* const volatile* const end = arguments.end;
    Word measured[2];
    while (current != end) {
#if defined(__i386__)
        VehicleNosPotential::Query(reinterpret_cast<VehicleNosPotentialResult*>(measured), *current);
#else
        queries.nos(queries.context, *current, reinterpret_cast<float*>(measured));
#endif
        KeepNosMinimum(arguments.first, measured[0]);
        KeepNosMinimum(arguments.second, measured[1]);
        ++current;
    }
    void* const output = arguments.output;
    // Both source words precede either store at 0x40EDB2/0x40EDB6.
    const unsigned first = arguments.first.bits;
    const unsigned second = arguments.second.bits;
    Cell<Word>(output, 0).bits = first;
    Cell<Word>(output, 4).bits = second;
    return output;
}

void* RacePotentialRoster::FoldSpeed(volatile SpeedArguments& arguments NFS_ROSTER_QUERY_PARAMETER) {
#if defined(__i386__)
    static_assert(sizeof(SpeedArguments) == 16);
    static_assert(offsetof(SpeedArguments, speed) == 12);
#endif
    void* const volatile* current = arguments.begin;
    void* const volatile* const end = arguments.end;
    while (current != end) {
        void* const vehicle = *current;
        if (vehicle != nullptr) {
#if defined(__i386__)
            void* const list = Cell<void*>(vehicle, 4);
            auto* const speed = static_cast<SpeedSubject*>(stl::SortedFindValue8(
                list, CodeAddress<unsigned>(0x00403700u)));
            if (speed != nullptr) {
                long double value = speed->table->maximum(speed);
                const auto& zero = *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
                if ((CompareTop(value, zero) & 0x4100u) == 0) {
                    if ((CompareTop(value, arguments.speed.value) & 0x0500u) == 0x0100u)
                        RoundStore(arguments.speed.value, value);
                    else {
                        Discard(value);
                        ReloadStore(arguments.speed.value, arguments.speed.value);
                    }
                } else {
                    Discard(value);
                }
            }
#else
            math::Calculation value;
            if (queries.speed(queries.context, vehicle, value) && value > 0) {
                const float currentLimit = arguments.speed.value;
                arguments.speed.value = value < currentLimit ? static_cast<float>(value) : QuietLoad(arguments.speed.value);
            }
#endif
        }
        ++current;
    }
    void* const output = arguments.output;
    Cell<Word>(output).bits = arguments.speed.bits;
    return output;
}

void* RacePotentialRoster::MaximumExtents(void* output, void** begin, void** end,
    unsigned first, unsigned second, unsigned third, unsigned found) {
    ExtentsArguments arguments{output, begin, end, {first}, {second}, {third}, found};
    return FoldExtents(arguments);
}
void* RacePotentialRoster::MinimumGrip(void* output, void** begin, void** end,
    unsigned first, unsigned second, unsigned validity NFS_ROSTER_QUERY_PARAMETER) {
    GripArguments arguments{output, begin, end, {first}, {second}, validity};
    return FoldGrip(arguments NFS_ROSTER_QUERY_ARGUMENT);
}
void* RacePotentialRoster::MinimumNos(void* output, void** begin, void** end,
    unsigned first, unsigned second NFS_ROSTER_QUERY_PARAMETER) {
    NosArguments arguments{output, begin, end, {first}, {second}};
    return FoldNos(arguments NFS_ROSTER_QUERY_ARGUMENT);
}
void* RacePotentialRoster::MinimumSpeed(void* output, void** begin, void** end, unsigned speed NFS_ROSTER_QUERY_PARAMETER) {
    SpeedArguments arguments{output, begin, end, {speed}};
    return FoldSpeed(arguments NFS_ROSTER_QUERY_ARGUMENT);
}
#if defined(__i386__)
// Native callers expose their own outgoing homes as mutable accumulators.
// Ordinary C++ clients use the packet-creating API instead of these entries.
#define ROSTER_FRONT(helper) \
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t" \
                 ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\tadd $4,%%esp\n\t" \
                 ".cfi_adjust_cfa_offset -4\n\tret" : : "i"(&helper))
void* RacePotentialRoster::MaximumExtentsEntry(void*, void**, void**, unsigned,
    unsigned, unsigned, unsigned) { ROSTER_FRONT(FoldExtents); }
void* RacePotentialRoster::MinimumGripEntry(void*, void**, void**, unsigned,
    unsigned, unsigned) { ROSTER_FRONT(FoldGrip); }
void* RacePotentialRoster::MinimumNosEntry(void*, void**, void**, unsigned, unsigned) {
    ROSTER_FRONT(FoldNos);
}
void* RacePotentialRoster::MinimumSpeedEntry(void*, void**, void**, unsigned) {
    ROSTER_FRONT(FoldSpeed);
}
void* RacePotentialRoster::MinimumInterfaceLimitEntry(void*, void**, void**, unsigned,
    unsigned) { ROSTER_FRONT(FoldLimit); }
#undef ROSTER_FRONT
#endif
}  // namespace nfs::ai

#if defined(__i386__)
NFS_BIND_CODE(0x0041da00, nfs::ai::RacePotentialRoster::MaximumExtentsEntry);
NFS_DIAGNOSTIC_CODE(0x0041da00, nfs::ai::RacePotentialRoster::MaximumExtentsEntry);
NFS_BIND_CODE(0x0041dad0, nfs::ai::RacePotentialRoster::MinimumGripEntry);
NFS_DIAGNOSTIC_CODE(0x0041dad0, nfs::ai::RacePotentialRoster::MinimumGripEntry);
NFS_BIND_CODE(0x0040ed50, nfs::ai::RacePotentialRoster::MinimumNosEntry);
NFS_DIAGNOSTIC_CODE(0x0040ed50, nfs::ai::RacePotentialRoster::MinimumNosEntry);
NFS_BIND_CODE(0x0041db60, nfs::ai::RacePotentialRoster::MinimumSpeedEntry);
NFS_DIAGNOSTIC_CODE(0x0041db60, nfs::ai::RacePotentialRoster::MinimumSpeedEntry);
NFS_BIND_CODE(0x0040edd0, nfs::ai::RacePotentialRoster::MinimumInterfaceLimitEntry);
NFS_DIAGNOSTIC_CODE(0x0040edd0, nfs::ai::RacePotentialRoster::MinimumInterfaceLimitEntry);
#endif
