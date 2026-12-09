#include "core/original_data/shared/shared_float_operands.h"
#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/world/roads/wroadnav.h"
#include "game/ai/pursuit/cop_manager_vehicle_placement.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/ai/pursuit/pursuit_support_settings.h"
#include "game/ai/spawn/spawn_candidates.h"
#include "game/sim/random.h"
#include "game/stl/algorithms/sortedmap.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep13 { void NFS_THISCALL Destructor_76e220(void*); }
namespace nfs::ai {
unsigned char NFS_THISCALL FindSpawnAhead_41eed0(void*, void*, float*, float*, unsigned);
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using RawWord = unsigned __attribute__((may_alias));
}
namespace cop {
VehiclePlacement::VehiclePlacement(AICopManager* self, PlacementArguments& words)
    : incoming(words) {
    // Do not zero native output/scratch storage, notably direction's upper bytes.
    const auto* game = static_cast<const unsigned char*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()));
    const unsigned mode = *reinterpret_cast<const volatile RawWord*>(game + 0x1960);
    asm volatile("" : : "r"(mode) : "memory");
    modeOne = mode == 1;
    heldVehicle = incoming.vehicle;
    heldVehicleTable = *reinterpret_cast<const VehicleTable* const*>(heldVehicle);
    asm volatile("" : "+r"(heldVehicleTable) : : "memory");
    scratch.manager = self;
    scratch.credit = -1;
}

void VehiclePlacement::CaptureVehicle() {
    heldBody = heldVehicleTable->ai(heldVehicle);
    scratch.bodyOrPosition = heldBody;
    sim::SimulationRandom::Shared().Next();
    heldPursuit = incoming.pursuit; // 430EB7: after the discarded random draw.
}

unsigned VehiclePlacement::Run(AICopManager* self, PlacementArguments& words) {
    VehiclePlacement placement(self, words);
    placement.CaptureVehicle();
    // 430EBE captures the table before clearing the shared accepted byte;
    // 430EC7 reads the target slot only after that publication.
    const PursuitTable* pursuitTable = &TableOf<PursuitTable>(placement.heldPursuit);
    asm volatile("" : "+r"(pursuitTable) : : "memory");
    placement.scratch.accepted = 0;
    asm volatile("" : : "r"(pursuitTable) : "memory");
    bool placed;
    if (pursuitTable->kind(placement.heldPursuit) == 2) {
        placed = placement.PlaceOnSelectedRoad();
    } else if (placement.modeOne) {
        placed = placement.PlaceAhead();
    } else {
        placement.CapturePursuitTarget();
        auto* game = reinterpret_cast<unsigned char*>(::nfs::attrib::GameplayManager::Current());
        const unsigned char skipRoute = *reinterpret_cast<volatile unsigned char*>(game + 0x2b4);
        placement.scratch.side = placement.ahead;
        placed = skipRoute == 0 && placement.TryRoute();
        if (!placed) placed = placement.TryFallback();
        if (placed) placement.CapturePlacedVehicle();
    }
    return placed ? placement.Finish() : placement.reply & 0xffffff00u;
}

