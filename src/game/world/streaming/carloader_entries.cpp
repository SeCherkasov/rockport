#include "game/world/streaming/carloader.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::world {
void* NFS_THISCALL FindLoadedSolidPack_7487e0(void* self, const char* name) {
    return static_cast<::nfs::world::CarLoader*>(self)->FindLoadedSolidPack(name);
}
}

namespace nfs::world {
void* NFS_THISCALL FindLoadedTexturePack_748820(void* self,
                                                const char* name) {
    return static_cast<::nfs::world::CarLoader*>(self)->FindLoadedTexturePack(name);
}
}

namespace nfs::world {
int NFS_THISCALL CarLoader_MakeSpaceInCarMemoryPool(void* self, int wanted, int wantedTotal,
                                        char settle) {
    return static_cast<::nfs::world::CarLoader*>(self)->MakeSpaceInCarMemoryPool(wanted, wantedTotal, settle);
}
}

namespace nfs::world {
void* NFS_THISCALL CarLoader_AllocateRideInfo(void* self, void* first, void* second) {
    return static_cast<::nfs::world::CarLoader*>(self)->AllocateRideInfo(first, second);
}
}

namespace nfs::car {
void NFS_THISCALL LoadedSkinCallback_75c660(void* self, void* record) {
    static_cast<::nfs::world::CarLoader*>(self)->LoadedSkin(record);
}
}

namespace nfs::world {
void NFS_THISCALL CarLoader_ServiceLoading(void* self) {
    static_cast<::nfs::world::CarLoader*>(self)->ServiceLoading();
}
}

namespace nfs::sweep19 {
void* NFS_THISCALL CarLoader_AllocateSolidPack(void* self, void* name) {
    return static_cast<::nfs::world::CarLoader*>(self)->AllocateSolidPack(static_cast<const char*>(name));
}
}

namespace nfs::sweep19 {
int NFS_THISCALL CarLoader_LoadTexturePack(void* self, void* record, void* reload) {
    return static_cast<::nfs::world::CarLoader*>(self)->LoadTexturePack(static_cast<::nfs::world::CarTexturePack*>(record), reload != nullptr);
}
}

namespace nfs::world {
void NFS_THISCALL CarLoader_LoadSolidPack(void* self, void* request, void* source) {
    static_cast<::nfs::world::CarLoader*>(self)->LoadSolidPack(static_cast<::nfs::world::CarSolidPack*>(request), source != nullptr);
}
}

namespace nfs::sweep03 {
void NFS_THISCALL CarLoader_LoadedWheelModelsCallback(void* self) {
    static_cast<::nfs::world::CarLoader*>(self)->LoadedWheelModels();
}
}

namespace nfs::sweep03 {
void NFS_THISCALL CarLoader_LoadedWheelTexturesCallback(void* self) {
    static_cast<::nfs::world::CarLoader*>(self)->LoadedWheelTextures();
}
}

namespace nfs::world {
int NFS_THISCALL CarLoader_UnloadSolidPack(void* self, void* record) {
    return static_cast<::nfs::world::CarLoader*>(self)->UnloadSolidPack(static_cast<::nfs::world::CarSolidPack*>(record));
}
}

namespace nfs::world {
int NFS_THISCALL DropSlotRecord_752fe0(void* self, void* slot) {
    return static_cast<::nfs::world::CarLoader*>(self)->DropSlotRecord(slot);
}
}

namespace nfs::world {
int NFS_THISCALL CarLoader_UnloadSkinTemporaries(void* self, void* record,
                                              int force) {
    return static_cast<::nfs::world::CarLoader*>(self)->UnloadSkinTemporaries(record, force);
}
}

namespace nfs::world {
void NFS_THISCALL CarLoader_UnloadAllSkinTemporaries(void* self) {
    static_cast<::nfs::world::CarLoader*>(self)->UnloadAllSkinTemporaries();
}
}

