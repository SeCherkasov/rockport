#include "game/memory/pools/fast_memory.h"
#include "game/ai/pursuit/cop_manager_enforcement.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "game/math/legacy/rawmath.h"
#include "game/sim/clock.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai::cop {
namespace {
template<class Table> const volatile Table& ZoneTable(void* object) {
    return **reinterpret_cast<const volatile Table* const volatile*>(object);
}
struct GroundMeasurement { unsigned centre[3]; float squared; volatile unsigned anchor; };

__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool IsInsideZone(void* vehicle, const BreakerZone& zone) {
    GroundMeasurement frame;
    frame.anchor = 0;
    unsigned reply;
    // 42E9A2..42E9F4: capture all three raw centre words, publish X/Y,
    // capture the position table, then publish Z. dx/dz stay wide until
    // squared is rounded once; the root argument stays pending through
    // FCOMP radius, and FNSTSW follows the caller's ADD4.
    asm volatile("lea %[anchor],%%eax\n\t"
        "movl 8(%%edi),%%ecx\n\tmovl 12(%%edi),%%edx\n\tmovl 16(%%edi),%%eax\n\t"
        "movl %%ecx,(%%ebx)\n\tmovl %%edx,4(%%ebx)\n\tmovl (%%esi),%%edx\n\t"
        "movl %%esi,%%ecx\n\tmovl %%eax,8(%%ebx)\n\tcall *12(%%edx)\n\t"
        "flds 8(%%eax)\n\tfsubs 8(%%ebx)\n\tflds (%%eax)\n\tfsubs (%%ebx)\n\t"
        "fld %%st(0)\n\tfmul %%st(1),%%st\n\tfld %%st(2)\n\t"
        "fmul %%st(3),%%st\n\tfaddp %%st,%%st(1)\n\tfstps 12(%%ebx)\n\t"
        "movl 12(%%ebx),%%eax\n\tfstp %%st(0)\n\tpushl %%eax\n\tfstp %%st(0)\n\t"
        "call %P[root]\n\tfcomps 24(%%edi)\n\taddl $4,%%esp\n\t"
        "fnstsw %%ax\n\ttestb $5,%%ah\n\tsetnp %%al"
        : "=&a"(reply)
        : "b"(&frame), "S"(vehicle), "D"(&zone), [anchor] "m"(frame.anchor),
          [root] "i"(&math::SquareRootRaw)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return static_cast<unsigned char>(reply) != 0;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
bool IsExpired(const BreakerZone& zone) {
    const volatile unsigned anchor = 0;
    unsigned reply;
    // ElapsedSeconds returns ST0. Compare it directly, including unordered;
    // the C++ float declaration must not insert an extra F32 publication.
    asm volatile("lea %[anchor],%%eax\n\tcall %P[clock]\n\t"
        "fcomps 20(%%esi)\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tsete %%al"
        : "=&a"(reply)
        : "S"(&zone), [anchor] "m"(anchor),
          [clock] "i"(&sim::SimulationClock::ElapsedSeconds)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return static_cast<unsigned char>(reply) != 0;
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void UnlinkAndRelease(BreakerZone& zone) {
    const volatile unsigned anchor = 0;
    // The second link publication belongs inside the pending three-word
    // free packet (42EA64..42EA71). The first publication may alias either
    // of the second pair of link reads, so reload them explicitly.
    asm volatile("lea %[anchor],%%eax\n\tmovl 4(%%esi),%%eax\n\t"
        "movl (%%esi),%%ecx\n\tmovl %%ecx,(%%eax)\n\t"
        "movl (%%esi),%%edx\n\tmovl 4(%%esi),%%eax\n\t"
        "pushl $0\n\tpushl $0x1c\n\tpushl %%esi\n\tmovl %[pool],%%ecx\n\t"
        "movl %%eax,4(%%edx)\n\tcall " NFS_ASM_CODE(6095728)
        : : "S"(&zone), [anchor] "m"(anchor), [pool] "i"(NFS_AT(fastMemoryPool))
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace

static_assert(offsetof(AICopManager, breakerZones) + offsetof(CopRequestRing, head) == 0x78);
static_assert(offsetof(AICopManager, cachedVehicles) == 0xc8);
static_assert(offsetof(AICopManager, cachedVehicleCount) == 0xd0);
BreakerZoneRing& BreakerZonePass::Zones() {
    return reinterpret_cast<BreakerZoneRing&>(manager.breakerZones);
}
bool BreakerZonePass::MayProcess(void* vehicle) {
    if (ZoneTable<UpdateVehicleTable>(vehicle).out(vehicle) != 0) return false;
    if (ZoneTable<UpdateVehicleTable>(vehicle).ai(vehicle) == nullptr) return false;
    return stl::SortedFindValue8(Registry(vehicle), CodeAddress(0x004038e0u)) != nullptr;
}
void BreakerZonePass::StopInsideFirstZone(void* vehicle) {
    BreakerZone* const firstHead = Zones().head;
    BreakerZone* zone = firstHead->next;
    if (zone == firstHead) return;
    do {
        if (IsInsideZone(vehicle, *zone)) {
            void* const breaker = stl::SortedFindValue8(Registry(vehicle), CodeAddress(0x00405000u));
            if (breaker != nullptr) ZoneTable<BreakerTable>(breaker).stop(breaker);
            return;  // A matched zone consumes the car even without an interface.
        }
        zone = zone->next;
    } while (zone != Zones().head);
}
void BreakerZonePass::ExpireZones() {
    BreakerZone* const firstHead = Zones().head;
    BreakerZone* next = firstHead->next;
    if (next == firstHead) return;
    do {
        BreakerZone* const zone = next;
        next = zone->next;  // Capture before clock/free callbacks.
        if (IsExpired(*zone) && zone != Zones().head) {
            UnlinkAndRelease(*zone);
            Zones().count = Zones().count - 1u;
        }
    } while (next != Zones().head);
}
void BreakerZonePass::Run() {
    if (Zones().count == 0) return;
    const volatile AICopManager& view = manager;
    unsigned count = view.cachedVehicleCount;
    void** base = view.cachedVehicles;
    void* const volatile* cursor = base;
    auto end = reinterpret_cast<void**>(reinterpret_cast<unsigned>(base) + count * 4u);
    while (cursor != end) {
        void* const vehicle = *cursor;
        if (MayProcess(vehicle)) StopInsideFirstZone(vehicle);
        // Native holds the cursor but reads count before base every time.
        count = view.cachedVehicleCount;
        base = view.cachedVehicles;
        cursor = reinterpret_cast<void* const volatile*>(reinterpret_cast<unsigned>(cursor) + 4u);
        end = reinterpret_cast<void**>(reinterpret_cast<unsigned>(base) + count * 4u);
    }
    ExpireZones();
}
}  // namespace nfs::ai::cop

namespace nfs::ai {
void AICopManager::ApplyBreakerZones() { cop::BreakerZonePass(*this).Run(); }
void NFS_THISCALL ApplyBreakerZones_42e930(void* self) {
    static_cast<AICopManager*>(self)->ApplyBreakerZones();
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x0042e930, nfs::ai::ApplyBreakerZones_42e930);
NFS_DIAGNOSTIC_CODE(0x0042e930, nfs::ai::ApplyBreakerZones_42e930);
