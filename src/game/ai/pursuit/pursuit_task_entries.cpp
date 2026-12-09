#include "game/ai/pursuit/aipursuit.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::ai {
namespace {
using DetachParticipant = unsigned char NFS_THISCALL(void*, void*);
struct ParticipantRegistryTable {
    void* unknown00[3];
    DetachParticipant* detach;
};
struct __attribute__((may_alias)) ParticipantRegistry {
    ParticipantRegistryTable* volatile table;
};
static_assert(offsetof(ParticipantRegistryTable, detach) == 0xc);
}
// Native 0x004338B0 moves the pursuit interface back to its participant
// registry at AIPursuit+0x2c, then forwards the actual one-word argument.
unsigned char NFS_THISCALL Relay_4338b0(void* interface, void* object) {
    auto* registry = reinterpret_cast<ParticipantRegistry*>(
        static_cast<unsigned char*>(interface) - 0x1c);
    return registry->table->detach(registry, object);
}
// Native 0x00443BA0: ITaskable at AIPursuit+8, two stack words, AL=true,
// RET 8. Keep the actual elapsed argument cell alive across all callbacks.
bool NFS_THISCALL OnTask_443ba0(void* taskable, unsigned task, unsigned elapsed) {
    auto* pursuit = reinterpret_cast<AIPursuit*>(
        static_cast<unsigned char*>(taskable) - 8);
    return pursuit->OnTask(task, elapsed);
}
}
NFS_BIND_CODE(0x00443ba0, nfs::ai::OnTask_443ba0);
NFS_DIAGNOSTIC_CODE(0x00443ba0, nfs::ai::OnTask_443ba0);

NFS_BIND_CODE(0x004338b0, nfs::ai::Relay_4338b0);
NFS_DIAGNOSTIC_CODE(0x004338b0, nfs::ai::Relay_4338b0);

namespace nfs::ai {

template <unsigned Offset>
void* NFS_THISCALL DeleteAIPursuitFromInterface(void* face, unsigned flags) {
    void* const owner = static_cast<char*>(face) - Offset;
    return AIPursuit::Delete(static_cast<AIPursuit*>(owner), flags);
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00433c50, nfs::ai::DeleteAIPursuitFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x00433c50, nfs::ai::DeleteAIPursuitFromInterface<0x08u>);
NFS_BIND_CODE(0x00433c60, nfs::ai::DeleteAIPursuitFromInterface<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x00433c60, nfs::ai::DeleteAIPursuitFromInterface<0x2cu>);
NFS_BIND_CODE(0x00433c70, nfs::ai::DeleteAIPursuitFromInterface<0x38u>);
NFS_DIAGNOSTIC_CODE(0x00433c70, nfs::ai::DeleteAIPursuitFromInterface<0x38u>);
NFS_BIND_CODE(0x00433c80, nfs::ai::DeleteAIPursuitFromInterface<0x48u>);
NFS_DIAGNOSTIC_CODE(0x00433c80, nfs::ai::DeleteAIPursuitFromInterface<0x48u>);