namespace nfs::world {
bool NFS_THISCALL CarLoader_MakeSpaceInPool(void* self, void* request) {
    return static_cast<::nfs::world::CarLoader*>(self)->MakeSpaceInPool(reinterpret_cast<unsigned>(request));
}
}

namespace nfs::world {
int NFS_THISCALL CarLoader_UnloadWheel(void* self, void* record) {
    return static_cast<::nfs::world::CarLoader*>(self)->UnloadWheel(record);
}
}

namespace nfs::world {
int NFS_THISCALL CarLoader_UnloadSkinPerms(void* self, void* record) {
    return static_cast<::nfs::world::CarLoader*>(self)->UnloadSkinPerms(record);
}
}

namespace nfs::world {
int NFS_THISCALL ReleaseRecordAndHandle_759c20(void* self, void* record) {
    return static_cast<::nfs::world::CarLoader*>(self)->ReleaseRecordAndHandle(record);
}
}

namespace nfs::world {
int NFS_THISCALL CarLoader_UnloadRideInfo(void* self, void* link, int ask) {
    return static_cast<::nfs::world::CarLoader*>(self)->UnloadRideInfo(link, ask);
}
}

namespace nfs::world {
void NFS_THISCALL ReleaseEveryEntry_759df0(void* self) {
    static_cast<::nfs::world::CarLoader*>(self)->ReleaseEveryEntry();
}
}

namespace nfs::world {
int NFS_THISCALL CarLoader_RemoveSomethingFromCarMemoryPool(void* self, int deeper) {
    return static_cast<::nfs::world::CarLoader*>(self)->RemoveSomethingFromCarMemoryPool(deeper);
}
}

namespace nfs::world {
int NFS_THISCALL CarLoader_LoadAllWheelModels(void* self) {
    return static_cast<::nfs::world::CarLoader*>(self)->LoadAllWheelModels();
}
}

namespace nfs::world {
int NFS_THISCALL CarLoader_LoadAllWheelTextures(void* self) {
    return static_cast<::nfs::world::CarLoader*>(self)->LoadAllWheelTextures();
}
}

namespace nfs::world {
int NFS_THISCALL CarLoader_LoadSkin(void* self, void* record, int own) {
    return static_cast<::nfs::world::CarLoader*>(self)->LoadSkin(record, own);
}
}

namespace nfs::world {
void NFS_THISCALL CarLoader_CompositeSkin(void* self, void* link) {
    static_cast<::nfs::world::CarLoader*>(self)->CompositeSkin(link);
}
}

namespace nfs::world {
void NFS_THISCALL CarLoader_UnloadEverything(void* self) {
    static_cast<::nfs::world::CarLoader*>(self)->UnloadEverything();
}
}

namespace nfs::world {
void NFS_THISCALL CarLoader_UnloadUnallocatedRideInfos(void* self, int allowed) {
    static_cast<::nfs::world::CarLoader*>(self)->UnloadUnallocatedRideInfos(allowed);
}
}

namespace nfs::world {
void NFS_THISCALL CarLoader_SetMemoryPoolSize(void* self, int wanted) {
    static_cast<::nfs::world::CarLoader*>(self)->SetMemoryPoolSize(wanted);
}
}

namespace nfs::car {
void NFS_THISCALL CarLoader_SetLoadingMode(void* self, void* first, void* second) {
    static_cast<::nfs::world::CarLoader*>(self)->SetLoadingMode(reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second));
}
}

namespace nfs::car {
int NFS_THISCALL Release_73a7b0(void* self, void* block) {
    return static_cast<::nfs::world::CarLoader*>(self)->ReleaseRideInfo(block);
}
}

namespace nfs::car {
void RunPendingLoad_73aa90(void* loader) {
    static_cast<::nfs::world::CarLoader*>(loader)->RunPendingLoad();
}
}

namespace nfs::world {
void* NFS_THISCALL ConstructListHeads_757250(void* self) {
    return ::nfs::world::CarLoader::Construct(self);
}
}

