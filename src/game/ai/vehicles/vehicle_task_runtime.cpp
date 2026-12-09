#include "game/net/sessions/online_manager_storage.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using Object = void* NFS_THISCALL(void*);
using Raw = unsigned NFS_THISCALL(void*);
using Notify = void NFS_THISCALL(void*);
struct TaskInterfaceTable {
    unsigned char unk_00[8]; Object* state;
    unsigned char unk_0c[0x10]; Notify* refresh;
};
struct TaskHeadTable {
    unsigned char unk_00[0x28]; void NFS_THISCALL (*simulate)(void*, unsigned);
    unsigned char unk_2c[0x18]; void NFS_THISCALL (*step)(void*, unsigned);
};
struct TaskPeerTable { unsigned char unk_00[0x88]; Raw* active; };
struct TaskSourceTable {
    unsigned char unk_00[0x84]; unsigned NFS_THISCALL (*request)(void*, unsigned, unsigned);
    Raw* active;
};
struct AvoidableOwnerTable { unsigned char unk_00[0x54]; Object* body; };
struct AvoidableBodyTable {
    unsigned char unk_00[0x20]; const volatile unsigned* NFS_THISCALL (*position)(void*);
};
template<class T> const volatile T& Callbacks(void* object) {
    return **reinterpret_cast<const volatile T* const volatile*>(object);
}
unsigned RadiusStatus(const volatile float& radius, unsigned residue) {
    asm volatile("flds %[radius]\n\tfcomps %[zero]\n\tfnstsw %%ax"
                 : "+a"(residue)
                 : [radius] "m"(radius), [zero] "m"(NFS_OBJ(sharedFloatZero))
                 : "st", "cc", "memory");
    return residue;
}
static_assert(offsetof(TaskHeadTable, step) == 0x44);
static_assert(offsetof(TaskSourceTable, active) == 0x88);
}

int NFS_THISCALL AIVehicle::DefaultPriority(const AIVehicle*) {
    return -10;
}