void VehiclePlacement::CapturePursuitTarget() {
    subject = TableOf<PursuitTable>(heldPursuit).target(heldPursuit);
    void* holder = *reinterpret_cast<void* volatile*>(static_cast<unsigned char*>(subject) + 0x1c);
    driver = holder == nullptr ? nullptr : stl::SortedFindValue8(Registry(holder), CodeAddress(0x00403700u));
    // The native owner uses this interface even when the lookup returned null.
    driver = Opaque(driver);
    void* second = TableOf<DriverTable>(driver).pursuit(driver);
    scratch.other = second;
    ahead = second != nullptr && TableOf<PursuitTable>(second).kind(second) == 2;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool VehiclePlacement::PlaceOnSelectedRoad() {
    PlacementScratch* s = &scratch;
    const volatile unsigned frameAnchor = 0;
    unsigned raw;
    // The three output pointers are pending before the initial publications.
    asm volatile("lea %[anchor],%%eax\n\tlea 0x14(%%esi),%%ecx\n\tpush %%ecx\n\t"
        "mov 0x38(%%esi),%%ecx\n\tlea 0x3c(%%esi),%%edx\n\tpush %%edx\n\t"
        "lea 0x34(%%esi),%%eax\n\tpush %%eax\n\tadd $0x48,%%ecx\n\t"
        "movl $0,0x34(%%esi)\n\tmovb $0,0x3c(%%esi)\n\tmovl $0,0x14(%%esi)\n\t"
        "call %P[location]"
        : "=&a"(raw), "+S"(s)
        : [anchor] "m"(frameAnchor), [location] "i"(&GetSpawnLocation_42fa40)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    reply = raw;
    if ((raw & 0xffu) == 0) return false;
    void* found = stl::SortedFindValue8(Registry(heldBody), CodeAddress(0x004038e0u));
    reply = reinterpret_cast<unsigned>(found);
    if (found == nullptr) return false;
    void* body = heldBody;
    asm volatile("lea %[anchor],%%eax\n\tmov 0x14(%%esi),%%eax\n\t"
        "mov 0x3c(%%esi),%%ecx\n\tmov (%%edi),%%edx\n\tpush %%eax\n\t"
        "mov 0x34(%%esi),%%eax\n\tpush %%ecx\n\tpush %%eax\n\t"
        "mov %%edi,%%ecx\n\tcall *0x54(%%edx)"
        : "+S"(s), "+D"(body)
        : [anchor] "m"(frameAnchor)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return true;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool VehiclePlacement::PlaceAhead() {
    PlacementScratch* s = &scratch;
    void* pursuit = heldPursuit;
    const volatile unsigned frameAnchor = 0;
    unsigned raw;
    // The distance is rounded into the already pending physical fourth word.
    asm volatile("lea %[anchor],%%eax\n\tflds %[base]\n\tpush %%ecx\n\t"
        "fadds %[extra]\n\tlea 0x60(%%esi),%%ecx\n\tlea 0x6c(%%esi),%%edx\n\t"
        "fstps (%%esp)\n\tpush %%ecx\n\tmov 0x38(%%esi),%%ecx\n\t"
        "push %%edx\n\tpush %%edi\n\tcall %P[ahead]"
        : "=&a"(raw), "+S"(s), "+D"(pursuit)
        : [anchor] "m"(frameAnchor), [base] "m"(static_cast<const volatile float&>(cop::SupportSettings().baseSpawnDistance)),
          [extra] "m"(Global<const volatile float>(NFS_AT(sharedFloat80))),
          [ahead] "i"(&FindSpawnAhead_41eed0)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    reply = raw;
    if ((raw & 0xffu) == 0) return false;
    void* body = heldBody;
    asm volatile("lea %[anchor],%%eax\n\tmov (%%edi),%%eax\n\t"
        "lea 0x60(%%esi),%%ecx\n\tpush %%ecx\n\tlea 0x6c(%%esi),%%edx\n\t"
        "push %%edx\n\tmov %%edi,%%ecx\n\tcall *0x5c(%%eax)"
        : "=&a"(raw), "+S"(s), "+D"(body)
        : [anchor] "m"(frameAnchor)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    reply = raw;
    return (raw & 0xffu) != 0;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void VehiclePlacement::BeginNavigator(int credit) {
    PlacementScratch* s = &scratch;
    const volatile unsigned frameAnchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tpush $0\n\tlea 0x84(%%esi),%%ecx\n\t"
        "mov %%edi,0x374(%%esi)\n\tcall %P[path]"
        : "+S"(s)
        : "D"(credit), [anchor] "m"(frameAnchor), [path] "i"(&world::WRoadNav::SetPathPolicy)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

namespace {
template<bool Fallback>
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void SeatPlacementNavigator(PlacementScratch& scratch) {
    PlacementScratch* s = &scratch;
    const volatile unsigned frameAnchor = 0;
#define SEAT_PACKET \
    "lea %[anchor],%%eax\n\tmovb 0x13(%%esi),%%al\n\tpush $0\n\tpush $0\n\t" \
    "lea 0x1c(%%esi),%%edx\n\tpush %%edx\n\tlea %c[point](%%esi),%%ecx\n\t" \
    "push %%ecx\n\tlea 0x84(%%esi),%%ecx\n\t"
#define SEAT_TAIL "movb %%al,0xd7(%%esi)\n\tcall %P[init]"
#define SEAT_OPERANDS \
    : "+S"(s) : [anchor] "m"(frameAnchor), [point] "i"(Fallback ? 0x50 : 0x40), \
      [init] "i"(&::nfs::world::WRoadNav::InitializeAtPoint) \
    : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"
    if constexpr (Fallback) {
        asm volatile(SEAT_PACKET "movl $2,0xfc(%%esi)\n\t" SEAT_TAIL SEAT_OPERANDS);
    } else {
        asm volatile(SEAT_PACKET SEAT_TAIL SEAT_OPERANDS);
    }
#undef SEAT_OPERANDS
#undef SEAT_TAIL
#undef SEAT_PACKET
}
}
void VehiclePlacement::SeatNavigator(bool fallback) {
    if (fallback) SeatPlacementNavigator<true>(scratch);
    else SeatPlacementNavigator<false>(scratch);
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned VehiclePlacement::PlaceNavigator() {
    PlacementScratch* s = &scratch;
    const volatile unsigned frameAnchor = 0;
    unsigned raw;
    asm volatile("lea %[anchor],%%eax\n\tmov 0x14(%%esi),%%ecx\n\tmov (%%ecx),%%eax\n\t"
        "lea 0x84(%%esi),%%edx\n\tpush %%edx\n\tcall *0x58(%%eax)"
        : "=&a"(raw), "+S"(s) : [anchor] "m"(frameAnchor)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return raw;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned VehiclePlacement::DestroyNavigator() {
    PlacementScratch* s = &scratch;
    const volatile unsigned frameAnchor = 0;
    unsigned raw;
    asm volatile("lea %[anchor],%%eax\n\tmovl $-1,0x374(%%esi)\n\t"
        "lea 0x84(%%esi),%%ecx\n\tcall %P[destroy]"
        : "=&a"(raw), "+S"(s)
        : [anchor] "m"(frameAnchor), [destroy] "i"(&sweep13::Destructor_76e220)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return raw;
}
void VehiclePlacement::UnwindNavigator(void* payload) {
    auto& placement = *static_cast<VehiclePlacement*>(payload);
    if (placement.scratch.credit >= 0) placement.DestroyNavigator();
}
void VehiclePlacement::CapturePlacedVehicle() {
    heldVehicle = incoming.vehicle;
    heldBody = scratch.bodyOrPosition;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned VehiclePlacement::Finish() {
    TableOf<VehicleTable>(heldVehicle).reset(heldVehicle);
    TableOf<VehicleAITable>(heldBody).activate(heldBody);
    PlacementScratch* s = &scratch;
    void* pursuit = heldPursuit;
    void* vehicle = heldVehicle;
    const volatile unsigned frameAnchor = 0;
    unsigned raw;
    asm volatile("lea %[anchor],%%eax\n\tmov (%%edi),%%eax\n\tpush %%ebx\n\t"
        "mov %%edi,%%ecx\n\tcall *0x78(%%eax)\n\tmov 0x38(%%esi),%%eax\n\t"
        "incl 0x94(%%eax)\n\tmovb $1,%%al"
        : "=&a"(raw), "+S"(s), "+D"(pursuit), "+b"(vehicle)
        : [anchor] "m"(frameAnchor)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return raw;
}
}

unsigned AICopManager::PlaceVehicleInPursuitArgument(cop::PlacementArguments& arguments) {
    return cop::VehiclePlacement::Run(this, arguments);
}
bool AICopManager::PlaceVehicleInPursuit(void* pursuit, void* vehicle) {
    return (PlaceInPursuit_430e60(this, pursuit, vehicle) & 0xffu) != 0;
}
struct PlacementEntry {
    __attribute__((noipa)) static unsigned Run(AICopManager* self, cop::PlacementArguments& arguments) {
        return self->PlaceVehicleInPursuitArgument(arguments);
    }
};
__attribute__((naked, noipa)) unsigned NFS_THISCALL PlaceInPursuit_430e60(void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%edx\n\tpush %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&PlacementEntry::Run) : "memory");
}
}
NFS_BIND_CODE(0x00430e60, nfs::ai::PlaceInPursuit_430e60);
NFS_DIAGNOSTIC_CODE(0x00430e60, nfs::ai::PlaceInPursuit_430e60);