NFS_BIND_CODE(0x007487e0, nfs::world::FindLoadedSolidPack_7487e0);
NFS_DIAGNOSTIC_CODE(0x007487e0, nfs::world::FindLoadedSolidPack_7487e0);
NFS_BIND_CODE(0x00748820, nfs::world::FindLoadedTexturePack_748820);
NFS_DIAGNOSTIC_CODE(0x00748820, nfs::world::FindLoadedTexturePack_748820);
NFS_BIND_CODE(0x00759ff0, nfs::world::CarLoader_MakeSpaceInCarMemoryPool);
NFS_DIAGNOSTIC_CODE(0x00759ff0, nfs::world::CarLoader_MakeSpaceInCarMemoryPool);
NFS_BIND_CODE(0x0075bb40, nfs::world::CarLoader_AllocateRideInfo);
NFS_DIAGNOSTIC_CODE(0x0075bb40, nfs::world::CarLoader_AllocateRideInfo);
NFS_BIND_CODE(0x0075c660, nfs::car::LoadedSkinCallback_75c660);
NFS_DIAGNOSTIC_CODE(0x0075c660, nfs::car::LoadedSkinCallback_75c660);
NFS_BIND_CODE(0x0075bed0, nfs::world::CarLoader_ServiceLoading);
NFS_DIAGNOSTIC_CODE(0x0075bed0, nfs::world::CarLoader_ServiceLoading);
NFS_BIND_CODE(0x00752e00, nfs::sweep19::CarLoader_AllocateSolidPack);
NFS_DIAGNOSTIC_CODE(0x00752e00, nfs::sweep19::CarLoader_AllocateSolidPack);
NFS_BIND_CODE(0x0075b400, nfs::sweep19::CarLoader_LoadTexturePack);
NFS_DIAGNOSTIC_CODE(0x0075b400, nfs::sweep19::CarLoader_LoadTexturePack);
NFS_BIND_CODE(0x0075b320, nfs::world::CarLoader_LoadSolidPack);
NFS_DIAGNOSTIC_CODE(0x0075b320, nfs::world::CarLoader_LoadSolidPack);
NFS_BIND_CODE(0x007484a0, nfs::sweep03::CarLoader_LoadedWheelModelsCallback);
NFS_DIAGNOSTIC_CODE(0x007484a0, nfs::sweep03::CarLoader_LoadedWheelModelsCallback);
NFS_BIND_CODE(0x007484e0, nfs::sweep03::CarLoader_LoadedWheelTexturesCallback);
NFS_DIAGNOSTIC_CODE(0x007484e0, nfs::sweep03::CarLoader_LoadedWheelTexturesCallback);
NFS_BIND_CODE(0x00752e90, nfs::world::CarLoader_UnloadSolidPack);
NFS_DIAGNOSTIC_CODE(0x00752e90, nfs::world::CarLoader_UnloadSolidPack);
NFS_BIND_CODE(0x00752fe0, nfs::world::DropSlotRecord_752fe0);
NFS_DIAGNOSTIC_CODE(0x00752fe0, nfs::world::DropSlotRecord_752fe0);
NFS_BIND_CODE(0x00759ad0, nfs::world::CarLoader_UnloadSkinTemporaries);
NFS_DIAGNOSTIC_CODE(0x00759ad0, nfs::world::CarLoader_UnloadSkinTemporaries);
NFS_BIND_CODE(0x00759e20, nfs::world::CarLoader_UnloadAllSkinTemporaries);
NFS_DIAGNOSTIC_CODE(0x00759e20, nfs::world::CarLoader_UnloadAllSkinTemporaries);
NFS_BIND_CODE(0x0075be90, nfs::world::CarLoader_MakeSpaceInPool);
NFS_DIAGNOSTIC_CODE(0x0075be90, nfs::world::CarLoader_MakeSpaceInPool);
NFS_BIND_CODE(0x00759990, nfs::world::CarLoader_UnloadWheel);
NFS_DIAGNOSTIC_CODE(0x00759990, nfs::world::CarLoader_UnloadWheel);
NFS_BIND_CODE(0x00759ba0, nfs::world::CarLoader_UnloadSkinPerms);
NFS_DIAGNOSTIC_CODE(0x00759ba0, nfs::world::CarLoader_UnloadSkinPerms);
NFS_BIND_CODE(0x00759c20, nfs::world::ReleaseRecordAndHandle_759c20);
NFS_DIAGNOSTIC_CODE(0x00759c20, nfs::world::ReleaseRecordAndHandle_759c20);
NFS_BIND_CODE(0x00759c60, nfs::world::CarLoader_UnloadRideInfo);
NFS_DIAGNOSTIC_CODE(0x00759c60, nfs::world::CarLoader_UnloadRideInfo);
NFS_BIND_CODE(0x00759df0, nfs::world::ReleaseEveryEntry_759df0);
NFS_DIAGNOSTIC_CODE(0x00759df0, nfs::world::ReleaseEveryEntry_759df0);
NFS_BIND_CODE(0x00759f00, nfs::world::CarLoader_RemoveSomethingFromCarMemoryPool);
NFS_DIAGNOSTIC_CODE(0x00759f00, nfs::world::CarLoader_RemoveSomethingFromCarMemoryPool);
NFS_BIND_CODE(0x0075b540, nfs::world::CarLoader_LoadAllWheelModels);
NFS_DIAGNOSTIC_CODE(0x0075b540, nfs::world::CarLoader_LoadAllWheelModels);
NFS_BIND_CODE(0x0075b640, nfs::world::CarLoader_LoadAllWheelTextures);
NFS_DIAGNOSTIC_CODE(0x0075b640, nfs::world::CarLoader_LoadAllWheelTextures);
NFS_BIND_CODE(0x0075b930, nfs::world::CarLoader_LoadSkin);
NFS_DIAGNOSTIC_CODE(0x0075b930, nfs::world::CarLoader_LoadSkin);
NFS_BIND_CODE(0x0075ba50, nfs::world::CarLoader_CompositeSkin);
NFS_DIAGNOSTIC_CODE(0x0075ba50, nfs::world::CarLoader_CompositeSkin);
NFS_BIND_CODE(0x0075bde0, nfs::world::CarLoader_UnloadEverything);
NFS_DIAGNOSTIC_CODE(0x0075bde0, nfs::world::CarLoader_UnloadEverything);
NFS_BIND_CODE(0x0075be60, nfs::world::CarLoader_UnloadUnallocatedRideInfos);
NFS_DIAGNOSTIC_CODE(0x0075be60, nfs::world::CarLoader_UnloadUnallocatedRideInfos);
NFS_BIND_CODE(0x0075c550, nfs::world::CarLoader_SetMemoryPoolSize);
NFS_DIAGNOSTIC_CODE(0x0075c550, nfs::world::CarLoader_SetMemoryPoolSize);
NFS_BIND_CODE(0x0073a420, nfs::car::CarLoader_SetLoadingMode);
NFS_DIAGNOSTIC_CODE(0x0073a420, nfs::car::CarLoader_SetLoadingMode);
NFS_BIND_CODE(0x0073a7b0, nfs::car::Release_73a7b0);
NFS_DIAGNOSTIC_CODE(0x0073a7b0, nfs::car::Release_73a7b0);
NFS_BIND_CODE(0x0073aa90, nfs::car::RunPendingLoad_73aa90);
NFS_DIAGNOSTIC_CODE(0x0073aa90, nfs::car::RunPendingLoad_73aa90);
NFS_BIND_CODE(0x00757250, nfs::world::ConstructListHeads_757250);
NFS_DIAGNOSTIC_CODE(0x00757250, nfs::world::ConstructListHeads_757250);

