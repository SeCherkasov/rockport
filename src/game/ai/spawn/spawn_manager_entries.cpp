#include "game/ai/spawn/spawn_manager.h"
#include "core/hook.h"

namespace nfs::ai {
struct SpawnManagerEntries {
    __attribute__((noipa)) static AISpawnManager* Construct(AISpawnManager* self,
        spawn::RangeArguments& arguments) { return self->Initialize(arguments); }
    __attribute__((noipa)) static unsigned Position(spawn::OutputArgument& arguments) {
        return AISpawnManager::ReadBasePosition(arguments);
    }
    __attribute__((noipa)) static unsigned Forward(spawn::OutputArgument& arguments) {
        return AISpawnManager::ReadBaseForward(arguments);
    }
    __attribute__((noipa)) static unsigned Respawn(AISpawnManager* self,
        spawn::RespawnArguments& arguments) { return self->RespawnAvailable(arguments); }
    __attribute__((noipa)) static unsigned Segment(spawn::SegmentArguments& arguments) {
        return AISpawnManager::PickSegmentPoint(arguments);
    }
    __attribute__((noipa)) static unsigned Admit(AISpawnManager* self,
        spawn::AdmissionArguments& arguments) { return self->CheckPosition(arguments); }
};

// Every front captures ESP+4 before adding its own outgoing words. No formal
// argument is copied: overwritten distance/draw/gap words belong to the caller.
__attribute__((naked, noipa)) AISpawnManager* NFS_THISCALL
AISpawnManager_AISpawnManager(void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&SpawnManagerEntries::Construct) : "memory");
}
void NFS_THISCALL DestroySpawnManager_40b0c0(void* self) {
    static_cast<AISpawnManager*>(self)->Destroy();
}
AISpawnManager* NFS_THISCALL DeleteSpawnManager_419e00(void* self, unsigned flags) {
    return static_cast<AISpawnManager*>(self)->Delete(flags);
}
__attribute__((naked, noipa)) unsigned NFS_STDCALL SpawnBasePosition_40b0d0(float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [body] "i"(&SpawnManagerEntries::Position) : "memory");
}
__attribute__((naked, noipa)) unsigned NFS_STDCALL SpawnBaseForward_40b140(float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [body] "i"(&SpawnManagerEntries::Forward) : "memory");
}
__attribute__((naked, noipa)) unsigned NFS_THISCALL RespawnAvailable_419e20(
    void*, const float*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&SpawnManagerEntries::Respawn) : "memory");
}
__attribute__((naked, noipa)) unsigned NFS_THISCALL SpawnPointOnSegment_419f40(
    void*, const short*, unsigned char*, float*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $12"
        : : [body] "i"(&SpawnManagerEntries::Segment) : "memory");
}
__attribute__((naked, noipa)) unsigned NFS_THISCALL AISpawnManager_CheckSpawnPosition(
    void*, const float*, unsigned, int, int, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $20"
        : : [body] "i"(&SpawnManagerEntries::Admit) : "memory");
}
}

NFS_BIND_CODE(0x0040b070, nfs::ai::AISpawnManager_AISpawnManager);
NFS_DIAGNOSTIC_CODE(0x0040b070, nfs::ai::AISpawnManager_AISpawnManager);
NFS_BIND_CODE(0x0040b0c0, nfs::ai::DestroySpawnManager_40b0c0);
NFS_DIAGNOSTIC_CODE(0x0040b0c0, nfs::ai::DestroySpawnManager_40b0c0);
NFS_BIND_CODE(0x00419e00, nfs::ai::DeleteSpawnManager_419e00);
NFS_DIAGNOSTIC_CODE(0x00419e00, nfs::ai::DeleteSpawnManager_419e00);
NFS_BIND_CODE(0x0040b0d0, nfs::ai::SpawnBasePosition_40b0d0);
NFS_DIAGNOSTIC_CODE(0x0040b0d0, nfs::ai::SpawnBasePosition_40b0d0);
NFS_BIND_CODE(0x0040b140, nfs::ai::SpawnBaseForward_40b140);
NFS_DIAGNOSTIC_CODE(0x0040b140, nfs::ai::SpawnBaseForward_40b140);
NFS_BIND_CODE(0x00419e20, nfs::ai::RespawnAvailable_419e20);
NFS_DIAGNOSTIC_CODE(0x00419e20, nfs::ai::RespawnAvailable_419e20);
NFS_BIND_CODE(0x00419f40, nfs::ai::SpawnPointOnSegment_419f40);
NFS_DIAGNOSTIC_CODE(0x00419f40, nfs::ai::SpawnPointOnSegment_419f40);
NFS_BIND_CODE(0x00419fc0, nfs::ai::AISpawnManager_CheckSpawnPosition);
NFS_DIAGNOSTIC_CODE(0x00419fc0, nfs::ai::AISpawnManager_CheckSpawnPosition);
