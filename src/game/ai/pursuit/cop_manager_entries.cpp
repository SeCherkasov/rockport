#include "game/memory/legacy/memory.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "core/hook.h"
#include "core/original.h"
namespace nfs::ai {
// The old unwind map is still a relocated data object. Its dormant action
// keeps the native-frame entry while all live scopes use RuntimeCleanup.
__attribute__((naked)) void RequestNavigatorCleanup_868340() {
    asm volatile("leal -0x2f4(%ebp), %ecx\n\t"
                 "jmp " NFS_ASM_CODE(7791136));
}
struct Quad { unsigned words[4]; };
void* NFS_THISCALL ConstructCopManager_43c8b0(void* self, Quad) { return static_cast<AICopManager*>(self)->Initialize(); }
bool NFS_THISCALL TrySpawnCop_42e6c0(void* self, void* request) {
    return static_cast<AICopManager*>(self)->TrySpawnRequest(request);
}
void NFS_THISCALL Destroy_430af0(void* self) { static_cast<AICopManager*>(self)->Destroy(); }
struct CopManagerTaskExecutionEntry {
    __attribute__((noipa)) static bool Invoke(
        AICopManager* owner, void* task, const volatile float& elapsed) {
        return owner->OnTaskArgument(task, elapsed);
    }
};
// Borrow the physical elapsed cell at incoming ESP+8, before adjusting ESP.
__attribute__((naked)) bool NFS_THISCALL OnTask_43ef00(
    [[maybe_unused]] void* self, [[maybe_unused]] void* task,
    [[maybe_unused]] float elapsed) {
    asm volatile("lea 8(%%esp),%%eax\n\t"
                 "sub $8,%%ecx\n\t"
                 "push %%eax\n\tpush 8(%%esp)\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 12(%%esp),%%esp\n\tret $8"
                 : : "i"(&CopManagerTaskExecutionEntry::Invoke));
    __builtin_unreachable();
}
}
NFS_BIND_CODE(0x00430af0, nfs::ai::Destroy_430af0);
NFS_DIAGNOSTIC_CODE(0x00430af0, nfs::ai::Destroy_430af0);
NFS_BIND_CODE(0x0043ef00, nfs::ai::OnTask_43ef00);
NFS_DIAGNOSTIC_CODE(0x0043ef00, nfs::ai::OnTask_43ef00);

NFS_BIND_CODE(0x0043c8b0, nfs::ai::ConstructCopManager_43c8b0);
NFS_DIAGNOSTIC_CODE(0x0043c8b0, nfs::ai::ConstructCopManager_43c8b0);

NFS_BIND_CODE(0x0042e6c0, nfs::ai::TrySpawnCop_42e6c0);
NFS_DIAGNOSTIC_CODE(0x0042e6c0, nfs::ai::TrySpawnCop_42e6c0);

NFS_BIND_CODE(0x00868340, nfs::ai::RequestNavigatorCleanup_868340);

namespace nfs::ai {
AICopManager* NFS_THISCALL AICopManager::Delete(AICopManager* self, unsigned flags) {
    self->Destroy();
    if ((flags & 1) != 0 && self != nullptr) {
        memory::FastMemFree(memory::kFastMem, self, 0x15c, nullptr);
    }
    return self;
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x00433170, nfs::ai::AICopManager::Delete);
NFS_DIAGNOSTIC_CODE(0x00433170, nfs::ai::AICopManager::Delete);

namespace nfs::ai {

template <unsigned Offset>
void* NFS_THISCALL DeleteAICopManagerFromInterface(void* face, unsigned flags) {
    void* const owner = static_cast<char*>(face) - Offset;
    return AICopManager::Delete(static_cast<AICopManager*>(owner), flags);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00430d30, nfs::ai::DeleteAICopManagerFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x00430d30, nfs::ai::DeleteAICopManagerFromInterface<0x08u>);
NFS_BIND_CODE(0x00430d40, nfs::ai::DeleteAICopManagerFromInterface<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x00430d40, nfs::ai::DeleteAICopManagerFromInterface<0x2cu>);
NFS_BIND_CODE(0x00430d50, nfs::ai::DeleteAICopManagerFromInterface<0x38u>);
NFS_DIAGNOSTIC_CODE(0x00430d50, nfs::ai::DeleteAICopManagerFromInterface<0x38u>);
NFS_BIND_CODE(0x00430d60, nfs::ai::DeleteAICopManagerFromInterface<0x48u>);
NFS_DIAGNOSTIC_CODE(0x00430d60, nfs::ai::DeleteAICopManagerFromInterface<0x48u>);
NFS_BIND_CODE(0x00430d70, nfs::ai::DeleteAICopManagerFromInterface<0x54u>);
NFS_DIAGNOSTIC_CODE(0x00430d70, nfs::ai::DeleteAICopManagerFromInterface<0x54u>);
NFS_BIND_CODE(0x00430d80, nfs::ai::DeleteAICopManagerFromInterface<0x5cu>);
NFS_DIAGNOSTIC_CODE(0x00430d80, nfs::ai::DeleteAICopManagerFromInterface<0x5cu>);