namespace nfs::world {
template<unsigned Target>
void RunOnLoader_748ab0() {
    if constexpr (Target == 0x007484a0u) CarLoader::Current().LoadedWheelModels();
    else CarLoader::Current().LoadedWheelTextures();
}
void NFS_THISCALL ClearAndService_75c1d0(void* self) {
    static_cast<CarLoader*>(self)->ClearAndService();
}
}
namespace nfs::car {
void CarLoader_LoadedCarCallbackBridge(void* task) {
    ::nfs::world::CarLoader::LoadedCar(task);
}
}
NFS_BIND_CODE(0x00748ab0, nfs::world::RunOnLoader_748ab0<0x007484a0u>);
NFS_DIAGNOSTIC_CODE(0x00748ab0, nfs::world::RunOnLoader_748ab0<0x007484a0u>);
NFS_BIND_CODE(0x00748ac0, nfs::world::RunOnLoader_748ab0<0x007484e0u>);
NFS_DIAGNOSTIC_CODE(0x00748ac0, nfs::world::RunOnLoader_748ab0<0x007484e0u>);
NFS_BIND_CODE(0x0075c1d0, nfs::world::ClearAndService_75c1d0);
NFS_DIAGNOSTIC_CODE(0x0075c1d0, nfs::world::ClearAndService_75c1d0);
NFS_BIND_CODE(0x0075c650, nfs::world::ClearAndService_75c1d0);
NFS_DIAGNOSTIC_CODE(0x0075c650, nfs::world::ClearAndService_75c1d0);
NFS_BIND_CODE(0x0073ab20, nfs::car::CarLoader_LoadedCarCallbackBridge);
NFS_DIAGNOSTIC_CODE(0x0073ab20, nfs::car::CarLoader_LoadedCarCallbackBridge);

