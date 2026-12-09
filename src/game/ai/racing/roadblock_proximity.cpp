#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/racing/roadblock_proximity.h"
#include "game/math/legacy/rawmath.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai {
namespace {
constexpr float stationaryDwellLimit = 20.0f;

constexpr float roadblockProximityDistance = 300.0f;

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template <class T> struct __attribute__((may_alias)) Receiver { T* volatile table; };
template <class T> T* TableOf(void* object) {
    return reinterpret_cast<Receiver<T>*>(object)->table;
}
struct __attribute__((may_alias)) Vehicle {
    ProximityVehicleTable* volatile table;
    void* volatile registry;
};
struct Observation {
    float height;
    float distance;
    unsigned flatSquared;
    unsigned* minima;
    ProximityArguments* arguments;
    unsigned char notify;
};
static_assert(offsetof(Observation, minima) == 0xc);
static_assert(offsetof(Observation, arguments) == 0x10);
static_assert(offsetof(Observation, notify) == 0x14);

// Both roots have real outgoing float words. The full result rounds, while
// the flat result stays wide through its comparison. The second word remains
// pending until after FLD distance, exactly as at 42BE10..42BE14.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ObserveCandidate(const float* place, const float* reference, void* vehicle,
                      Observation& observation) {
    volatile unsigned anchor = 0;
    asm volatile("" : "+m"(anchor) : : "memory");
    asm volatile(
        "lea %[anchor],%%ecx\n\t"
        "flds 4(%%eax)\n\tfsubs 4(%%esi)\n\tmov (%%edi),%%edx\n\t"
        "mov %%edi,%%ecx\n\tfabs\n\tfstps 0(%%ebx)\n\tcall *12(%%edx)\n\t"
        "flds 0(%%eax)\n\tfsubs 0(%%esi)\n\tpush %%ecx\n\t"
        "flds 4(%%eax)\n\tfsubs 4(%%esi)\n\tflds 8(%%eax)\n\tfsubs 8(%%esi)\n\t"
        "fld %%st(0)\n\tfmul %%st(1),%%st\n\tfld %%st(2)\n\tfmul %%st(3),%%st\n\t"
        "faddp %%st,%%st(1)\n\tfld %%st(3)\n\tfmul %%st(4),%%st\n\tfaddp %%st,%%st(1)\n\t"
        "fstps (%%esp)\n\tfstp %%st(0)\n\tfstp %%st(0)\n\tfstp %%st(0)\n\t"
        "call %P[root]\n\tmov (%%edi),%%eax\n\tfstps 4(%%ebx)\n\tadd $4,%%esp\n\t"
        "mov %%edi,%%ecx\n\tcall *12(%%eax)\n\t"
        "flds 8(%%eax)\n\tfsubs 8(%%esi)\n\tflds 0(%%eax)\n\tfsubs 0(%%esi)\n\t"
        "fld %%st(0)\n\tfmul %%st(1),%%st\n\tfld %%st(2)\n\tfmul %%st(3),%%st\n\t"
        "faddp %%st,%%st(1)\n\tfstps 8(%%ebx)\n\tmov 8(%%ebx),%%ecx\n\t"
        "fstp %%st(0)\n\tpush %%ecx\n\tfstp %%st(0)\n\tcall %P[root]\n\t"
        "flds 4(%%ebx)\n\tadd $4,%%esp\n\tmov 12(%%ebx),%%edx\n\t"
        "fcomps 0(%%edx)\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tjp 1f\n\t"
        "mov 16(%%ebx),%%ecx\n\tmov 8(%%ecx),%%ecx\n\ttest %%ecx,%%ecx\n\t"
        "mov 4(%%ebx),%%eax\n\tmov %%eax,0(%%edx)\n\tjz 1f\n\tmov %%edi,(%%ecx)\n\t"
        "1: flds 0(%%ebx)\n\tfcomps %[height]\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tjp 2f\n\t"
        "fcoms 4(%%edx)\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tjp 2f\n\t"
        "fstps 4(%%edx)\n\tjmp 3f\n\t2: fstp %%st(0)\n\t"
        "3: flds 4(%%ebx)\n\tfcomps %[near]\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\t"
        "setnp 20(%%ebx)"
        : "+a"(place)
        : "S"(reference), "D"(vehicle), "b"(&observation),
          [root] "i"(&::nfs::math::SquareRootRaw), [anchor] "m"(anchor),
          [height] "m"(Global<const float>(NFS_AT(earlySharedFloat1p5))),
          [near] "m"(roadblockProximityDistance)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace

bool RoadblockProximity::CaptureReference(const float*& reference) {
    if (state.table->owner(&state) == nullptr) return false;
    void* owner = state.table->owner(&state);
    if (TableOf<ProximityOwnerTable>(owner)->body(owner) == nullptr) return false;
    owner = state.table->owner(&state);
    void* body = TableOf<ProximityOwnerTable>(owner)->body(owner);
    reference = reinterpret_cast<const float*>(
        static_cast<std::uintptr_t>(reinterpret_cast<std::uintptr_t>(body) + 0x10u));
    owner = state.table->owner(&state);
    TableOf<ProximityOwnerTable>(owner)->prepare(owner);
    return true;
}

void RoadblockProximity::Scan(const float* reference, Minima& minima) {
    void** current = state.begin;
    const bool empty = current == state.end;
    minima.nearest = 0x7f7fffffu;
    minima.flat = 0x7f7fffffu;
    if (empty) return;
    do {
        void* vehicle = *current;
        if (static_cast<unsigned char>(TableOf<ProximityVehicleTable>(vehicle)->active(vehicle)) != 0 &&
            static_cast<unsigned char>(TableOf<ProximityVehicleTable>(vehicle)->excluded(vehicle)) == 0) {
            const float* place = TableOf<ProximityVehicleTable>(vehicle)->position(vehicle);
            Observation observation;
            observation.minima = &minima.nearest;
            observation.arguments = &arguments;
            ObserveCandidate(place, reference, vehicle, observation);
            if (observation.notify) {
                void* component = ::nfs::stl::SortedFindValue8(
                    reinterpret_cast<Vehicle*>(vehicle)->registry, CodeAddress(0x004038e0u));
                if (component != nullptr) TableOf<ProximityVehicleTable>(component)->active(component);
            }
        }
        // Native reloads the end before incrementing the held cursor.
        void** end = state.end;
        current = reinterpret_cast<void**>(reinterpret_cast<std::uintptr_t>(current) + 4u);
        if (current == end) break;
    } while (true);
}

bool RoadblockProximity::PublishFlatAndCheckRange(Minima& minima) {
    unsigned proceed;
    asm volatile(
        "mov 4(%%esi),%%eax\n\tflds 4(%%ebx)\n\tfstps (%%eax)\n\t"
        "flds 0(%%esi)\n\tfcomps %[zero]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\t"
        "mov $0,%%edx\n\tjne 1f\n\tflds 4(%%ebx)\n\tmovb $0,92(%%edi)\n\t"
        "fcomps %[near]\n\tfnstsw %%ax\n\ttestb $5,%%ah\n\tjp 1f\n\tmov $1,%%edx\n\t1:"
        : "=d"(proceed)
        : "S"(&arguments), "b"(&minima), "D"(&state),
          [zero] "m"(Global<const float>(NFS_AT(sharedFloatZero))),
          [near] "m"(Global<const float>(NFS_AT(sharedFloat500)))
        : "eax", "cc", "memory", "st");
    return proceed != 0;
}

bool RoadblockProximity::UpdateDwell(const float* reference, Minima&) {
    unsigned char still;
    asm volatile(
        "flds 8(%[reference])\n\tfsubs 60(%[self])\n\tflds 4(%[reference])\n\t"
        "fsubs 56(%[self])\n\tflds 0(%[reference])\n\tfsubs 52(%[self])\n\t"
        "fld %%st(0)\n\tfmul %%st(1),%%st\n\tfld %%st(2)\n\tfmul %%st(3),%%st\n\t"
        "faddp %%st,%%st(1)\n\tfld %%st(3)\n\tfmul %%st(4),%%st\n\tfaddp %%st,%%st(1)\n\t"
        "fcomps %[still]\n\tfstp %%st(0)\n\tfnstsw %%ax\n\tfstp %%st(0)\n\t"
        "testb $5,%%ah\n\tfstp %%st(0)"
        : "=@ccnp"(still)
        : [reference] "r"(reference), [self] "r"(&state),
          [still] "m"(Global<const float>(NFS_AT(rdata_00890F90)))
        : "eax", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)");
    if (!still) {
        // Interleaved raw reads/stores preserve overlapping source/state.
        asm volatile(
            "mov 0(%[reference]),%%ecx\n\tleal 76(%[self]),%%eax\n\tmov %%ecx,0(%%eax)\n\t"
            "mov 4(%[reference]),%%edx\n\tmov %%edx,4(%%eax)\n\t"
            "mov 8(%[reference]),%%ecx\n\tmov %%ecx,8(%%eax)\n\tmovl $0,88(%[self])"
            : : [reference] "r"(reference), [self] "r"(&state)
            : "eax", "ecx", "edx", "memory");
        return false;
    }
    unsigned char dwellAbove;
    asm volatile(
        "flds 0(%[arguments])\n\tfadds 88(%[self])\n\tfsts 88(%[self])\n\t"
        "fcomps %[dwell]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah"
        : "=@cce"(dwellAbove)
        : [arguments] "r"(&arguments), [self] "r"(&state),
          [dwell] "m"(stationaryDwellLimit)
        : "eax", "cc", "memory", "st");
    if (dwellAbove) return true;
    void* owner = state.table->owner(&state);
    return TableOf<ProximityOwnerTable>(owner)->state(owner) == 2u;
}

long double RoadblockProximity::Reply(Minima& minima, bool sustain) {
    long double result;
    if (sustain) {
        // Native loads the reply before publishing the sustained flag.
        asm volatile("flds %[nearest]\n\tmovb $1,%[sustained]"
                     : "=t"(result), [sustained] "=m"(state.sustained)
                     : [nearest] "m"(minima.nearest) : "memory");
    } else {
        asm volatile("flds %[nearest]" : "=t"(result)
                     : [nearest] "m"(minima.nearest) : "memory");
    }
    return result;
}

long double RoadblockProximity::Measure() {
    const float* reference;
    if (!CaptureReference(reference)) {
        long double refused;
        asm volatile("flds %[refused]" : "=t"(refused)
                     : [refused] "m"(Global<const float>(NFS_AT(rdata_008908BC))));
        return refused;
    }
    Minima minima;
    Scan(reference, minima);
    const bool sustain = PublishFlatAndCheckRange(minima) && UpdateDwell(reference, minima);
    return Reply(minima, sustain);
}
}  // namespace nfs::ai
