#include "game/audio/banks/aems_manager.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
void* NFS_THISCALL EAXAemsManager_EAXAemsManager(void* self) {
    return static_cast<AemsManager*>(self)->Construct();
}

void NFS_THISCALL Destroy_4cd3a0(void* self) {
    static_cast<AemsManager*>(self)->Destroy();
}
}  // namespace nfs::audio

namespace nfs::audio {
void NFS_THISCALL EAXAemsManager_Init(void* self) {
    static_cast<AemsManager*>(self)->Initialize();
}

void NFS_THISCALL InitializeSlots_4d0cd0(void* self, unsigned ignored) {
    static_cast<AemsManager*>(self)->InitializeSlots(ignored);
}

void NFS_THISCALL DestroySlots_4d0d30(void* self, int ignored) {
    static_cast<AemsManager*>(self)->ReleaseSlots(ignored);
}

void NFS_THISCALL ResetBankLoadParams_4d12d0(void* self) {
    static_cast<AemsManager*>(self)->ResetLoads();
}

int NFS_THISCALL AddBankListing_4ca7c0(void* self, void* request) {
    return static_cast<AemsManager*>(self)->AddListing(
        static_cast<const AemsLoadRequest*>(request));
}

void NFS_THISCALL RemoveBankListing_4cfac0(void* self, int index) {
    static_cast<AemsManager*>(self)->RemoveListing(index);
}

int NFS_THISCALL FindEntry_4af470(
    const void* self, unsigned first, unsigned second,
    unsigned third, unsigned fourth) {
    return static_cast<const AemsManager*>(self)->FindListing(
        first, second, third, fourth);
}

int NFS_THISCALL Find_4af4b0(
    void* self, unsigned first, unsigned second,
    unsigned third, unsigned fourth) {
    return static_cast<AemsManager*>(self)->FindLoadedListing(
        first, second, third, fourth);
}

bool NFS_THISCALL Pending_4af2d0(void* self) {
    return static_cast<AemsManager*>(self)->HasPendingLoads();
}

void NFS_THISCALL QueueFileLoad_4ce960(void* self, void* request, int wanted) {
    static_cast<AemsManager*>(self)->QueueFileLoad(
        static_cast<const AemsLoadRequest*>(request), wanted);
}

void QueueLoad_4cefb0(
    unsigned first, unsigned second, unsigned third,
    unsigned fourth, unsigned folder, unsigned state) {
    AemsManager::QueueLoad(first, second, third, fourth, folder, state);
}

int NFS_THISCALL BeginLoad_4cffa0(void* self) {
    return static_cast<AemsManager*>(self)->BeginCurrentLoad();
}

void NFS_THISCALL EAXAemsManager_SetupNextLoad(void* self) {
    static_cast<AemsManager*>(self)->SetupNextLoad();
}

void NFS_THISCALL EAXAemsManager_Update(void* self) {
    static_cast<AemsManager*>(self)->Update();
}

void NFS_THISCALL ReleaseSlot_4d0a60(void* self, int index) {
    static_cast<AemsManager*>(self)->UnloadListing(index);
}

// Native exposes the lookup EAX on a miss and the unload's incidental EAX
// on a hit. Keep that physical transport outside the void semantic API.
__attribute__((naked)) int NFS_THISCALL UnloadByKey_4d0c00(
    void*, unsigned, unsigned, unsigned, unsigned) {
    __asm__ volatile(
        "push %%esi\n\t"
        "mov %%ecx, %%esi\n\t"
        "push 0x14(%%esp)\n\t"
        "push 0x14(%%esp)\n\t"
        "push 0x14(%%esp)\n\t"
        "push 0x14(%%esp)\n\t"
        "call %P0\n\t"
        "cmp $-1, %%eax\n\t"
        "je 1f\n\t"
        "push %%eax\n\t"
        "mov %%esi, %%ecx\n\t"
        "call %P1\n\t"
        "1: pop %%esi\n\t"
        "ret $0x10"
        :: "i"(&FindEntry_4af470), "i"(&ReleaseSlot_4d0a60));
    __builtin_unreachable();
}

void NFS_THISCALL AddEventSystem_4ca660(
    void* self, unsigned index, unsigned folder) {
    static_cast<AemsManager*>(self)->LoadEventSystem(index, folder);
}

void EAXAemsManager_EvtSysLoadCallback(unsigned index) {
    AemsManager::EventSystemLoadCallback(index);
}

void BindCurrent_4ca790() {
    AemsManager::BindCurrentEventSystem();
}

void StepLoadTask_4cfbe0(void* record) {
    AemsManager::LoadCallback(record);
}

void* AllocResident_4cfb20(int size) {
    return AemsManager::AllocateResident(size);
}

unsigned Advance_4af3b0(unsigned ignored, unsigned amount) {
    return AemsManager::AdvanceResident(ignored, amount);
}

void NFS_THISCALL MarkCurrent_4af350(void* self) {
    static_cast<void>(self);
    AemsManager::MarkCurrentLoaded();
}

void NFS_THISCALL EAXAemsManager_ResolveCurrentDataMemory(void* self) {
    static_cast<void>(self);
    AemsManager::ReleaseCurrentData();
}

void NFS_THISCALL Close_4af330(void* self) {
    static_cast<AemsManager*>(self)->CloseReleasedDescriptor();
}

void NFS_THISCALL RemoveMatching_4c91d0(void* self, void* request) {
    static_cast<PendingLoads*>(self)->RemoveMatching(
        static_cast<const AemsLoadRequest*>(request));
}

void NFS_THISCALL RegroupNodes_4ca2e0(
    void* self, void* first, void* second,
    unsigned third, unsigned fourth) {
    static_cast<PendingLoads*>(self)->RemoveRelated(
        reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second),
        third, fourth);
}
}  // namespace nfs::audio

