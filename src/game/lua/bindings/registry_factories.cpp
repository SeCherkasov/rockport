#include "game/lua/bindings/registry_lifecycle.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::lua {

struct BindingRegistry::Factory {
    BindingRegistry* volatile allocation;
    BindingRegistry* result;
    volatile bool ownsAllocation;
};

void BindingRegistry::AllocateAndInitialize(void* payload) {
    auto& factory = *static_cast<Factory*>(payload);
    auto* const allocation = static_cast<BindingRegistry*>(
        ::nfs::memory::runtime::Allocate(sizeof(BindingRegistry)));
    factory.allocation = allocation;
    factory.ownsAllocation = true;
    asm volatile("" ::: "memory");
    factory.result = allocation == nullptr ? nullptr : allocation->Initialize();
    BindingRegistryStorage() = factory.result;
    factory.ownsAllocation = false;
}

void BindingRegistry::ReleaseAllocation(void* payload) {
    auto& factory = *static_cast<Factory*>(payload);
    if (factory.ownsAllocation) {
        factory.ownsAllocation = false;
        asm volatile("" ::: "memory");
        ::nfs::memory::runtime::Release(factory.allocation);
    }
}

BindingRegistry* BindingRegistry::Create() {
    Factory factory{nullptr, nullptr, false};
    platform::RunWithRuntimeCleanup(AllocateAndInitialize, ReleaseAllocation, &factory);
    return factory.result;
}

struct SubscriptionRegistry::Factory {
    SubscriptionRegistry* volatile allocation;
    SubscriptionRegistry* result;
    volatile bool ownsAllocation;
};

void SubscriptionRegistry::AllocateAndInitialize(void* payload) {
    auto& factory = *static_cast<Factory*>(payload);
    auto* const allocation = static_cast<SubscriptionRegistry*>(
        ::nfs::memory::runtime::Allocate(sizeof(SubscriptionRegistry)));
    factory.allocation = allocation;
    factory.ownsAllocation = true;
    asm volatile("" ::: "memory");
    factory.result = allocation == nullptr ? nullptr : allocation->Initialize();
    SubscriptionRegistryStorage() = factory.result;
    factory.ownsAllocation = false;
}

void SubscriptionRegistry::ReleaseAllocation(void* payload) {
    auto& factory = *static_cast<Factory*>(payload);
    if (factory.ownsAllocation) {
        factory.ownsAllocation = false;
        asm volatile("" ::: "memory");
        ::nfs::memory::runtime::Release(factory.allocation);
    }
}

SubscriptionRegistry* SubscriptionRegistry::Create() {
    Factory factory{nullptr, nullptr, false};
    platform::RunWithRuntimeCleanup(AllocateAndInitialize, ReleaseAllocation, &factory);
    return factory.result;
}

}  // namespace nfs::lua

NFS_BIND_CODE(0x0061f750, nfs::lua::BindingRegistry::Create);
NFS_DIAGNOSTIC_CODE(0x0061f750, nfs::lua::BindingRegistry::Create);
NFS_BIND_CODE(0x0061f940, nfs::lua::SubscriptionRegistry::Create);
NFS_DIAGNOSTIC_CODE(0x0061f940, nfs::lua::SubscriptionRegistry::Create);
