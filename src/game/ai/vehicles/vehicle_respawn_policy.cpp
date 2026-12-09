#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
struct PhysicsInterfaceTable {
    unsigned char unk_00[8]; void* NFS_THISCALL (*state)(void*);
};
struct PhysicsStateTable {
    unsigned char unk_00[0x34]; void NFS_THISCALL (*select)(void*, unsigned);
    unsigned NFS_THISCALL (*kind)(void*);
};
template<class T> const volatile T& Callbacks(void* object) {
    return **reinterpret_cast<const volatile T* const volatile*>(object);
}
unsigned ElapsedStatus(const volatile float& elapsed, const float& threshold, unsigned residue) {
    asm volatile("flds %[elapsed]\n\tfcomps %[threshold]\n\tfnstsw %%ax"
                 : "+a"(residue)
                 : [elapsed] "m"(elapsed), [threshold] "m"(threshold)
                 : "st", "cc", "memory");
    return residue;
}
static_assert(offsetof(PhysicsStateTable, kind) == 0x38);
}
unsigned AIVehicle::RespawnDecision(unsigned char asked, unsigned residue) {
    auto& requested = *reinterpret_cast<volatile unsigned char*>(&field_b4);
    if (asked == 0) requested = 1;
    unsigned reply = driver::ReplaceLowByte(residue, requested);
    const auto& elapsed = *reinterpret_cast<volatile float*>(&respawnElapsed);
    if ((reply & 0xffu) != 0) {
        reply = ElapsedStatus(elapsed, NFS_OBJ(earlySharedFloatEight), reply);
        if ((reply & 0x4100u) == 0) return driver::ReplaceLowByte(reply, 1);
    }
    if (asked != 0) {
        // This is a second live read of the same elapsed cell.
        reply = ElapsedStatus(elapsed, NFS_OBJ(earlySharedFloatTen, .value), reply);
        if ((reply & 0x4100u) == 0) return driver::ReplaceLowByte(reply, 1);
    }
    return driver::ReplaceLowByte(reply, 0);
}
bool AIVehicle::CanRespawn(unsigned char asked) {
    return (RespawnDecision(asked, 0) & 0xffu) != 0;
}
void AIVehicle::EnableSimplePhysics() {
    void* const interface = driver::VehicleAI(this);
    void* const first = Callbacks<PhysicsInterfaceTable>(interface).state(interface);
    if (Callbacks<PhysicsStateTable>(first).kind(first) == 2) return;
    void* const again = Callbacks<PhysicsInterfaceTable>(interface).state(interface);
    Callbacks<PhysicsStateTable>(again).select(again, 2);
}
struct RespawnPolicyEntry {
    __attribute__((noipa)) static unsigned Decide(AIVehicle* vehicle, unsigned char asked,
                                                 unsigned residue) {
        return vehicle->RespawnDecision(asked, residue);
    }
};
__attribute__((naked)) bool NFS_THISCALL AIVehicle_CanRespawn(void*, unsigned char) {
    asm volatile("pushl %%eax\n\tmovzbl 8(%%esp), %%eax\n\t"
                 "subl $0x4c, %%ecx\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P0\n\tleal 12(%%esp), %%esp\n\tret $4"
                 : : "i"(&RespawnPolicyEntry::Decide));
}
void NFS_THISCALL AIVehicle_EnableSimplePhysics(void* interface) {
    reinterpret_cast<AIVehicle*>(static_cast<unsigned char*>(interface) - 0x4c)->EnableSimplePhysics();
}
}
NFS_BIND_CODE(0x408a20, nfs::ai::AIVehicle_CanRespawn);
NFS_DIAGNOSTIC_CODE(0x408a20, nfs::ai::AIVehicle_CanRespawn);
NFS_BIND_CODE(0x415e50, nfs::ai::AIVehicle_EnableSimplePhysics);
NFS_DIAGNOSTIC_CODE(0x415e50, nfs::ai::AIVehicle_EnableSimplePhysics);
