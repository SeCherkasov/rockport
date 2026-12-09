#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/vehicles/aivehicleworldcollision.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "game/math/legacy/rawmath.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"

namespace nfs::ai {
namespace {
// NFS_OBJ uses the same typed Global access path as the retired mixed-TU site.
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// Borrowed navigation/body prefixes only; neither view claims a complete object.
struct __attribute__((may_alias)) RoadNavigationContext {
    unsigned char unk00[0x50];
    volatile unsigned char enabled;
    unsigned char unk51[0x47];
    float position[3];
};
struct RoadNavigationBodyTable {
    void* unk00;
    const float* NFS_THISCALL (*position)(void*);
    const float* NFS_THISCALL (*velocity)(void*);
};
static_assert(offsetof(RoadNavigationContext, position) == 0x98);
static_assert(offsetof(RoadNavigationBodyTable, velocity) == 8);
static_assert(offsetof(AIVehicle, roadDirection) == 0x74);

// Keep each product wide until FSTP32. The two outgoing point arguments
// become pending during X, before Y/Z are rounded, as at 4150C4..4150F2.
__attribute__((naked, noipa)) unsigned ProjectRoadPoint(
    const float*, const float*, const float*, float*, AIVehicle*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5, -8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%edi\n\t.cfi_offset 7, -12\n\t"
        "movl 8(%%ebp), %%edi\n\tmovl 12(%%ebp), %%eax\n\t"
        "movl 20(%%ebp), %%edx\n\tandl $-16, %%esp\n\tsubl $8, %%esp\n\t"
        "flds (%%edi)\n\tfmuls %[scale]\n\tpushl 16(%%ebp)\n\t"
        "fadds (%%eax)\n\tpushl %%edx\n\tmovl 24(%%ebp), %%ecx\n\tfstps (%%edx)\n\t"
        "flds 4(%%edi)\n\tfmuls %[scale]\n\tfadds 4(%%eax)\n\tfstps 4(%%edx)\n\t"
        "flds 8(%%edi)\n\tfmuls %[scale]\n\tfadds 8(%%eax)\n\tfstps 8(%%edx)\n\t"
        "call %P[probe]\n\tmovl -4(%%ebp), %%edi\n\t.cfi_restore 7\n\t"
        "movl %%ebp, %%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4, 4\n\tret"
        : : [scale] "m"(NFS_OBJ(rdata_008910E4)),
            [probe] "i"(&AIVehicle_WorldCollision));
}

// Both destination arguments precede the first FSTP32. Normalise's accepted
// cdecl contract returns the destination in full EAX, with an empty x87 stack.
__attribute__((naked, noipa)) unsigned NormalizeRoadDirection(
    const float*, const float*, float*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5, -8\n\t"
        "movl %%esp, %%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "pushl %%esi\n\t.cfi_offset 6, -12\n\tpushl %%edi\n\t.cfi_offset 7, -16\n\t"
        "movl 8(%%ebp), %%esi\n\tmovl 12(%%ebp), %%eax\n\t"
        "movl 16(%%ebp), %%edi\n\tandl $-16, %%esp\n\tsubl $8, %%esp\n\t"
        "flds (%%esi)\n\tfsubs (%%eax)\n\tpushl %%edi\n\tpushl %%edi\n\tfstps (%%edi)\n\t"
        "flds 4(%%esi)\n\tfsubs 4(%%eax)\n\tfstps 4(%%edi)\n\t"
        "flds 8(%%esi)\n\tfsubs 8(%%eax)\n\tfstps 8(%%edi)\n\t"
        "call %P[normalize]\n\tmovl -8(%%ebp), %%edi\n\t.cfi_restore 7\n\t"
        "movl -4(%%ebp), %%esi\n\t.cfi_restore 6\n\t"
        "movl %%ebp, %%esp\n\tpopl %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4, 4\n\tret"
        : : [normalize] "i"(&math::NormaliseIntoGated));
}
}

unsigned AIVehicle::UpdateRoadNavigation() {
    void* const vehicleAI = reinterpret_cast<unsigned char*>(this) + 0x4c;
    auto* const context = static_cast<RoadNavigationContext*>(
        driver::TableOf<driver::RouteVehicleTable>(vehicleAI).navigation(vehicleAI));
    const unsigned char enabled = context->enabled;
    // MOV AL,[context+50] leaves the context pointer's upper 24 bits intact.
    if (enabled == 0) return reinterpret_cast<unsigned>(context) & 0xffffff00u;

    void* mover = bodyState;
    const float* const velocity =
        driver::TableOf<RoadNavigationBodyTable>(mover).velocity(mover);
    mover = bodyState;
    const float* const position =
        driver::TableOf<RoadNavigationBodyTable>(mover).position(mover);
    float ahead[3];
    const unsigned collision = ProjectRoadPoint(velocity, position,
        context->position, ahead, this);

    // 4150F7 captures D0 before the byte store; its table is read afterwards.
    mover = bodyState;
    asm volatile("" : "+r"(mover) : : "memory");
    *reinterpret_cast<volatile unsigned char*>(&field_80) =
        static_cast<unsigned char>(collision) == 0 ? 1 : 0;
    const float* const here =
        driver::TableOf<RoadNavigationBodyTable>(mover).position(mover);
    return NormalizeRoadDirection(context->position, here, roadDirection);
}

unsigned NFS_THISCALL AIVehicle::UpdateRoadNavigationEntry(AIVehicle* self) {
    return self->UpdateRoadNavigation();
}
}
NFS_BIND_CODE(0x00415080, nfs::ai::AIVehicle::UpdateRoadNavigationEntry);
NFS_DIAGNOSTIC_CODE(0x00415080, nfs::ai::AIVehicle::UpdateRoadNavigationEntry);
