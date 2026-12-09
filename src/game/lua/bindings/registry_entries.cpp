#include "game/memory/runtime_memory.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/lua/bindings/registry_lifecycle.h"

#include "core/hook.h"
#include "core/original_data/shared/objects.h"


namespace nfs::lua {

void BindingRegistry::ReleaseGlobal() {
    auto& cell = BindingRegistryStorage();
    BindingRegistry* const registry = cell;
    if (registry != nullptr) {
        registry->Clear();
        ::nfs::memory::runtime::Release(registry);
    }
    cell = nullptr;
}

void SubscriptionRegistry::ReleaseGlobal() {
    auto& cell = SubscriptionRegistryStorage();
    SubscriptionRegistry* const registry = cell;
    if (registry != nullptr) {
        registry->Destroy();
        ::nfs::memory::runtime::Release(registry);
    }
    cell = nullptr;
}

void* NFS_THISCALL Construct_61f6d0(void* self) {
    return static_cast<BindingRegistry*>(self)->Initialize();
}

void NFS_THISCALL ClearTree_61f170(void* self) {
    static_cast<BindingRegistry*>(self)->Clear();
}
void NFS_THISCALL Fill_61d820(void* self) {
    static_cast<BindingRegistry*>(self)->Populate();
}
void NFS_THISCALL Destroy_61f590(void* self) {
    static_cast<SubscriptionRegistry*>(self)->Destroy();
}
void* NFS_THISCALL Construct_61f8a0(void* self) {
    return static_cast<SubscriptionRegistry*>(self)->Initialize();
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x0061f170, nfs::lua::ClearTree_61f170);
NFS_DIAGNOSTIC_CODE(0x0061f170, nfs::lua::ClearTree_61f170);
NFS_BIND_CODE(0x0061d820, nfs::lua::Fill_61d820);
NFS_DIAGNOSTIC_CODE(0x0061d820, nfs::lua::Fill_61d820);
NFS_BIND_CODE(0x0061f590, nfs::lua::Destroy_61f590);
NFS_DIAGNOSTIC_CODE(0x0061f590, nfs::lua::Destroy_61f590);
NFS_BIND_CODE(0x0061f8a0, nfs::lua::Construct_61f8a0);
NFS_DIAGNOSTIC_CODE(0x0061f8a0, nfs::lua::Construct_61f8a0);
NFS_BIND_CODE(0x0061f7b0, nfs::lua::BindingRegistry::ReleaseGlobal);
NFS_DIAGNOSTIC_CODE(0x0061f7b0, nfs::lua::BindingRegistry::ReleaseGlobal);
NFS_BIND_CODE(0x0061f9a0, nfs::lua::SubscriptionRegistry::ReleaseGlobal);
NFS_DIAGNOSTIC_CODE(0x0061f9a0, nfs::lua::SubscriptionRegistry::ReleaseGlobal);

NFS_BIND_CODE(0x0061f6d0, nfs::lua::Construct_61f6d0);
NFS_DIAGNOSTIC_CODE(0x0061f6d0, nfs::lua::Construct_61f6d0);

NFS_BIND_CODE(0x0061f1b0,
    nfs::memory::DeleteOwnedStorage<0x0061f1b0, &nfs::lua::ClearTree_61f170>);
NFS_DIAGNOSTIC_CODE(0x0061f1b0,
    nfs::memory::DeleteOwnedStorage<0x0061f1b0, &nfs::lua::ClearTree_61f170>);
