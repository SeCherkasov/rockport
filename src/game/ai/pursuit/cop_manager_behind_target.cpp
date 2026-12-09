#include "core/original_data/shared/shared_float_operands.h"
#include "game/sim/interface_index_storage.h"
#include "game/ai/pursuit/cop_manager_queued_deployment.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::ai::cop {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class Table> const volatile Table& DeploymentTable(void* object) {
    return **reinterpret_cast<const volatile Table* const volatile*>(object);
}
using RawWord = unsigned __attribute__((may_alias));
void* ReadFirstPlayer() {
    if (Global<const volatile unsigned>(NFS_ADDR(Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)))) != 0) {
        auto* const list = Global<void* const volatile* const volatile>(NFS_ADDR(Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset))));
        return *list;
    }
    return ::nfs::Opaque<void*>(nullptr);
}
void* ReadPlayerBody() {
    void* const player = ReadFirstPlayer();
    void* const face = DeploymentTable<ObjectTable>(player).object(player);
    return DeploymentTable<ObjectTable>(face).body(face);
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ReadDirection(void* body, float* output) {
    const volatile unsigned anchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tmov (%%esi),%%edx\n\tpush %%edi\n\t"
        "mov %%esi,%%ecx\n\tcall *0x34(%%edx)"
        : : "S"(body), "D"(output), [anchor] "m"(anchor)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
// Native holds the vehicle table between X's product and FADD. Both real
// point/direction words are pending before X is rounded; Y/Z round in turn
// before the target slot is read (4268CE..426912).
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void OffsetAndPlace(void* vehicle, BehindTargetPose& pose) {
    const volatile unsigned anchor = 0;
    asm volatile("lea %[anchor],%%eax\n\tflds 12(%%edi)\n\tfmuls %[reach]\n\t"
        "mov (%%esi),%%edx\n\tlea 12(%%edi),%%eax\n\tpush %%eax\n\tfadds (%%edi)\n\t"
        "lea (%%edi),%%eax\n\tpush %%eax\n\tfstps (%%edi)\n\tmov %%esi,%%ecx\n\t"
        "flds 16(%%edi)\n\tfmuls %[reach]\n\tfadds 4(%%edi)\n\tfstps 4(%%edi)\n\t"
        "flds 20(%%edi)\n\tfmuls %[reach]\n\tfadds 8(%%edi)\n\tfstps 8(%%edi)\n\t"
        "call *0x68(%%edx)"
        : : "S"(vehicle), "D"(&pose), [anchor] "m"(anchor),
          [reach] "m"(NFS_OBJ(sharedFloatNegative15))
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)",
          "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned AttachBehindVehicle(void* target, void* vehicle) {
    const volatile unsigned anchor = 0;
    unsigned reply;
    asm volatile("lea %[anchor],%%eax\n\tmov (%%esi),%%eax\n\tpush %%edi\n\t"
        "mov %%esi,%%ecx\n\tcall *0x78(%%eax)"
        : "=&a"(reply) : "S"(target), "D"(vehicle), [anchor] "m"(anchor)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned StartPatrol(void* vehicle) {
    const volatile unsigned anchor = 0;
    unsigned reply;
    const unsigned key = CodeAddress(0x004038e0u);
    // Preserve the lookup's entire EAX on a miss, or the final callback's
    // EAX on a hit. Existing SpawnBehindRaw observes those upper bytes.
    asm volatile("lea %[anchor],%%eax\n\tmov 4(%%esi),%%ecx\n\tpush %[key]\n\t"
        "call %P[find]\n\ttest %%eax,%%eax\n\tjz 1f\n\tmov (%%eax),%%edx\n\t"
        "mov %%eax,%%ecx\n\tcall *4(%%edx)\n\t1:"
        : "=&a"(reply) : "S"(vehicle), [anchor] "m"(anchor), [key] "m"(key),
          [find] "i"(&stl::SortedFindValue8)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    return reply;
}
}  // namespace
void BehindTargetDeployment::ReadPlayerPose() {
    DeploymentTable<VehicleTable>(vehicle).reset(vehicle);
    void* const body = ReadPlayerBody();
    const auto* const position = reinterpret_cast<const volatile RawWord*>(
        DeploymentTable<PhysicsTable>(body).position(body));
    auto* const output = reinterpret_cast<volatile RawWord*>(pose.position);
    output[0] = position[0];
    output[1] = position[1];
    output[2] = position[2];
    // The second player lookup remains after all three raw publications.
    ReadDirection(ReadPlayerBody(), pose.direction);
}
void BehindTargetDeployment::PlaceAndActivate() {
    OffsetAndPlace(vehicle, pose);
    void* const ai = DeploymentTable<VehicleTable>(vehicle).ai(vehicle);
    DeploymentTable<VehicleAITable>(ai).activate(ai);
}
unsigned BehindTargetDeployment::AttachOrPatrol() {
    void* const target = arguments.target;
    return target != nullptr ? AttachBehindVehicle(target, vehicle) : StartPatrol(vehicle);
}
unsigned BehindTargetDeployment::Run() {
    ReadPlayerPose();
    PlaceAndActivate();
    const unsigned reply = AttachOrPatrol();
    auto& count = *reinterpret_cast<volatile RawWord*>(&manager.activeCars);
    count = count + 1u;
    return reply;
}
}  // namespace nfs::ai::cop

namespace nfs::ai {
void AICopManager::SpawnBehindTarget(void* target, void* vehicle) {
    cop::BehindTargetArguments arguments{target, vehicle};
    cop::BehindTargetDeployment(*this, arguments).Run();
}
struct CopBehindEntry {
    __attribute__((noipa)) static unsigned Run(AICopManager* manager, cop::BehindTargetArguments* arguments) {
        return cop::BehindTargetDeployment(*manager, *arguments).Run();
    }
};
__attribute__((naked, noipa))
void NFS_THISCALL SpawnBehind_426850(void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[entry]\n\tadd $8,%%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\tret $8"
        : : [entry] "i"(&CopBehindEntry::Run));
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x00426850, nfs::ai::SpawnBehind_426850);
NFS_DIAGNOSTIC_CODE(0x00426850, nfs::ai::SpawnBehind_426850);