namespace nfs::stl {
unsigned NFS_THISCALL ListIncsize_4cd0a0(void* self, unsigned amount) {
    return static_cast<audio::PendingLoads*>(self)->IncreaseSize(amount);
}
}  // namespace nfs::stl

NFS_BIND_CODE(0x004cf990, nfs::audio::EAXAemsManager_EAXAemsManager);
NFS_DIAGNOSTIC_CODE(0x004cf990, nfs::audio::EAXAemsManager_EAXAemsManager);
NFS_BIND_CODE(0x004cd3a0, nfs::audio::Destroy_4cd3a0);
NFS_DIAGNOSTIC_CODE(0x004cd3a0, nfs::audio::Destroy_4cd3a0);
NFS_BIND_CODE(0x004d1a60, nfs::audio::EAXAemsManager_Init);
NFS_DIAGNOSTIC_CODE(0x004d1a60, nfs::audio::EAXAemsManager_Init);
NFS_BIND_CODE(0x004d0cd0, nfs::audio::InitializeSlots_4d0cd0);
NFS_DIAGNOSTIC_CODE(0x004d0cd0, nfs::audio::InitializeSlots_4d0cd0);
NFS_BIND_CODE(0x004d0d30, nfs::audio::DestroySlots_4d0d30);
NFS_DIAGNOSTIC_CODE(0x004d0d30, nfs::audio::DestroySlots_4d0d30);
NFS_BIND_CODE(0x004d12d0, nfs::audio::ResetBankLoadParams_4d12d0);
NFS_DIAGNOSTIC_CODE(0x004d12d0, nfs::audio::ResetBankLoadParams_4d12d0);
NFS_BIND_CODE(0x004ca7c0, nfs::audio::AddBankListing_4ca7c0);
NFS_DIAGNOSTIC_CODE(0x004ca7c0, nfs::audio::AddBankListing_4ca7c0);
NFS_BIND_CODE(0x004cfac0, nfs::audio::RemoveBankListing_4cfac0);
NFS_DIAGNOSTIC_CODE(0x004cfac0, nfs::audio::RemoveBankListing_4cfac0);
NFS_BIND_CODE(0x004af470, nfs::audio::FindEntry_4af470);
NFS_DIAGNOSTIC_CODE(0x004af470, nfs::audio::FindEntry_4af470);
NFS_BIND_CODE(0x004af4b0, nfs::audio::Find_4af4b0);
NFS_DIAGNOSTIC_CODE(0x004af4b0, nfs::audio::Find_4af4b0);
NFS_BIND_CODE(0x004af2d0, nfs::audio::Pending_4af2d0);
NFS_DIAGNOSTIC_CODE(0x004af2d0, nfs::audio::Pending_4af2d0);
NFS_BIND_CODE(0x004ce960, nfs::audio::QueueFileLoad_4ce960);
NFS_DIAGNOSTIC_CODE(0x004ce960, nfs::audio::QueueFileLoad_4ce960);
NFS_BIND_CODE(0x004cefb0, nfs::audio::QueueLoad_4cefb0);
NFS_DIAGNOSTIC_CODE(0x004cefb0, nfs::audio::QueueLoad_4cefb0);
NFS_BIND_CODE(0x004cffa0, nfs::audio::BeginLoad_4cffa0);
NFS_DIAGNOSTIC_CODE(0x004cffa0, nfs::audio::BeginLoad_4cffa0);
NFS_BIND_CODE(0x004d0230, nfs::audio::EAXAemsManager_SetupNextLoad);
NFS_DIAGNOSTIC_CODE(0x004d0230, nfs::audio::EAXAemsManager_SetupNextLoad);
NFS_BIND_CODE(0x004d02e0, nfs::audio::EAXAemsManager_Update);
NFS_DIAGNOSTIC_CODE(0x004d02e0, nfs::audio::EAXAemsManager_Update);
NFS_BIND_CODE(0x004d0a60, nfs::audio::ReleaseSlot_4d0a60);
NFS_DIAGNOSTIC_CODE(0x004d0a60, nfs::audio::ReleaseSlot_4d0a60);
NFS_BIND_CODE(0x004d0c00, nfs::audio::UnloadByKey_4d0c00);
NFS_DIAGNOSTIC_CODE(0x004d0c00, nfs::audio::UnloadByKey_4d0c00);
NFS_BIND_CODE(0x004ca660, nfs::audio::AddEventSystem_4ca660);
NFS_DIAGNOSTIC_CODE(0x004ca660, nfs::audio::AddEventSystem_4ca660);
NFS_BIND_CODE(0x004af320, nfs::audio::EAXAemsManager_EvtSysLoadCallback);
NFS_DIAGNOSTIC_CODE(0x004af320, nfs::audio::EAXAemsManager_EvtSysLoadCallback);
NFS_BIND_CODE(0x004ca790, nfs::audio::BindCurrent_4ca790);
NFS_DIAGNOSTIC_CODE(0x004ca790, nfs::audio::BindCurrent_4ca790);
NFS_BIND_CODE(0x004cfbe0, nfs::audio::StepLoadTask_4cfbe0);
NFS_DIAGNOSTIC_CODE(0x004cfbe0, nfs::audio::StepLoadTask_4cfbe0);
NFS_BIND_CODE(0x004cfb20, nfs::audio::AllocResident_4cfb20);
NFS_DIAGNOSTIC_CODE(0x004cfb20, nfs::audio::AllocResident_4cfb20);
NFS_BIND_CODE(0x004af3b0, nfs::audio::Advance_4af3b0);
NFS_DIAGNOSTIC_CODE(0x004af3b0, nfs::audio::Advance_4af3b0);
NFS_BIND_CODE(0x004af350, nfs::audio::MarkCurrent_4af350);
NFS_DIAGNOSTIC_CODE(0x004af350, nfs::audio::MarkCurrent_4af350);
NFS_BIND_CODE(0x004af3e0, nfs::audio::EAXAemsManager_ResolveCurrentDataMemory);
NFS_DIAGNOSTIC_CODE(0x004af3e0, nfs::audio::EAXAemsManager_ResolveCurrentDataMemory);
NFS_BIND_CODE(0x004af330, nfs::audio::Close_4af330);
NFS_DIAGNOSTIC_CODE(0x004af330, nfs::audio::Close_4af330);
NFS_BIND_CODE(0x004c91d0, nfs::audio::RemoveMatching_4c91d0);
NFS_DIAGNOSTIC_CODE(0x004c91d0, nfs::audio::RemoveMatching_4c91d0);
NFS_BIND_CODE(0x004ca2e0, nfs::audio::RegroupNodes_4ca2e0);
NFS_DIAGNOSTIC_CODE(0x004ca2e0, nfs::audio::RegroupNodes_4ca2e0);
NFS_BIND_CODE(0x004cd0a0, nfs::stl::ListIncsize_4cd0a0);
NFS_DIAGNOSTIC_CODE(0x004cd0a0, nfs::stl::ListIncsize_4cd0a0);
