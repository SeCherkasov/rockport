#include "game/ai/pursuit/aicopmanager.h"
#include "game/ai/pursuit/cop_manager_interfaces.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::ai {

void CopRequestRing::ReleaseStorage(unsigned clearEntry, unsigned nodeBytes) {
    using Clear = void NFS_THISCALL(void*);
    // The accepted clear operation detaches and returns the payload nodes.
    // It may replace the sentinel, so capture head only after it completes.
    CodeAt<Clear>(clearEntry)(this);
    cop::Links* const sentinel = head;
    if (sentinel != nullptr) {
        memory::FastMemFree(memory::kFastMem, sentinel, nodeBytes, nullptr);
    }
    // Native publishes null on both the occupied and already-null paths.
    head = nullptr;
}

void CopRequestRing::DestroySpawnStorage() {
    ReleaseStorage(0x0040d1e0u, sizeof(cop::SpawnNode));
}

void CopRequestRing::DestroyBreakerStorage() {
    ReleaseStorage(0x0040d2a0u, sizeof(cop::ZoneNode));
}

void CopRequestRing::DestroyPursuitStorage() {
    ReleaseStorage(0x0041b0d0u, 0xcu);
}

void CopRequestRing::DestroyRoadblockStorage() {
    ReleaseStorage(0x0040d3c0u, 0xcu);
}

// Preserve the existing void/thiscall cleanup entries for native unwind maps
// and the manager lifetime's unchanged cleanup table.
void NFS_THISCALL DestroySpawnRing4309D0(CopRequestRing* self) {
    self->DestroySpawnStorage();
}
void NFS_THISCALL DestroyBreakerRing430A20(CopRequestRing* self) {
    self->DestroyBreakerStorage();
}
void NFS_THISCALL DestroyPursuitRing430A70(CopRequestRing* self) {
    self->DestroyPursuitStorage();
}
void NFS_THISCALL DestroyRoadblockRing430AC0(CopRequestRing* self) {
    self->DestroyRoadblockStorage();
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x004309d0, nfs::ai::DestroySpawnRing4309D0);
NFS_DIAGNOSTIC_CODE(0x004309d0, nfs::ai::DestroySpawnRing4309D0);
NFS_BIND_CODE(0x00430a20, nfs::ai::DestroyBreakerRing430A20);
NFS_DIAGNOSTIC_CODE(0x00430a20, nfs::ai::DestroyBreakerRing430A20);
NFS_BIND_CODE(0x00430a70, nfs::ai::DestroyPursuitRing430A70);
NFS_DIAGNOSTIC_CODE(0x00430a70, nfs::ai::DestroyPursuitRing430A70);
NFS_BIND_CODE(0x00430ac0, nfs::ai::DestroyRoadblockRing430AC0);
NFS_DIAGNOSTIC_CODE(0x00430ac0, nfs::ai::DestroyRoadblockRing430AC0);
