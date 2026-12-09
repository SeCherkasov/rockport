#include "game/race/handlers/gameplay_handler.h"

#include "core/hook.h"
#include "game/memory/pools/fast_mem_object_lifetime.h"
#include "core/original.h"

namespace nfs::race {
void* NFS_THISCALL Construct_5e9cf0(void* self, const unsigned* description) {
    return static_cast<GameplayHandler*>(self)->Initialize(description);
}
void NFS_THISCALL RunHandler_5dd2e0(void* self, void* state) {
    static_cast<GameplayHandler*>(self)->PrepareScript(state);
}
void NFS_THISCALL Deliver_5dd3c0(void* self, void* state) {
    static_cast<GameplayHandler*>(self)->ClearScript(state);
}
void NFS_THISCALL Reset_5dd400(void* self) {
    static_cast<GameplayHandler*>(self)->InvalidateScript();
}
void NFS_THISCALL HandleMessage_5dd520(void* self, void* message) {
    static_cast<GameplayHandler*>(self)->HandleMessage(message);
}
void NFS_THISCALL Destroy_5e3d10(void* self) {
    static_cast<GameplayHandler*>(self)->Destroy();
}
}
namespace nfs::attrib {
bool NFS_THISCALL GHandler_MessagePassesFilters(void* self, void* target) {
    return static_cast<race::GameplayHandler*>(self)->MessagePassesFilters(target);
}
}

NFS_BIND_CODE(0x005e9cf0, nfs::race::Construct_5e9cf0);
NFS_DIAGNOSTIC_CODE(0x005e9cf0, nfs::race::Construct_5e9cf0);
NFS_BIND_CODE(0x005dd2e0, nfs::race::RunHandler_5dd2e0);
NFS_DIAGNOSTIC_CODE(0x005dd2e0, nfs::race::RunHandler_5dd2e0);
NFS_BIND_CODE(0x005dd3c0, nfs::race::Deliver_5dd3c0);
NFS_DIAGNOSTIC_CODE(0x005dd3c0, nfs::race::Deliver_5dd3c0);
NFS_BIND_CODE(0x005dd400, nfs::race::Reset_5dd400);
NFS_DIAGNOSTIC_CODE(0x005dd400, nfs::race::Reset_5dd400);
NFS_BIND_CODE(0x005dd410, nfs::attrib::GHandler_MessagePassesFilters);
NFS_DIAGNOSTIC_CODE(0x005dd410, nfs::attrib::GHandler_MessagePassesFilters);
NFS_BIND_CODE(0x005dd520, nfs::race::HandleMessage_5dd520);
NFS_DIAGNOSTIC_CODE(0x005dd520, nfs::race::HandleMessage_5dd520);
NFS_BIND_CODE(0x005e3d10, nfs::race::Destroy_5e3d10);
NFS_DIAGNOSTIC_CODE(0x005e3d10, nfs::race::Destroy_5e3d10);
NFS_BIND_CODE(0x005e9d10, nfs::memory::FastMemObjectLifetime<nfs::race::GameplayHandler>::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x005e9d10, nfs::memory::FastMemObjectLifetime<nfs::race::GameplayHandler>::DeleteEntry);

namespace nfs::race {
GameplayObjectKind NFS_THISCALL GameplayHandler::KindEntry(GameplayObject*) {
    return kKind;
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005e3d60, nfs::race::GameplayHandler::KindEntry);
NFS_DIAGNOSTIC_CODE(0x005e3d60, nfs::race::GameplayHandler::KindEntry);
