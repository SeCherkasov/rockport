#include "core/hook.h"
#include "core/original.h"
#include "game/race/activities/gameplay_activity.h"

namespace nfs::race {
void NFS_THISCALL PostToSelf_5fa1f0(void* self, unsigned kind) {
    static_cast<GameplayActivity*>(self)->PostMessage(kind);
}
void NFS_THISCALL ChangeCharacter_5fa3c0(void* self, void* record) {
    static_cast<GameplayActivity*>(self)->ChangeRecord(static_cast<GameplayObject*>(record));
}
void NFS_THISCALL ChangeRecordByName_5fa5c0(void* self, const char* name) {
    auto* const activity = static_cast<GameplayActivity*>(self);
    activity->ChangeRecord(static_cast<GameplayObject*>(activity->FindRecordByName(name)));
}
void NFS_THISCALL Flush_5ed6f0(void* self) {
    static_cast<GameplayActivity*>(self)->Flush();
}
void NFS_THISCALL Attach_5ee870(void* self, unsigned key) {
    static_cast<GameplayActivity*>(self)->Attach(key);
}
void NFS_THISCALL EnsureRegistryTable_5f9cc0(void* self, void* state) {
    static_cast<GameplayActivity*>(self)->EnsureRegistryTable(state);
}
}
namespace nfs::attrib {
void NFS_THISCALL BuildRecordTree_5f9270(void* self) {
    static_cast<race::GameplayActivity*>(self)->BuildRecordTree();
}
void* NFS_THISCALL FindRecordByName_5ed750(void* self, const char* name) {
    return static_cast<race::GameplayActivity*>(self)->FindRecordByName(name);
}
}

NFS_BIND_CODE(0x005ed6f0, nfs::race::Flush_5ed6f0);
NFS_DIAGNOSTIC_CODE(0x005ed6f0, nfs::race::Flush_5ed6f0);
NFS_BIND_CODE(0x005ee870, nfs::race::Attach_5ee870);
NFS_DIAGNOSTIC_CODE(0x005ee870, nfs::race::Attach_5ee870);
NFS_BIND_CODE(0x005f9cc0, nfs::race::EnsureRegistryTable_5f9cc0);
NFS_DIAGNOSTIC_CODE(0x005f9cc0, nfs::race::EnsureRegistryTable_5f9cc0);
NFS_BIND_CODE(0x005f9270, nfs::attrib::BuildRecordTree_5f9270);
NFS_DIAGNOSTIC_CODE(0x005f9270, nfs::attrib::BuildRecordTree_5f9270);
NFS_BIND_CODE(0x005ed750, nfs::attrib::FindRecordByName_5ed750);
NFS_DIAGNOSTIC_CODE(0x005ed750, nfs::attrib::FindRecordByName_5ed750);
NFS_BIND_CODE(0x005fa1f0, nfs::race::PostToSelf_5fa1f0);
NFS_DIAGNOSTIC_CODE(0x005fa1f0, nfs::race::PostToSelf_5fa1f0);
NFS_BIND_CODE(0x005fa3c0, nfs::race::ChangeCharacter_5fa3c0);
NFS_DIAGNOSTIC_CODE(0x005fa3c0, nfs::race::ChangeCharacter_5fa3c0);
NFS_BIND_CODE(0x005fa5c0, nfs::race::ChangeRecordByName_5fa5c0);
NFS_DIAGNOSTIC_CODE(0x005fa5c0, nfs::race::ChangeRecordByName_5fa5c0);
