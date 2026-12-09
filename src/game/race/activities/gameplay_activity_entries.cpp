#include "game/race/activities/gameplay_activity.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {
void NFS_THISCALL Suspend_5f4730(void* self) {
    static_cast<GameplayActivity*>(self)->Suspend();
}
int NFS_THISCALL BuildActivityTables_5f9d30(void* self, void* lua) {
    return static_cast<GameplayActivity*>(self)->BuildActivityTables(lua);
}
void NFS_THISCALL HandleMessage_5f9da0(void* self, void* message) {
    static_cast<GameplayActivity*>(self)->HandleMessage(message);
}
void NFS_THISCALL Start_5f93d0(void* self) {
    static_cast<GameplayActivity*>(self)->Start();
}
void NFS_THISCALL Shutdown_5f4780(void* self) {
    static_cast<GameplayActivity*>(self)->Shutdown();
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005f4730, nfs::race::Suspend_5f4730);
NFS_DIAGNOSTIC_CODE(0x005f4730, nfs::race::Suspend_5f4730);
NFS_BIND_CODE(0x005f9d30, nfs::race::BuildActivityTables_5f9d30);
NFS_DIAGNOSTIC_CODE(0x005f9d30, nfs::race::BuildActivityTables_5f9d30);
NFS_BIND_CODE(0x005f9da0, nfs::race::HandleMessage_5f9da0);
NFS_DIAGNOSTIC_CODE(0x005f9da0, nfs::race::HandleMessage_5f9da0);
NFS_BIND_CODE(0x005f93d0, nfs::race::Start_5f93d0);
NFS_DIAGNOSTIC_CODE(0x005f93d0, nfs::race::Start_5f93d0);
NFS_BIND_CODE(0x005f4780, nfs::race::Shutdown_5f4780);
NFS_DIAGNOSTIC_CODE(0x005f4780, nfs::race::Shutdown_5f4780);
