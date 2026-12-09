#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/ai/pursuit/cop_manager_vehicle_placement.h"
#include "game/world/roads/road_network_publication.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/ai/spawn/spawn_manager.h"
#include "game/sim/random.h"
#include "platform/runtime_cleanup.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double LengthOf_410180(const float*);
void TurnAboutMiddle(float, const void*, void*);
}
namespace nfs::world {
void NFS_THISCALL WRoadNav_IncNavPosition(void*, float, const float*, float);
void NFS_THISCALL Reverse_77bac0(void*);
}
namespace nfs::ai::cop {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
// Both native side selections read the complete half-word, using a signed
// segment and a freshly loaded table base. Only the low-byte bits decide side.
unsigned SegmentSide(short segment) {
    unsigned flags;
    asm volatile("" : "+r"(segment) : : "memory");
    const auto* base = reinterpret_cast<const unsigned char*>(::nfs::world::VolatileRoadNetwork().segments);
    const unsigned address = reinterpret_cast<unsigned>(base) +
        static_cast<unsigned>(static_cast<int>(segment) * 0x16);
    const auto* record = reinterpret_cast<const unsigned char*>(address);
    asm volatile("movzwl 0xa(%[record]),%[flags]"
        : [flags] "=r"(flags) : [record] "r"(record) : "memory");
    return (~(flags >> 5) ^ (flags >> 1)) & 1u;
}
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void VehiclePlacement::ReadRouteVectors(const float* from) {
    PlacementScratch* s = &scratch;
    const auto* target = static_cast<const unsigned char*>(subject) + 0x10;
    const volatile unsigned frameAnchor = 0;
    // MOV copies stay interleaved with x87 F32 differences. The direction
    // pointer is already pending while Z is calculated and published.
    asm volatile("lea %[anchor],%%eax\n\tmov (%%edi),%%ecx\n\tmov %%ecx,0x40(%%esi)\n\t"
        "mov 4(%%edi),%%edx\n\tmov (%%ebx),%%ecx\n\tmov %%ecx,0x28(%%esi)\n\t"
        "flds 0x28(%%esi)\n\tfsubs 0x40(%%esi)\n\tmov %%edx,0x44(%%esi)\n\t"
        "mov 8(%%edi),%%eax\n\tmov 4(%%ebx),%%edx\n\tfstps 0x1c(%%esi)\n\t"
        "mov %%edx,0x2c(%%esi)\n\tflds 0x2c(%%esi)\n\tmov %%eax,0x48(%%esi)\n\t"
        "fsubs 0x44(%%esi)\n\tmov 8(%%ebx),%%eax\n\tmov %%eax,0x30(%%esi)\n\t"
        "lea 0x1c(%%esi),%%ecx\n\tfstps 0x20(%%esi)\n\tpush %%ecx\n\t"
        "flds 0x30(%%esi)\n\tfsubs 0x48(%%esi)\n\tfstps 0x24(%%esi)\n\t"
        "call %P[length]\n\tadd $4,%%esp\n\tfstps 0x5c(%%esi)"
        : "+S"(s)
        : "D"(from), "b"(target), [anchor] "m"(frameAnchor), [length] "i"(&math::LengthOf_410180)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void VehiclePlacement::TurnRouteHeading() {
    scratch.turnOrSegment = 0x3e2aaaabu;
    scratch.drawOrDirection = sim::SimulationRandom::Shared().Next();
    PlacementScratch* s = &scratch;
    const volatile unsigned frameAnchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tfildl 0x3c(%%esi)\n\tfmuls %[scale]\n\t"
        "fcomps %[half]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tjne 1f\n\t"
        "movl $0xbe2aaaab,0x34(%%esi)\n\t1:\n\tmov 0x34(%%esi),%%ecx\n\t"
        "lea 0x1c(%%esi),%%edx\n\tpush %%edx\n\tmov %%edx,%%eax\n\t"
        "push %%eax\n\tpush %%ecx\n\tcall %P[turn]\n\tadd $12,%%esp"
        : "+S"(s)
        : [anchor] "m"(frameAnchor), [scale] "m"(Global<const volatile float>(NFS_AT(sharedFixed16Unit))),
          [half] "m"(Global<const volatile float>(NFS_AT(earlySharedFloatHalf))), [turn] "i"(&math::TurnAboutMiddle)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void VehiclePlacement::AdvanceRoute() {
    PlacementScratch* s = &scratch;
    const volatile unsigned frameAnchor = 0;
    // Capture distance before side-bit manipulation; publish side with all
    // three physical arguments pending, exactly as 431118..431140.
    asm volatile("lea %[anchor],%%eax\n\tmovswl 0x112(%%esi),%%eax\n\t"
        "mov %[records],%%ecx\n\timul $0x16,%%eax,%%eax\n\tadd %%ecx,%%eax\n\t"
        "movw 0xa(%%eax),%%ax\n\tmov 0x5c(%%esi),%%ecx\n\tmovb %%al,%%dl\n\t"
        "shrb $5,%%dl\n\tnotb %%dl\n\tshrb $1,%%al\n\txorb %%al,%%dl\n\t"
        "push $0\n\tlea 0x1c(%%esi),%%eax\n\tpush %%eax\n\tandb $1,%%dl\n\t"
        "push %%ecx\n\tlea 0x84(%%esi),%%ecx\n\tmovb %%dl,0xd7(%%esi)\n\tcall %P[advance]"
        : "+S"(s)
        : [anchor] "m"(frameAnchor), [records] "m"(::nfs::world::PublishedRoadNetwork().segments),
          [advance] "i"(&world::WRoadNav_IncNavPosition)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned VehiclePlacement::CheckRoute() {
    PlacementScratch* s = &scratch;
    const volatile unsigned frameAnchor = 0;
    unsigned raw;
    // Read X/Z/Y before any output store, retain the five-word packet while
    // publishing spot Z, X and finally Y around the manager capture.
    asm volatile("lea %[anchor],%%eax\n\tmov 0x11c(%%esi),%%edx\n\t"
        "mov 0x124(%%esi),%%ecx\n\tmov 0x120(%%esi),%%eax\n\t"
        "push $1\n\tpush $0\n\tpush $0\n\tmov %%ecx,0x58(%%esi)\n\t"
        "mov 0x38(%%esi),%%ecx\n\tmov %%edx,0x50(%%esi)\n\tpush $0\n\t"
        "lea 0x50(%%esi),%%edx\n\tpush %%edx\n\tadd $0x48,%%ecx\n\t"
        "mov %%eax,0x54(%%esi)\n\tcall %P[check]"
        : "=&a"(raw), "+S"(s)
        : [anchor] "m"(frameAnchor), [check] "i"(&AISpawnManager_CheckSpawnPosition)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return raw;
}

void VehiclePlacement::RoutePhase(void* payload) {
    auto& p = *static_cast<VehiclePlacement*>(payload);
    p.BeginNavigator(0);
    const bool chooseSide = !p.ahead;
    asm volatile("" : : "r"(chooseSide) : "memory");
    p.scratch.navigator.navigationMode = 2;
    if (chooseSide) {
        auto* road = static_cast<world::WRoadNav*>(TableOf<DriverTable>(p.driver).road(p.driver));
        p.scratch.side = road != nullptr && SegmentSide(road->segmentIndex) != 0;
    }
    p.SeatNavigator(false);
    if (*reinterpret_cast<volatile unsigned char*>(&p.scratch.navigator.field_50) != 0) {
        p.AdvanceRoute();
        if ((p.CheckRoute() & 0xffu) != 0) {
            world::Reverse_77bac0(&p.scratch.navigator);
            const unsigned placed = p.PlaceNavigator();
            if ((placed & 0xffu) != 0) {
                p.phaseAccepted = true;
                return;
            }
        }
    }
    // Native reloads the shared accepted byte on every failed route path.
    p.phaseAccepted = p.scratch.accepted != 0;
}

bool VehiclePlacement::TryRoute() {
    const float* from = TableOf<DriverTable>(driver).position(driver);
    ReadRouteVectors(from);
    TurnRouteHeading();
    scratch.navigator.Initialize(); // constructor itself earns no own credit
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            RoutePhase(payload);
            // Normal teardown below owns the navigator; cleanup handles unwind.
            static_cast<VehiclePlacement*>(payload)->scratch.credit = -1;
        }, &UnwindNavigator, this);
    const bool accepted = phaseAccepted;
    reply = DestroyNavigator();
    return accepted;
}
}
