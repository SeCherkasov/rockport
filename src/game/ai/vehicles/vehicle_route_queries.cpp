#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "game/math/legacy/rawmath.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
long double SelectLookAhead(void* body, const float* dimensions) {
    long double result;
    unsigned rounded;
    // The size sum rounds for selection; its comparison and the speed stay wide.
    asm volatile(
        "movl %%eax, %%ecx\n\tmovl (%%eax), %%edx\n\tcall *0x30(%%edx)\n\t"
        "fmuls %[scale]\n\tflds 8(%%esi)\n\tfadds %[extra]\n\tfsts %[rounded]\n\t"
        "fcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\tjnz 1f\n\t"
        "fstp %%st(0)\n\tflds %[rounded]\n1:\n\t"
        "flds %[limit]\n\tfcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\tjp 2f\n\t"
        "fstp %%st(0)\n\tflds %[limit]\n2:"
        : "=t"(result), [rounded] "=m"(rounded), "+a"(body)
        : "S"(dimensions), [scale] "m"(Global<const float>(NFS_AT(earlySharedFloatHalf))),
          [extra] "m"(Global<const float>(NFS_AT(rdata_00890DB0))),
          [limit] "m"(Global<const float>(NFS_AT(earlySharedFloatFifteen)))
        : "ecx", "edx", "cc", "memory", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return result;
}
long double ProjectRoundedOffset(const float* point, const float* origin,
                                const float* direction) {
    long double result;
    unsigned rounded[3];
    // Native41577F/41581C snapshots Y/Z raw, then rounds Z/X/Y before Z/Y/X dot.
    asm volatile(
        "flds (%%esi)\n\tfsubs (%%edi)\n\tmovl 4(%%esi), %%eax\n\t"
        "movl 8(%%esi), %%edx\n\tmovl %%eax, %[y]\n\tflds %[y]\n\t"
        "fsubs 4(%%edi)\n\tmovl %%edx, %[z]\n\tflds %[z]\n\tfsubs 8(%%edi)\n\t"
        "fstps %[z]\n\tfxch %%st(1)\n\tfstps %[x]\n\tfstps %[y]\n\t"
        "flds 8(%%ebx)\n\tfmuls %[z]\n\tflds 4(%%ebx)\n\tfmuls %[y]\n\t"
        "faddp %%st, %%st(1)\n\tflds (%%ebx)\n\tfmuls %[x]\n\tfaddp %%st, %%st(1)"
        : "=t"(result), [x] "=m"(rounded[0]), [y] "=m"(rounded[1]), [z] "=m"(rounded[2])
        : "S"(point), "D"(origin), "b"(direction)
        : "eax", "edx", "memory", "st(1)", "st(2)");
    return result;
}
}
struct AIVehicle::PathDistance {
    world::WRoadNav* navigation;
    const float* position;
    volatile unsigned remaining;
    bool useNavigation;
};
void* AIVehicle::RouteBody() {
    void* const vehicle = driver::VehicleAI(this);
    void* const owner = driver::TableOf<driver::RouteVehicleTable>(vehicle).owner(vehicle);
    return driver::TableOf<driver::RouteOwnerTable>(owner).body(owner);
}
long double AIVehicle::GetLookAhead() {
    void* const body = RouteBody();
    float dimensions[3];
    driver::TableOf<driver::RouteBodyTable>(body).dimensions(body, dimensions);
    return SelectLookAhead(body, dimensions);
}
void AIVehicle::GatherPathDistance(PathDistance& operation) {
    void* const vehicle = driver::VehicleAI(this);
    operation.navigation = static_cast<world::WRoadNav*>(
        driver::TableOf<driver::RouteVehicleTable>(vehicle).navigation(vehicle));
    if (operation.navigation == nullptr) return;
    void* const body = RouteBody();
    operation.position = driver::TableOf<driver::RouteBodyTable>(body).position(body);
    const long double distance = operation.navigation->GetPathDistanceRemaining();
    bool useNavigation;
    // The DWORD snapshot is kept even when FUCOMPP sees an unrounded value.
    asm volatile("fsts %[word]\n\tflds %[zero]\n\tfucompp\n\t"
                 "fnstsw %%ax\n\ttestb $0x44, %%ah"
                 : [word] "=m"(operation.remaining), "=@ccp"(useNavigation)
                 : "t"(distance), [zero] "m"(Global<const float>(NFS_AT(sharedFloatZero)))
                 : "eax", "cc", "memory", "st");
    operation.useNavigation = useNavigation;
}
long double AIVehicle::ProjectPathDistance(PathDistance& operation) {
    float direction[3];
    if (operation.useNavigation) {
        auto& nav = *operation.navigation;
        math::NormaliseIntoGated(&nav.field_bc, direction);
        const long double projected = ProjectRoundedOffset(nav.position, operation.position, direction);
        return projected + driver::Wide(driver::Float(operation.remaining));
    }
    void* const vehicle = driver::VehicleAI(this);
    void* const target = driver::TableOf<driver::RouteVehicleTable>(vehicle).target(vehicle);
    if (driver::Cell<volatile unsigned char>(target, 0x2c) == 0)
        return driver::Wide(driver::Float(operation.remaining));
    const auto* point = reinterpret_cast<const float*>(static_cast<unsigned char*>(target) + 0x10);
    if (!operation.navigation->IsPointInCookieTrail(point, 30.0f))
        return driver::Wide(driver::Float(operation.remaining));
    math::NormaliseIntoGated(reinterpret_cast<const float*>(static_cast<unsigned char*>(target) + 0x20), direction);
    const long double projected = ProjectRoundedOffset(point, operation.position, direction);
    return projected < 0.0L ? 0.0L : projected;
}
long double AIVehicle::GetPathDistanceRemaining() {
    PathDistance operation;
    operation.remaining = 0;
    GatherPathDistance(operation);
    if (operation.navigation == nullptr) return 0.0L;
    return ProjectPathDistance(operation);
}
long double NFS_THISCALL GetLookAhead_4087a0(void* self) {
    return reinterpret_cast<AIVehicle*>(static_cast<unsigned char*>(self) - 0x4c)->GetLookAhead();
}
long double NFS_THISCALL GetPathDistanceRemaining_4156f0(void* self) {
    return reinterpret_cast<AIVehicle*>(static_cast<unsigned char*>(self) - 0x4c)->GetPathDistanceRemaining();
}
}
NFS_BIND_CODE(0x004087a0, nfs::ai::GetLookAhead_4087a0);
NFS_DIAGNOSTIC_CODE(0x004087a0, nfs::ai::GetLookAhead_4087a0);
NFS_BIND_CODE(0x004156f0, nfs::ai::GetPathDistanceRemaining_4156f0);
NFS_DIAGNOSTIC_CODE(0x004156f0, nfs::ai::GetPathDistanceRemaining_4156f0);
