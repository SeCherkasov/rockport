#include "game/ai/pursuit/cop_manager_vehicle_placement.h"
#include "game/math/vectors/vector_constants.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/ai/spawn/spawn_manager.h"
#include "game/sim/random.h"
#include "platform/runtime_cleanup.h"
#include "core/opaque.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double LengthOf_410180(const float*);
long double UMath_Normalize(float*);
}
namespace nfs::ai::cop {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void* VehiclePlacement::ReadFallbackOrigin(void* owner) {
    PlacementScratch* s = &scratch;
    void* steering;
    const volatile unsigned frameAnchor = 0;
    // All three owner coordinates are captured before the Y publication;
    // steering is read and tested before publishing X and Z.
    asm volatile("lea %[anchor],%%eax\n\tmov 0x10(%%edi),%%edx\n\t"
        "mov 0x14(%%edi),%%eax\n\tmov 0x18(%%edi),%%ecx\n\tmov %%eax,0x2c(%%esi)\n\t"
        "mov 0x1c(%%edi),%%ebx\n\ttest %%ebx,%%ebx\n\tmov %%edx,0x28(%%esi)\n\t"
        "mov %%ecx,0x30(%%esi)"
        : "=&b"(steering), "+S"(s)
        : "D"(owner), [anchor] "m"(frameAnchor)
        : "eax", "ecx", "edx", "cc", "memory");
    return steering;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool VehiclePlacement::ReadFallbackHeading(const float* from) {
    PlacementScratch* s = &scratch;
    bool shortHeading;
    const volatile unsigned frameAnchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tmov (%%edi),%%ecx\n\tmov %%ecx,0x1c(%%esi)\n\t"
        "mov 4(%%edi),%%edx\n\tmov %%edx,0x20(%%esi)\n\tmov 8(%%edi),%%eax\n\t"
        "lea 0x1c(%%esi),%%ecx\n\tpush %%ecx\n\tmov %%eax,0x24(%%esi)\n\t"
        "movl $0,0x20(%%esi)\n\tcall %P[length]\n\tfcomps %[one]\n\t"
        "add $4,%%esp\n\tfnstsw %%ax\n\ttestb $5,%%ah"
        : "=@ccnp"(shortHeading), "+S"(s)
        : "D"(from), [anchor] "m"(frameAnchor), [length] "i"(&math::LengthOf_410180),
          [one] "m"(Global<const volatile float>(NFS_AT(sharedUnitAndBaseInterface)))
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return shortHeading;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void VehiclePlacement::CompleteFallbackHeading(void* owner, bool shortHeading) {
    PlacementScratch* s = &scratch;
    const volatile unsigned frameAnchor = 0;
    unsigned found = 0;
    if (shortHeading) {
        // Existing FetchByKey<0x1c,0x4039f0> native front: RET4, AL predicate.
        // It has no public template declaration; retain its physical boundary.
        asm volatile("lea %[anchor],%%eax\n\tlea 0x4c(%%esi),%%edx\n\tpush %%edx\n\t"
            "mov %%edi,%%ecx\n\tcall " NFS_ASM_CODE(4312624)
            : "=&a"(found), "+S"(s)
            : "D"(owner), [anchor] "m"(frameAnchor)
            : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    }
    if ((found & 0xffu) != 0) {
        asm volatile("lea %[anchor],%%eax\n\tmov 0x4c(%%esi),%%ecx\n\t"
            "mov (%%ecx),%%eax\n\tlea 0x1c(%%esi),%%edx\n\tpush %%edx\n\tcall *0x34(%%eax)"
            : "+S"(s) : [anchor] "m"(frameAnchor)
            : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    } else {
        asm volatile("lea %[anchor],%%eax\n\tlea 0x1c(%%esi),%%eax\n\tpush %%eax\n\t"
            "call %P[normalize]\n\tfstp %%st(0)\n\tadd $4,%%esp"
            : "+S"(s) : [anchor] "m"(frameAnchor), [normalize] "i"(&math::UMath_Normalize)
            : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    }
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void VehiclePlacement::DrawFallbackPoint() {
    PlacementScratch* s = &scratch;
    const volatile unsigned frameAnchor = 0;
    // Disc output stays pending through all front-point publications and
    // returned-vector reads. X/Y products stay wide; Z rounds before its sum.
    asm volatile("lea %[anchor],%%eax\n\tflds 0x1c(%%esi)\n\tlea 0x78(%%esi),%%ecx\n\t"
        "fmuls %[forward]\n\tpush %%ecx\n\tfadds 0x28(%%esi)\n\tfstps 0x40(%%esi)\n\t"
        "flds 0x20(%%esi)\n\tfmuls %[forward]\n\tfadds 0x2c(%%esi)\n\tfstps 0x44(%%esi)\n\t"
        "flds 0x24(%%esi)\n\tfmuls %[forward]\n\tfadds 0x30(%%esi)\n\tfstps 0x48(%%esi)\n\t"
        "call %P[disc]\n\tmov (%%eax),%%edx\n\tmov 4(%%eax),%%ecx\n\tmov %%edx,0x28(%%esi)\n\t"
        "flds 0x28(%%esi)\n\tfmuls %[radius]\n\tmov 8(%%eax),%%edx\n\tmov %%ecx,0x2c(%%esi)\n\t"
        "flds 0x2c(%%esi)\n\tfmuls %[radius]\n\tmov %%edx,0x30(%%esi)\n\tflds 0x30(%%esi)\n\t"
        "add $4,%%esp\n\tfmuls %[radius]\n\tfstps 0x58(%%esi)\n\tflds 0x40(%%esi)\n\t"
        "fadd %%st(2),%%st\n\tfstps 0x50(%%esi)\n\tfadds 0x44(%%esi)\n\tfstps 0x54(%%esi)\n\t"
        "fstp %%st(0)\n\tflds 0x58(%%esi)\n\tfadds 0x48(%%esi)\n\tfstps 0x58(%%esi)"
        : "+S"(s)
        : [anchor] "m"(frameAnchor), [forward] "m"(Global<const volatile float>(NFS_AT(rdata_008908BC))),
          [radius] "m"(Global<const volatile float>(NFS_AT(rdata_008905FC))), [disc] "i"(&sim::SimulationRandom::DrawDiscPointEntry)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned VehiclePlacement::CheckFallback() {
    PlacementScratch* s = &scratch;
    const volatile unsigned frameAnchor = 0;
    unsigned raw;
    asm volatile("lea %[anchor],%%eax\n\tmov 0x38(%%esi),%%ecx\n\t"
        "push $1\n\tpush $0\n\tpush $0\n\tpush $0\n\tlea 0x11c(%%esi),%%eax\n\t"
        "push %%eax\n\tadd $0x48,%%ecx\n\tcall %P[check]"
        : "=&a"(raw), "+S"(s)
        : [anchor] "m"(frameAnchor), [check] "i"(&AISpawnManager_CheckSpawnPosition)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return raw;
}

void VehiclePlacement::FallbackPhase(void* payload) {
    auto& p = *static_cast<VehiclePlacement*>(payload);
    p.BeginNavigator(1);
    p.SeatNavigator(true);
    p.phaseAccepted = false;
    if (*reinterpret_cast<volatile unsigned char*>(&p.scratch.navigator.field_50) != 0 &&
        (p.CheckFallback() & 0xffu) != 0) {
        p.phaseAccepted = (p.PlaceNavigator() & 0xffu) != 0;
    }
}

bool VehiclePlacement::TryFallback() {
    void* other = Opaque(scratch.other);
    void* owner = TableOf<PursuitTable>(other).target(other);
    void* steering = ReadFallbackOrigin(owner);
    const float* heading = ::nfs::math::vectorConstants.zeroVector;
    if (steering != nullptr) {
        void* body = TableOf<ObjectTable>(steering).body(steering);
        heading = TableOf<PhysicsTable>(body).direction(body);
    }
    CompleteFallbackHeading(owner, ReadFallbackHeading(heading));
    DrawFallbackPoint();
    scratch.navigator.Initialize();
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            FallbackPhase(payload);
            // Normal teardown below owns the navigator; cleanup handles unwind.
            static_cast<VehiclePlacement*>(payload)->scratch.credit = -1;
        }, &UnwindNavigator, this);
    const bool accepted = phaseAccepted;
    reply = DestroyNavigator();
    return accepted;
}
}
