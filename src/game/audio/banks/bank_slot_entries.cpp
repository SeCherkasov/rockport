#include "game/audio/banks/bankslotsystem.h"
#include "game/audio/banks/aems_manager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
void* NFS_THISCALL ClearRecord_4c04e0(void* self) {
    static_cast<BankSlotNode*>(self)->Reset();
    return nullptr;
}

void* NFS_THISCALL BankSlotSystem_GetFreeSlot(void* self, unsigned wanted) {
    return static_cast<BankSlotSystem*>(self)->FindFree(wanted);
}

void NFS_THISCALL Clear_4cb770(void* self) {
    static_cast<BankSlotSystem*>(self)->Clear();
}

void NFS_THISCALL RegisterSlots_4cea30(void* self, unsigned kind, int count,
                                     unsigned charged, unsigned size,
                                     unsigned unused) {
    static_cast<void>(unused);
    auto* const manager = static_cast<AemsManager*>(self);
    manager->bankSlots.Register(kind, count, charged, size, manager->field_b0);
}

void NFS_THISCALL DestroySlots_4d0c40(void* self) {
    static_cast<BankSlotSystem*>(self)->ReleaseBanks();
}
}  // namespace nfs::audio

namespace nfs::stl {
void NFS_THISCALL ElementFree_4cba10(void* self) {
    static_cast<audio::BankSlotSystem*>(self)->Destroy();
}

void NFS_THISCALL ElementFree_4ccbb0(void* self) {
    static_cast<audio::BankSlotSystem*>(self)->Destroy();
}

void NFS_THISCALL ElementFree_4ccdf0(void* self) {
    static_cast<audio::BankSlotSystem*>(self)->Destroy();
}

void NFS_THISCALL ElementFree_4cd370(void* self) {
    static_cast<audio::BankSlotSystem*>(self)->Destroy();
}
}  // namespace nfs::stl

NFS_BIND_CODE(0x004cba10, nfs::stl::ElementFree_4cba10);
NFS_DIAGNOSTIC_CODE(0x004cba10, nfs::stl::ElementFree_4cba10);
NFS_BIND_CODE(0x004ccbb0, nfs::stl::ElementFree_4ccbb0);
NFS_DIAGNOSTIC_CODE(0x004ccbb0, nfs::stl::ElementFree_4ccbb0);
NFS_BIND_CODE(0x004ccdf0, nfs::stl::ElementFree_4ccdf0);
NFS_DIAGNOSTIC_CODE(0x004ccdf0, nfs::stl::ElementFree_4ccdf0);
NFS_BIND_CODE(0x004cd370, nfs::stl::ElementFree_4cd370);
NFS_DIAGNOSTIC_CODE(0x004cd370, nfs::stl::ElementFree_4cd370);
NFS_BIND_CODE(0x004cb770, nfs::audio::Clear_4cb770);
NFS_DIAGNOSTIC_CODE(0x004cb770, nfs::audio::Clear_4cb770);
NFS_BIND_CODE(0x004c7620, nfs::audio::BankSlotSystem_GetFreeSlot);
NFS_DIAGNOSTIC_CODE(0x004c7620, nfs::audio::BankSlotSystem_GetFreeSlot);
NFS_BIND_CODE(0x004d0c40, nfs::audio::DestroySlots_4d0c40);
NFS_DIAGNOSTIC_CODE(0x004d0c40, nfs::audio::DestroySlots_4d0c40);
NFS_BIND_CODE(0x004cea30, nfs::audio::RegisterSlots_4cea30);
NFS_DIAGNOSTIC_CODE(0x004cea30, nfs::audio::RegisterSlots_4cea30);
NFS_BIND_CODE(0x004c04e0, nfs::audio::ClearRecord_4c04e0);
NFS_DIAGNOSTIC_CODE(0x004c04e0, nfs::audio::ClearRecord_4c04e0);