void AIVehicle::SimulateTask(unsigned step) { SimulateTaskArgument(step); }
void AIVehicle::SimulateTaskArgument(const volatile unsigned& step) {
    void* const interface = driver::VehicleAI(this);
    void* const state = Callbacks<TaskInterfaceTable>(interface).state(interface);
    if ((Callbacks<TaskPeerTable>(state).active(state) & 0xffu) == 0) return;
    if (*reinterpret_cast<void* volatile*>(&simulationContext) == nullptr) return;
    const unsigned value = step;
    asm volatile("" : : : "memory");
    Callbacks<TaskHeadTable>(this).step(this, value);
}
bool AIVehicle::RefreshTaskPeer() {
    void* const interface = driver::VehicleAI(this);
    Callbacks<TaskInterfaceTable>(interface).refresh(interface);
    void* const state = Callbacks<TaskInterfaceTable>(interface).state(interface);
    return (Callbacks<TaskPeerTable>(state).active(state) & 0xffu) != 0;
}
unsigned AIVehicle::RequestTaskAmount(volatile unsigned& event) {
    unsigned reply;
    // The ST result rounds into the actual first incoming cell before its
    // raw word and the head's vptr are read for the next callback.
    asm volatile(
        "movl 0x34(%%esi), %%ecx\n\tmovl (%%ecx), %%edx\n\t"
        "call *0x8c(%%edx)\n\tfstps (%%edi)\n\tmovl (%%edi), %%edx\n\t"
        "movl (%%esi), %%eax\n\tmovl %%esi, %%ecx\n\tpushl %%edx\n\tcall *0x34(%%eax)"
        : "=a"(reply) : "S"(this), "D"(&event)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)", "st(3)",
          "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
unsigned AIVehicle::FinishTaskRequest() {
    unsigned reply;
    // Snapshot the fresh sink's vptr before the two zero words are pending.
    asm volatile("movl 0x34(%%esi), %%ecx\n\tmovl (%%ecx), %%eax\n\t"
                 "pushl $0\n\tpushl $0\n\tcall *0x84(%%eax)"
                 : "=a"(reply) : "S"(this)
                 : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
                   "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
unsigned AIVehicle::DispatchTaskArgument(volatile unsigned* arguments) {
    unsigned reply = arguments[0];
    if (reply != *reinterpret_cast<volatile unsigned*>(&taskEventId))
        return driver::ReplaceLowByte(reply, 0);
    reply = driver::ReplaceLowByte(reply, *reinterpret_cast<volatile unsigned char*>(&field_2d));
    if ((reply & 0xffu) != 0 || Global<volatile unsigned>(NFS_AT(onlineManagerStorage)) == 6)
        return driver::ReplaceLowByte(reply, 1);
    if (RefreshTaskPeer()) {
        const unsigned parameter = arguments[1];
        asm volatile("" : : : "memory");
        Callbacks<TaskHeadTable>(this).simulate(this, parameter);
    }
    void* const source = *reinterpret_cast<void* volatile*>(&field_34);
    reply = Callbacks<TaskSourceTable>(source).active(source);
    if (reply == 0) return driver::ReplaceLowByte(reply, 1);
    reply = RequestTaskAmount(arguments[0]);
    if ((reply & 0xffu) != 0) reply = FinishTaskRequest();
    return driver::ReplaceLowByte(reply, 1);
}
bool AIVehicle::AcceptTask(unsigned event, unsigned parameter) {
    volatile unsigned arguments[2] = {event, parameter};
    return (DispatchTaskArgument(arguments) & 0xffu) != 0;
}

void AIVehicle::StoreAvoidableRadius(void* body, const volatile float& radius,
                                     const volatile unsigned* arguments) {
    unsigned scratch;
    // Keep the doubled ST value wide through the late own-radius comparison;
    // the caller's radius pointer is read only at the final FSTP32 boundary.
    asm volatile(
        "movl (%%esi), %%edx\n\tmovl %%esi, %%ecx\n\tcall *0x2c(%%edx)\n\t"
        "fadd %%st, %%st(0)\n\tflds %[radius]\n\tfsts %[scratch]\n\t"
        "fcomp %%st(1)\n\tfnstsw %%ax\n\ttestb $0x41, %%ah\n\tjne 1f\n\t"
        "fstp %%st(0)\n\tflds %[scratch]\n\t"
        "1: movl 4(%%edi), %%eax\n\tfstps (%%eax)"
        : [scratch] "=m"(scratch)
        : "S"(body), "D"(arguments), [radius] "m"(radius)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
unsigned AIVehicle::PublishAvoidableArgument(const volatile unsigned* arguments, unsigned residue) {
    const auto& radius = *reinterpret_cast<volatile float*>(&avoidableRadius);
    unsigned reply = RadiusStatus(radius, residue);
    if ((reply & 0x4100u) != 0) return driver::ReplaceLowByte(reply, 0);
    void* const interface = driver::VehicleAI(this);
    void* const state = Callbacks<TaskInterfaceTable>(interface).state(interface);
    reply = Callbacks<TaskPeerTable>(state).active(state);
    if ((reply & 0xffu) == 0) return reply;
    void* const holder = *reinterpret_cast<void* volatile*>(&field_34);
    void* const body = Callbacks<AvoidableOwnerTable>(holder).body(holder);
    if (body == nullptr) return 0;
    StoreAvoidableRadius(body, radius, arguments);
    const volatile unsigned* const source = Callbacks<AvoidableBodyTable>(body).position(body);
    const unsigned x = source[0];
    auto* const output = reinterpret_cast<volatile unsigned*>(arguments[0]);
    output[0] = x;
    const unsigned y = source[1];
    output[1] = y;
    const unsigned z = source[2];
    output[2] = z;
    return driver::ReplaceLowByte(z, 1);
}
unsigned char AIVehicle::PublishAvoidable(unsigned* position, float* radius) {
    const volatile unsigned arguments[2] = {
        reinterpret_cast<unsigned>(position), reinterpret_cast<unsigned>(radius)};
    return static_cast<unsigned char>(PublishAvoidableArgument(arguments, 0));
}
struct VehicleRuntimeEntry {
    __attribute__((noipa)) static void Simulate(AIVehicle* vehicle, const volatile unsigned& step) {
        vehicle->SimulateTaskArgument(step);
    }
    __attribute__((noipa)) static unsigned Event(AIVehicle* vehicle, volatile unsigned* arguments) {
        return vehicle->DispatchTaskArgument(arguments);
    }
    __attribute__((noipa)) static unsigned Avoidable(AIVehicle* vehicle,
            const volatile unsigned* arguments, unsigned residue) {
        return vehicle->PublishAvoidableArgument(arguments, residue);
    }
};
__attribute__((naked)) void NFS_THISCALL OnTaskSimulate_4081e0(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P0\n\tleal 8(%%esp), %%esp\n\tret $4"
                 : : "i"(&VehicleRuntimeEntry::Simulate));
}
__attribute__((naked)) bool NFS_THISCALL AIVehicle_OnTask(void*, unsigned, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tsubl $8, %%ecx\n\t"
                 "pushl %%eax\n\tpushl %%ecx\n\tcall %P0\n\t"
                 "leal 8(%%esp), %%esp\n\tret $8" : : "i"(&VehicleRuntimeEntry::Event));
}
__attribute__((naked)) unsigned char NFS_THISCALL UpdateAvoidable_408240(void*, unsigned*, float*) {
    asm volatile("leal 4(%%esp), %%edx\n\tsubl $0x54, %%ecx\n\t"
                 "pushl %%eax\n\tpushl %%edx\n\tpushl %%ecx\n\tcall %P0\n\t"
                 "leal 12(%%esp), %%esp\n\tret $8" : : "i"(&VehicleRuntimeEntry::Avoidable));
}
}
NFS_BIND_CODE(0x00431ea0, nfs::ai::AIVehicle::DefaultPriority);
NFS_DIAGNOSTIC_CODE(0x00431ea0, nfs::ai::AIVehicle::DefaultPriority);
NFS_BIND_CODE(0x4081e0, nfs::ai::OnTaskSimulate_4081e0);
NFS_DIAGNOSTIC_CODE(0x4081e0, nfs::ai::OnTaskSimulate_4081e0);
NFS_BIND_CODE(0x408240, nfs::ai::UpdateAvoidable_408240);
NFS_DIAGNOSTIC_CODE(0x408240, nfs::ai::UpdateAvoidable_408240);
NFS_BIND_CODE(0x4082d0, nfs::ai::AIVehicle_OnTask);
NFS_DIAGNOSTIC_CODE(0x4082d0, nfs::ai::AIVehicle_OnTask);
