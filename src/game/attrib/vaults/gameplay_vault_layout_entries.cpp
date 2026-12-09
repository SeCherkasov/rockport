#include "game/attrib/vaults/gameplay_vault_runtime.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {
namespace {
unsigned LayoutGroup(void* self, void* imageSlot, unsigned char* records,
                     attrib::GameplayVaultRuntime::Group group) {
    return static_cast<attrib::GameplayVaultRuntime*>(self)->LayoutGroup(group,
        static_cast<attrib::ChunkImage* const*>(imageSlot), records);
}
}
unsigned NFS_THISCALL LayOutActivities_5fa0a0(void* self, void* imageSlot, unsigned char* records) {
    return LayoutGroup(self, imageSlot, records, attrib::GameplayVaultRuntime::Group::Activities);
}
unsigned NFS_THISCALL LayOutCharacters_5f5880(void* self, void* imageSlot, unsigned char* records) {
    return LayoutGroup(self, imageSlot, records, attrib::GameplayVaultRuntime::Group::Characters);
}
unsigned NFS_THISCALL LayOutMarkers_5f59d0(void* self, void* imageSlot, unsigned char* records) {
    return LayoutGroup(self, imageSlot, records, attrib::GameplayVaultRuntime::Group::Markers);
}
void NFS_THISCALL Layout_5fa270(void* self, unsigned) {
    static_cast<attrib::GameplayVaultRuntime*>(self)->Layout();
}
void NFS_THISCALL Settle_5fa520(void* self) {
    static_cast<attrib::GameplayVault*>(self)->Activate();
}
void NFS_THISCALL Reset_5ee090(void* self) {
    static_cast<attrib::GameplayVault*>(self)->Deactivate();
}
void NFS_THISCALL Clear_5ea040(void* self) {
    static_cast<attrib::GameplayVaultRuntime*>(self)->Destroy();
}
void* NFS_THISCALL Delete_5ec210(void* self, unsigned flags) {
    return attrib::GameplayVaultRuntime::Delete(
        static_cast<attrib::GameplayVaultRuntime*>(self), flags);
}
void NFS_THISCALL ClearTriggers_5e76f0(void* self) {
    static_cast<attrib::GameplayVaultRuntime*>(self)->ClearGroup(
        attrib::GameplayVaultRuntime::Group::Triggers);
}
void NFS_THISCALL ClearMarkers_5e7730(void* self) {
    static_cast<attrib::GameplayVaultRuntime*>(self)->ClearGroup(
        attrib::GameplayVaultRuntime::Group::Markers);
}
void NFS_THISCALL ClearCharacters_5e7770(void* self) {
    static_cast<attrib::GameplayVaultRuntime*>(self)->ClearGroup(
        attrib::GameplayVaultRuntime::Group::Characters);
}
void NFS_THISCALL ClearActivities_5e77b0(void* self) {
    static_cast<attrib::GameplayVaultRuntime*>(self)->ClearGroup(
        attrib::GameplayVaultRuntime::Group::Activities);
}
void NFS_THISCALL ClearStates_5e77f0(void* self) {
    static_cast<attrib::GameplayVaultRuntime*>(self)->ClearGroup(
        attrib::GameplayVaultRuntime::Group::States);
}
void NFS_THISCALL ClearMessageHandlers_5e7830(void* self) {
    static_cast<attrib::GameplayVaultRuntime*>(self)->ClearGroup(
        attrib::GameplayVaultRuntime::Group::MessageHandlers);
}
}
namespace nfs::attrib {
unsigned NFS_THISCALL LayOutCollectionRecords_5f55d0(void* self, void* imageSlot,
                                                 unsigned char* records) {
    return static_cast<GameplayVaultRuntime*>(self)->LayoutGroup(
        GameplayVaultRuntime::Group::MessageHandlers, static_cast<ChunkImage* const*>(imageSlot), records);
}
unsigned NFS_THISCALL LayOutStateRecords_5f5730(void* self, void* imageSlot, unsigned char* records) {
    return static_cast<GameplayVaultRuntime*>(self)->LayoutGroup(
        GameplayVaultRuntime::Group::States, static_cast<ChunkImage* const*>(imageSlot), records);
}
unsigned NFS_THISCALL LayOutTriggerPlacements_602a60(void* self, void* imageSlot,
                                                 unsigned char* records) {
    return static_cast<GameplayVaultRuntime*>(self)->LayoutGroup(
        GameplayVaultRuntime::Group::Triggers, static_cast<ChunkImage* const*>(imageSlot), records);
}
}

