#include "game/ai/pursuit/aicopmanager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {
void* NFS_THISCALL AICopManager_GetPursuitActivity(void* self, void* target) {
    return static_cast<AICopManager*>(self)->FindOrCreatePursuitActivity(target);
}
struct CopRuntimeEntry {
    __attribute__((noipa)) static unsigned char Helicopter(
        AICopManager* manager, void* const volatile& pursuit) {
        return manager->SpawnPursuitHelicopterArgument(pursuit);
    }
    __attribute__((noipa)) static void Outcome(
        AICopManager* manager, void* volatile& subject) {
        manager->PublishPursuitOutcomeArgument(subject);
    }
};
// Both entries read their incoming word after callbacks. Outcome also lends
// that physical word to selection and writes the outgoing message-name cell.
__attribute__((naked)) unsigned char NFS_THISCALL SpawnHelicopter_4269a0(
    [[maybe_unused]] void* self, [[maybe_unused]] void* pursuit) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 : : "i"(&CopRuntimeEntry::Helicopter));
    __builtin_unreachable();
}
__attribute__((naked)) void NFS_THISCALL AICopManager_CommitPursuitDetails(
    [[maybe_unused]] void* self, [[maybe_unused]] void* subject) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4"
                 : : "i"(&CopRuntimeEntry::Outcome));
    __builtin_unreachable();
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x00426740, nfs::ai::AICopManager_GetPursuitActivity);
NFS_DIAGNOSTIC_CODE(0x00426740, nfs::ai::AICopManager_GetPursuitActivity);
NFS_BIND_CODE(0x004269a0, nfs::ai::SpawnHelicopter_4269a0);
NFS_DIAGNOSTIC_CODE(0x004269a0, nfs::ai::SpawnHelicopter_4269a0);
NFS_BIND_CODE(0x00411240, nfs::ai::AICopManager_CommitPursuitDetails);
NFS_DIAGNOSTIC_CODE(0x00411240, nfs::ai::AICopManager_CommitPursuitDetails);