namespace nfs::sweep19 {
void* NFS_THISCALL LoadedTexturePack_LoadedTexturePack(void* self, void* name, void* budget) {
    return world::CarTexturePack::Construct(self, static_cast<const char*>(name),
                                           reinterpret_cast<unsigned>(budget));
}
void* NFS_THISCALL CarLoader_AllocateTexturePack(void* self, void* name, void* budget) {
    return static_cast<world::CarLoader*>(self)->AllocateTexturePack(
        static_cast<const char*>(name), reinterpret_cast<unsigned>(budget));
}
}
namespace nfs::world {
int NFS_THISCALL DropHandleIfUnused_752f80(void* self, void* record) {
    (void)self;
    return CarLoader::DropTexturePackIfUnused(static_cast<CarTexturePack*>(record));
}
int NFS_THISCALL PackUnusedEntries_757610(void* self, void** scratch,
                                        int capacity, void** entries, int count) {
    (void)self;
    (void)capacity;  // The original reads neither self nor capacity.
    return CarLoader::ReleaseUnusedSkinLayers(scratch, entries, count);
}
}
namespace nfs::file {
int NFS_THISCALL CarLoader_LoadAllTexturesFromPack(void* self, void* context, int mode) {
    return static_cast<world::CarLoader*>(self)->LoadAllTexturesFromPack(context, mode);
}
}
NFS_BIND_CODE(0x007482d0, nfs::sweep19::LoadedTexturePack_LoadedTexturePack);
NFS_DIAGNOSTIC_CODE(0x007482d0, nfs::sweep19::LoadedTexturePack_LoadedTexturePack);
NFS_BIND_CODE(0x00752f00, nfs::sweep19::CarLoader_AllocateTexturePack);
NFS_DIAGNOSTIC_CODE(0x00752f00, nfs::sweep19::CarLoader_AllocateTexturePack);
NFS_BIND_CODE(0x00752f80, nfs::world::DropHandleIfUnused_752f80);
NFS_DIAGNOSTIC_CODE(0x00752f80, nfs::world::DropHandleIfUnused_752f80);
NFS_BIND_CODE(0x00757610, nfs::world::PackUnusedEntries_757610);
NFS_DIAGNOSTIC_CODE(0x00757610, nfs::world::PackUnusedEntries_757610);
NFS_BIND_CODE(0x0075b7a0, nfs::file::CarLoader_LoadAllTexturesFromPack);
NFS_DIAGNOSTIC_CODE(0x0075b7a0, nfs::file::CarLoader_LoadAllTexturesFromPack);