NFS_BIND_CODE(0x005fa0a0, nfs::race::LayOutActivities_5fa0a0);
NFS_DIAGNOSTIC_CODE(0x005fa0a0, nfs::race::LayOutActivities_5fa0a0);
NFS_BIND_CODE(0x005f5880, nfs::race::LayOutCharacters_5f5880);
NFS_DIAGNOSTIC_CODE(0x005f5880, nfs::race::LayOutCharacters_5f5880);
NFS_BIND_CODE(0x005f59d0, nfs::race::LayOutMarkers_5f59d0);
NFS_DIAGNOSTIC_CODE(0x005f59d0, nfs::race::LayOutMarkers_5f59d0);
NFS_BIND_CODE(0x005f55d0, nfs::attrib::LayOutCollectionRecords_5f55d0);
NFS_DIAGNOSTIC_CODE(0x005f55d0, nfs::attrib::LayOutCollectionRecords_5f55d0);
NFS_BIND_CODE(0x005f5730, nfs::attrib::LayOutStateRecords_5f5730);
NFS_DIAGNOSTIC_CODE(0x005f5730, nfs::attrib::LayOutStateRecords_5f5730);
NFS_BIND_CODE(0x00602a60, nfs::attrib::LayOutTriggerPlacements_602a60);
NFS_DIAGNOSTIC_CODE(0x00602a60, nfs::attrib::LayOutTriggerPlacements_602a60);
NFS_BIND_CODE(0x005fa270, nfs::race::Layout_5fa270);
NFS_DIAGNOSTIC_CODE(0x005fa270, nfs::race::Layout_5fa270);
NFS_BIND_CODE(0x005fa520, nfs::race::Settle_5fa520);
NFS_DIAGNOSTIC_CODE(0x005fa520, nfs::race::Settle_5fa520);
NFS_BIND_CODE(0x005ee090, nfs::race::Reset_5ee090);
NFS_DIAGNOSTIC_CODE(0x005ee090, nfs::race::Reset_5ee090);
NFS_BIND_CODE(0x005ea040, nfs::race::Clear_5ea040);
NFS_DIAGNOSTIC_CODE(0x005ea040, nfs::race::Clear_5ea040);
NFS_BIND_CODE(0x005ec210, nfs::race::Delete_5ec210);
NFS_DIAGNOSTIC_CODE(0x005ec210, nfs::race::Delete_5ec210);
NFS_BIND_CODE(0x005e76f0, nfs::race::ClearTriggers_5e76f0);
NFS_DIAGNOSTIC_CODE(0x005e76f0, nfs::race::ClearTriggers_5e76f0);
NFS_BIND_CODE(0x005e7730, nfs::race::ClearMarkers_5e7730);
NFS_DIAGNOSTIC_CODE(0x005e7730, nfs::race::ClearMarkers_5e7730);
NFS_BIND_CODE(0x005e7770, nfs::race::ClearCharacters_5e7770);
NFS_DIAGNOSTIC_CODE(0x005e7770, nfs::race::ClearCharacters_5e7770);
NFS_BIND_CODE(0x005e77b0, nfs::race::ClearActivities_5e77b0);
NFS_DIAGNOSTIC_CODE(0x005e77b0, nfs::race::ClearActivities_5e77b0);
NFS_BIND_CODE(0x005e77f0, nfs::race::ClearStates_5e77f0);
NFS_DIAGNOSTIC_CODE(0x005e77f0, nfs::race::ClearStates_5e77f0);
NFS_BIND_CODE(0x005e7830, nfs::race::ClearMessageHandlers_5e7830);
NFS_DIAGNOSTIC_CODE(0x005e7830, nfs::race::ClearMessageHandlers_5e7830);
