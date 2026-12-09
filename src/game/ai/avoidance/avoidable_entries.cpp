#include "game/ai/avoidance/avoidable.h"

#include "core/hook.h"

namespace nfs::ai {

Avoidable* NFS_THISCALL ConstructAvoidable(void* self, void* owner) {
    return static_cast<Avoidable*>(self)->InitializeArgument(owner);
}

void NFS_THISCALL DestroyAvoidable(void* self) {
    static_cast<Avoidable*>(self)->Destroy();
}

Avoidable* NFS_THISCALL DeleteAvoidable(void* self, unsigned flags) {
    return static_cast<Avoidable*>(self)->Delete(flags);
}

void RecordAvoidableOverlap(void* first, void* second) {
    AvoidanceSystem::RecordOverlapArguments(first, second);
}

void UpdateAvoidables(void* context) {
    AvoidanceSystem::Update(context);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x0043a700, nfs::ai::ConstructAvoidable);
NFS_DIAGNOSTIC_CODE(0x0043a700, nfs::ai::ConstructAvoidable);
NFS_BIND_CODE(0x00431990, nfs::ai::DestroyAvoidable);
NFS_DIAGNOSTIC_CODE(0x00431990, nfs::ai::DestroyAvoidable);
NFS_BIND_CODE(0x004331a0, nfs::ai::DeleteAvoidable);
NFS_DIAGNOSTIC_CODE(0x004331a0, nfs::ai::DeleteAvoidable);
NFS_BIND_CODE(0x0043a790, nfs::ai::RecordAvoidableOverlap);
NFS_DIAGNOSTIC_CODE(0x0043a790, nfs::ai::RecordAvoidableOverlap);
NFS_BIND_CODE(0x0043a810, nfs::ai::UpdateAvoidables);
NFS_DIAGNOSTIC_CODE(0x0043a810, nfs::ai::UpdateAvoidables);
