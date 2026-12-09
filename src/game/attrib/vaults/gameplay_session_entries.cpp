#include "game/attrib/vaults/gameplay_manager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::race {
void NFS_THISCALL GManager_RestorePursuitBreakerIcons(void* self, int key) {
    static_cast<attrib::GameplayManager*>(self)->RestorePursuitBreakerIcons(key);
}
unsigned NFS_THISCALL ClearStockCars_5ebf90(void* self) {
    return static_cast<attrib::GameplayManager*>(self)->ClearStockCars();
}
unsigned char NFS_THISCALL GetHasPendingSMS_5edfc0(void* self) {
    return static_cast<attrib::GameplayManager*>(self)->GetHasPendingSMS();
}
void NFS_THISCALL ReserveStockCar_5f6490(void* self, const char* name) {
    attrib::GameplayManager::ReserveStockCar(static_cast<attrib::GameplayManager*>(self), name);
}
void NFS_THISCALL BeginGameplay_603500(void* self) {
    static_cast<attrib::GameplayManager*>(self)->BeginGameplay();
}
void NFS_THISCALL Update_6036c0(void* self, unsigned carried) {
    static_cast<attrib::GameplayManager*>(self)->UpdateEncoded(carried);
}
}  // namespace nfs::race

NFS_BIND_CODE(0x005e48f0, nfs::race::GManager_RestorePursuitBreakerIcons);
NFS_DIAGNOSTIC_CODE(0x005e48f0, nfs::race::GManager_RestorePursuitBreakerIcons);
NFS_BIND_CODE(0x005ebf90, nfs::race::ClearStockCars_5ebf90);
NFS_DIAGNOSTIC_CODE(0x005ebf90, nfs::race::ClearStockCars_5ebf90);
NFS_BIND_CODE(0x005edfc0, nfs::race::GetHasPendingSMS_5edfc0);
NFS_DIAGNOSTIC_CODE(0x005edfc0, nfs::race::GetHasPendingSMS_5edfc0);
NFS_BIND_CODE(0x005f6490, nfs::race::ReserveStockCar_5f6490);
NFS_DIAGNOSTIC_CODE(0x005f6490, nfs::race::ReserveStockCar_5f6490);
NFS_BIND_CODE(0x00603500, nfs::race::BeginGameplay_603500);
NFS_DIAGNOSTIC_CODE(0x00603500, nfs::race::BeginGameplay_603500);
NFS_BIND_CODE(0x006036c0, nfs::race::Update_6036c0);
NFS_DIAGNOSTIC_CODE(0x006036c0, nfs::race::Update_6036c0);
