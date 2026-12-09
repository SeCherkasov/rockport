#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/containers/ordered_tree.h"
#include "game/containers/word_vector.h"

namespace nfs::lua {

struct BinderyStorage {
    static void* Initialize();
    static void Release();
};

// Attribute class followed by its native procedure-name index.
struct BindingRegistry {
    void* attributeClass;
    containers::OrderedTreeStorage procedures;

    static BindingRegistry* Create();
    BindingRegistry* Initialize();
    void Populate();
    void Dispatch(volatile unsigned* holderCell);
    void Clear();
    static void ReleaseGlobal();

private:
    struct Factory;
    static void AllocateAndInitialize(void* payload);
    static void ReleaseAllocation(void* payload);
};
static_assert(sizeof(BindingRegistry) == 0x10);
static_assert(offsetof(BindingRegistry, procedures) == 4);

// Handler IDs belong to the message observer table. The tree owns each
// handler's argument records; the vector tracks registrations to unsubscribe.
struct SubscriptionRegistry {
    containers::OrderedTreeStorage records;
    stl::Vector handlers;

    static SubscriptionRegistry* Create();
    SubscriptionRegistry* Initialize();
    void Destroy();
    static void ReleaseGlobal();

private:
    struct Lifetime;
    struct Factory;
    static void AllocateAndInitialize(void* payload);
    static void ReleaseAllocation(void* payload);
    void UnsubscribeHandlers();
    void FreeHandlers();
    void FreeHandlers(unsigned* begin);
    void ClearRecords();
    void ReleaseRecords();
    void ReleaseRecords(containers::OrderedTreeLinks* head,
                        containers::OrderedTreeLinks* first);
    static void ConstructParts(void* payload);
    static void DestroyParts(void* payload);
    static void ReleasePart(void* payload);
    static void UnwindParts(void* payload);
};
static_assert(sizeof(SubscriptionRegistry) == 0x1c);
static_assert(offsetof(SubscriptionRegistry, handlers) == 0x0c);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern BindingRegistry* volatile bindingRegistryPublication __asm__("bindingRegistryPublication");
extern SubscriptionRegistry* volatile subscriptionRegistryPublication __asm__("subscriptionRegistryPublication");
#endif

inline BindingRegistry* volatile& BindingRegistryStorage() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<BindingRegistry* volatile*>(0x0091e0d8u);
#else
    return bindingRegistryPublication;
#endif
}

inline SubscriptionRegistry* volatile& SubscriptionRegistryStorage() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<SubscriptionRegistry* volatile*>(0x0091e0d0u);
#else
    return subscriptionRegistryPublication;
#endif
}

// Compatibility fronts for the remaining native factory/delete consumers.
void* NFS_THISCALL Construct_61f6d0(void* self);
void NFS_THISCALL ClearTree_61f170(void* self);
void NFS_THISCALL Fill_61d820(void* self);
void NFS_THISCALL Destroy_61f590(void* self);
void* NFS_THISCALL Construct_61f8a0(void* self);

}  // namespace nfs::lua
