#include "game/memory/pools/fast_memory.h"
#include "game/ai/pursuit/cop_manager_queued_deployment.h"
#include "game/ai/pursuit/aicopmanager.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"

namespace nfs::ai::cop {
namespace {
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void UnlinkSpawnNode(PendingSpawnNode& node) {
    const volatile unsigned anchor = 0;
    // Only two words are pending at the second link publication. Native
    // pushes the held node third, then FastMemFree consumes all twelve.
    asm volatile("lea %[anchor],%%eax\n\tmov 4(%%esi),%%ecx\n\tmov (%%esi),%%edx\n\t"
        "mov %%edx,(%%ecx)\n\tmov (%%esi),%%ecx\n\tmov 4(%%esi),%%edx\n\t"
        "push $0\n\tpush $0x44\n\tmov %%edx,4(%%ecx)\n\tpush %%esi\n\t"
        "mov %[pool],%%ecx\n\tcall %P[free]"
        : : "S"(&node), [anchor] "m"(anchor), [pool] "i"(NFS_AT(fastMemoryPool)),
          [free] "i"(&memory::FastMemFree)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace
PendingSpawnRing& SpawnRequestPass::Queue() {
    return *reinterpret_cast<PendingSpawnRing*>(&manager.spawnRequests);
}
bool SpawnRequestPass::TryGrant(PendingSpawnNode& node) {
    return manager.TrySpawnRequest(node.request);
}
void SpawnRequestPass::ReleaseGranted(PendingSpawnNode& node) {
    UnlinkSpawnNode(node);
    Queue().count = Queue().count - 1u;
}
void SpawnRequestPass::Run() {
    PendingSpawnNode* const initialHead = Queue().head;
    PendingSpawnNode* cursor = initialHead->next;
    if (cursor == initialHead) return;
    do {
        PendingSpawnNode* const offered = cursor;
        if (TryGrant(*offered)) {
            // Compare the current sentinel before capturing the next link;
            // both are read after TrySpawnRequest's callbacks.
            PendingSpawnNode* const head = Queue().head;
            const bool isHead = offered == head;
            cursor = offered->next;
            if (!isHead) ReleaseGranted(*offered);
        } else {
            cursor = offered->next;
        }
    } while (cursor != Queue().head);
}
}  // namespace nfs::ai::cop
namespace nfs::ai {
void AICopManager::UpdateSpawnRequests() { cop::SpawnRequestPass(*this).Run(); }
void NFS_THISCALL UpdateSpawnRequests_42e8d0(void* self) {
    static_cast<AICopManager*>(self)->UpdateSpawnRequests();
}
}  // namespace nfs::ai
NFS_BIND_CODE(0x0042e8d0, nfs::ai::UpdateSpawnRequests_42e8d0);
NFS_DIAGNOSTIC_CODE(0x0042e8d0, nfs::ai::UpdateSpawnRequests_42e8d0);
