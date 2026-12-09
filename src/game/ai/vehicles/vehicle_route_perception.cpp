#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/world/collision/wcollisionmgr.h"
#include "game/math/vectors/vector_constants.h"
#include "game/world/roads/road_network_publication.h"
#include "game/ai/navigation/vehicle_road_navigation.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "game/math/legacy/rawmath.h"
#include "game/sim/clock.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::world {
void* NFS_THISCALL Construct_4048c0(void*);
}
namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using ClockValue = long double();
long double CurrentTime() {
    // This consumer uses the native ST return before any binary32 store.
    return Named<ClockValue>(reinterpret_cast<ClockValue*>(&sim::SimulationClock::ElapsedSeconds))();
}
void CopyLookAheadNavigation(world::WRoadNav* nav, void* vehicle,
                            const volatile driver::RouteVehicleTable* callbacks) {
    // The zero word is pending through roadB4 and consumed by InitFromOther.
    asm volatile("pushl $0\n\tmovl %%esi, %%ecx\n\tcall *0xb4(%%eax)\n\t"
                 "pushl %%eax\n\tmovl %%edi, %%ecx\n\tcall " NFS_ASM_CODE(7829088)
                 : "+a"(callbacks)
                 : "S"(vehicle), "D"(nav)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void ProjectAvoidanceEndpoint(float* segment, const float* corner,
                              const float* direction, const float* position,
                              long double length) {
    unsigned copied[3];
    // Native415AC2 keeps X wide through the Y/Z DWORD stores. Its raw corner
    // copy is interleaved with the live position reads, rather than a memcpy.
    asm volatile(
        "flds (%%esi)\n\tfmul %%st(1), %%st\n\tmovl %[corner], %%ecx\n\t"
        "movl 4(%%ecx), %%eax\n\tmovl %%eax, %[y]\n\t"
        "movl (%%ecx), %%eax\n\tmovl %%eax, %[x]\n\t"
        "movl 8(%%ecx), %%eax\n\tmovl %%eax, %[z]\n\tfadds (%%ebx)\n\t"
        "flds 4(%%esi)\n\tfmul %%st(2), %%st\n\t"
        "movl %[y], %%eax\n\tmovl %%eax, 4(%%edi)\n\t"
        "movl %[x], %%eax\n\tmovl %%eax, (%%edi)\n\tfadds 4(%%ebx)\n\t"
        "movl %[z], %%eax\n\tmovl %%eax, 8(%%edi)\n\t"
        "movl $0x3f800000, 12(%%edi)\n\tfstps 20(%%edi)\n\t"
        "flds 8(%%esi)\n\tfmul %%st(2), %%st\n\tfadds 8(%%ebx)\n\t"
        "fstps 24(%%edi)\n\tmovl $0x3f800000, 28(%%edi)\n\t"
        "fstps 16(%%edi)\n\tfstp %%st(0)"
        : [x] "=m"(copied[0]), [y] "=m"(copied[1]), [z] "=m"(copied[2])
        : "t"(length), "D"(segment), "S"(direction), "b"(position), [corner] "m"(corner)
        : "eax", "ecx", "memory", "st", "st(1)", "st(2)");
}
}
struct AIVehicle::AvoidanceProbe {
    const volatile unsigned* arguments;
    void* body;
    const float* position;
    float forward[3];
    float right[3];
    float dimensions[3];
    float direction[3];
    float corner[3];
    float segment[8];
    alignas(4) unsigned char collision[0x58];
    volatile float side;
    bool found;
};
void AIVehicle::GatherAvoidanceProbe(AvoidanceProbe& operation) {
    operation.body = RouteBody();
    void* const body = operation.body;
    operation.position = driver::TableOf<driver::RouteBodyTable>(body).position(body);
    driver::TableOf<driver::RouteBodyTable>(body).forward(body, operation.forward);
    driver::TableOf<driver::RouteBodyTable>(body).right(body, operation.right);
    driver::TableOf<driver::RouteBodyTable>(body).dimensions(body, operation.dimensions);
    // Native reads the incoming output-pointer cells only after these callbacks.
    unsigned word = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    auto* const left = reinterpret_cast<volatile unsigned*>(operation.arguments[1]);
    left[0] = word;
    word = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    left[1] = word;
    word = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    auto* const right = reinterpret_cast<volatile unsigned*>(operation.arguments[2]);
    left[2] = word;
    word = ::nfs::math::vectorConstants.ReadZeroVectorBits(0);
    right[0] = word;
    word = ::nfs::math::vectorConstants.ReadZeroVectorBits(1);
    right[1] = word;
    word = ::nfs::math::vectorConstants.ReadZeroVectorBits(2);
    right[2] = word;
    operation.side = -1.0f;
    operation.found = false;
}
void AIVehicle::BuildAvoidanceSegment(AvoidanceProbe& operation) {
    const long double sideX = driver::Wide(operation.right[0]) * operation.side;
    const long double sideY = driver::Wide(operation.right[1]) * operation.side;
    const float sideZ = driver::Round(driver::Wide(operation.right[2]) * operation.side);
    const float cornerX = driver::Round(sideX * operation.dimensions[0] + operation.position[0]);
    const long double cornerY = sideY * operation.dimensions[0] + operation.position[1];
    const long double cornerZ = driver::Wide(sideZ) * operation.dimensions[0] + operation.position[2];
    operation.corner[0] = driver::Round(driver::Wide(operation.forward[0]) * operation.dimensions[2] + cornerX);
    operation.corner[1] = driver::Round(driver::Wide(operation.forward[1]) * operation.dimensions[2] + cornerY);
    operation.corner[2] = driver::Round(driver::Wide(operation.forward[2]) * operation.dimensions[2] + cornerZ);
    const long double quarter = driver::Wide(operation.side) * NFS_OBJ(sharedFloatQuarter);
    const float turnY = driver::Round(driver::Wide(operation.right[1]) * quarter);
    const float turnZ = driver::Round(driver::Wide(operation.right[2]) * quarter);
    operation.direction[0] = driver::Round(operation.forward[0] + driver::Wide(operation.right[0]) * quarter);
    operation.direction[1] = driver::Round(driver::Wide(operation.forward[1]) + turnY);
    operation.direction[2] = driver::Round(driver::Wide(operation.forward[2]) + turnZ);
    math::NormaliseIntoGated(operation.direction, operation.direction);

    void* const body = operation.body;
    const long double minimum = driver::TableOf<driver::RouteBodyTable>(body).speed(body) +
                                NFS_OBJ(earlySharedFloat2p5);
    const volatile auto& extentCallbacks = driver::TableOf<driver::RouteBodyTable>(body);
    asm volatile("" : : "r"(&extentCallbacks) : "memory");
    volatile float least = driver::Round(minimum);
    asm volatile("" : : : "memory");
    const long double scaledExtent = extentCallbacks.extent(body) * NFS_OBJ(sharedFloatQuarter);
    const volatile auto& speedCallbacks = driver::TableOf<driver::RouteBodyTable>(body);
    asm volatile("" : : "r"(&speedCallbacks) : "memory");
    volatile float extra = driver::Round(scaledExtent);
    asm volatile("" : : : "memory");
    long double length = speedCallbacks.speed(body) + driver::Wide(extra);
    if (!(length > least)) length = least;
    ProjectAvoidanceEndpoint(operation.segment, operation.corner, operation.direction,
                             operation.position, length);
}
bool AIVehicle::TraceAvoidanceSegment(AvoidanceProbe& operation) {
    world::Construct_4048c0(operation.collision);
    unsigned manager[2] = {0, 3};
    return world::WCollisionMgr::CheckSegment(manager, operation.segment, operation.collision, 2) != 0;
}
void AIVehicle::PublishAvoidanceNormal(AvoidanceProbe& operation) {
    operation.found = true;
    const unsigned side = operation.side < NFS_OBJ(sharedFloatZero) ? 1 : 2;
    // Keep X/Y snapshots ahead of the first output store if it aliases the info.
    const unsigned x = driver::Cell<volatile unsigned>(operation.collision, 0x10);
    auto* const output = reinterpret_cast<volatile unsigned*>(operation.arguments[side]);
    const unsigned y = driver::Cell<volatile unsigned>(operation.collision, 0x14);
    output[0] = x;
    const unsigned z = driver::Cell<volatile unsigned>(operation.collision, 0x18);
    output[1] = y;
    output[2] = z;
}
unsigned char AIVehicle::GetAvoidanceInfoArgument(const volatile unsigned* arguments) {
    void* const gate = driver::Cell<void* volatile>(this, 0xd4);
    if (gate != nullptr && driver::TableOf<driver::GearTable>(gate).reversing(gate) != 0) return 0;
    AvoidanceProbe operation;
    operation.arguments = arguments;
    GatherAvoidanceProbe(operation);
    bool again;
    do {
        BuildAvoidanceSegment(operation);
        if (TraceAvoidanceSegment(operation)) PublishAvoidanceNormal(operation);
        // FST stores the next side, while the loop gate compares the wide sum.
        asm volatile("flds %[side]\n\tfadds %[step]\n\tfsts %[side]\n\tfcomps %[one]\n\t"
                     "fnstsw %%ax\n\ttestb $0x41, %%ah"
                     : [side] "+m"(operation.side), "=@ccnp"(again)
                     : [step] "m"(Global<const float>(NFS_AT(earlySharedFloatTwo))),
                       [one] "m"(Global<const float>(NFS_AT(sharedUnitAndBaseInterface)))
                     : "eax", "cc", "memory", "st");
    } while (again);
    return operation.found ? 1 : 0;
}
unsigned char AIVehicle::GetAvoidanceInfo(unsigned unusedWord, unsigned* left, unsigned* right) {
    volatile unsigned words[3] = {unusedWord, reinterpret_cast<unsigned>(left), reinterpret_cast<unsigned>(right)};
    return GetAvoidanceInfoArgument(words);
}
struct AIVehicle::LookAheadProbe {
    AIVehicle* vehicle;
    world::WRoadNav navigation;
    bool agreed;
    volatile bool constructed;
};
bool AIVehicle::LookAheadDue() {
    VehicleRoadNavigation(*this).Update();
    const long double since = CurrentTime() - driver::Wide(driver::Cell<volatile float>(this, 0x114));
    return since > NFS_OBJ(rdata_00890694, .field_00);
}
void AIVehicle::ConfigureLookAhead(LookAheadProbe& operation) {
    auto& nav = operation.navigation;
    nav.field_51 = operation.agreed && Global<volatile unsigned char>(NFS_AT(bss_009B3829)) != 0 ? 1 : 0;
    nav.laneType = 3;
    unsigned char same = 0;
    if (!operation.agreed) {
        const int segment = driver::Cell<volatile short>(this, 0x1ce);
        const unsigned address = ::nfs::world::VolatileRoadNetwork().segments +
                                 static_cast<unsigned>(segment) * 0x16u;
        const unsigned short flags = *reinterpret_cast<const volatile unsigned short*>(address + 0xa);
        same = (((~(flags >> 5)) ^ (flags >> 1)) & 1) != 0 ? 1 : 0;
    }
    nav.field_53 = same;
    world::WRoadNav::SetPathPolicy(&nav, 0);
}
void AIVehicle::AdvanceLookAhead(LookAheadProbe& operation) {
    auto& nav = operation.navigation;
    driver::Cell<volatile float>(this, 0x114) = driver::Round(CurrentTime());
    // Native adjacent speed/velocity/square cells remain live through callbacks.
    struct VelocitySample { volatile unsigned scale; float velocity[3]; volatile unsigned square; } sample;
    static_assert(offsetof(VelocitySample, velocity) == 4);
    static_assert(offsetof(VelocitySample, square) == 16 && sizeof(VelocitySample) == 20);
    void* const pilot = driver::Cell<void* volatile>(this, 0xbc);
    sample.scale = 0x40f9999a;
    using Pilot = driver::Flag;
    struct PilotTable { unsigned char unk_00[0x124]; Pilot* slow; };
    if (pilot != nullptr && driver::TableOf<PilotTable>(pilot).slow(pilot) != 0) sample.scale = 0x4047ae15;
    void* const vehicle = driver::VehicleAI(this);
    void* const owner = driver::TableOf<driver::RouteVehicleTable>(vehicle).owner(vehicle);
    driver::TableOf<driver::RouteOwnerTable>(owner).velocity(owner, sample.velocity);
    asm volatile("flds 8(%%eax)\n\tfmuls 8(%%eax)\n\tflds 4(%%eax)\n\tfmuls 4(%%eax)\n\t"
                 "faddp %%st, %%st(1)\n\tflds (%%eax)\n\tfmuls (%%eax)\n\t"
                 "faddp %%st, %%st(1)\n\tfstps %[square]"
                 : [square] "=m"(sample.square)
                 : "a"(sample.velocity)
                 : "memory", "st", "st(1)");
    using RootWord = long double(unsigned);
    const long double root = Named<RootWord>(reinterpret_cast<RootWord*>(&math::SquareRootRaw))(sample.square);
    const long double reach = root * driver::Wide(driver::Float(sample.scale)) + NFS_OBJ(earlySharedFloatEight);
    const unsigned distance = NFS_OBJ(sharedFloat500) < reach
        ? 0x43fa0000u : driver::RoundedWord(reach);
    nav.Advance(distance, ::nfs::math::vectorConstants.zeroVector, 0);
    const unsigned x = driver::Cell<volatile unsigned>(&nav, 0x98);
    const unsigned y = driver::Cell<volatile unsigned>(&nav, 0x9c);
    driver::Cell<volatile unsigned>(this, 0x118) = x;
    const unsigned z = driver::Cell<volatile unsigned>(&nav, 0xa0);
    driver::Cell<volatile unsigned>(this, 0x11c) = y;
    driver::Cell<volatile unsigned>(this, 0x120) = z;
}
void AIVehicle::DestroyLookAhead(void* payload) {
    auto& operation = *static_cast<LookAheadProbe*>(payload);
    if (operation.constructed) {
        operation.constructed = false;
        operation.navigation.Destroy();
    }
}
void AIVehicle::RunLookAhead(void* payload) {
    auto& operation = *static_cast<LookAheadProbe*>(payload);
    auto& owner = *operation.vehicle;
    auto& nav = operation.navigation;
    nav.Initialize();
    void* const vehicle = driver::VehicleAI(&owner);
    const volatile auto& callbacks = driver::TableOf<driver::RouteVehicleTable>(vehicle);
    asm volatile("" : : "r"(&callbacks) : "memory");
    operation.constructed = true;
    CopyLookAheadNavigation(&nav, vehicle, &callbacks);
    owner.ConfigureLookAhead(operation);
    const unsigned char valid = driver::Cell<volatile unsigned char>(&nav, 0x50);
    asm volatile("" : : : "memory");
    nav.navigationMode = 2;
    asm volatile("" : : : "memory");
    if (valid != 0) owner.AdvanceLookAhead(operation);
    operation.constructed = false;
    nav.Destroy();
}
void* AIVehicle::UpdateLookAhead() {
    if (LookAheadDue()) {
        LookAheadProbe operation;
        operation.vehicle = this;
        void* const owner = driver::Cell<void* volatile>(this, 0x34);
        void* const registry = driver::Cell<void* volatile>(owner, 4);
        void* const pilot = stl::SortedFindValue8(registry, CodeAddress(0x004037e0));
        operation.agreed = pilot != nullptr && driver::TableOf<driver::RefereeTable>(pilot).suspended(pilot) != 0;
        operation.constructed = false;
        platform::RunWithRuntimeCleanup(RunLookAhead, DestroyLookAhead, &operation);
    }
    return static_cast<unsigned char*>(driver::VehicleAI(this)) + 0xcc;
}
struct RoutePerceptionEntry {
    __attribute__((noipa)) static unsigned char Avoidance(AIVehicle* vehicle, const volatile unsigned* arguments) {
        return vehicle->GetAvoidanceInfoArgument(arguments);
    }
};
__attribute__((naked)) unsigned char NFS_THISCALL AvoidanceInfo_4158f0(void*, unsigned, unsigned*, unsigned*) {
    asm volatile("subl $0x4c, %%ecx\n\tleal 4(%%esp), %%eax\n\t"
                 "pushl %%eax\n\tpushl %%ecx\n\tcall %P0\n\t"
                 "leal 8(%%esp), %%esp\n\tret $12" : : "i"(&RoutePerceptionEntry::Avoidance));
}
void* NFS_THISCALL UpdateLookAhead_442af0(void* self) {
    return reinterpret_cast<AIVehicle*>(static_cast<unsigned char*>(self) - 0x4c)->UpdateLookAhead();
}
}
NFS_BIND_CODE(0x004158f0, nfs::ai::AvoidanceInfo_4158f0);
NFS_DIAGNOSTIC_CODE(0x004158f0, nfs::ai::AvoidanceInfo_4158f0);
NFS_BIND_CODE(0x00442af0, nfs::ai::UpdateLookAhead_442af0);
NFS_DIAGNOSTIC_CODE(0x00442af0, nfs::ai::UpdateLookAhead_442af0);
