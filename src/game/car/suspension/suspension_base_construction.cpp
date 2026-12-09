#include "game/attrib/keys/reference_key.h"
#include "game/attrib/behavior_component.h"
#include "game/car/suspension/suspension_base.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/hook.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstdint>

namespace nfs::attrib {
struct Lookup_696530;
template<class T> CollectionHandle* NFS_THISCALL HandleBindByKeyOrDefault(
    CollectionHandle*, unsigned);
}

namespace nfs::car {
struct SuspensionConstruction {
    SuspensionBase& suspension;
    SuspensionConstructionSource* const source;
    volatile int credit = -1;

    static void ConstructMembers(void* payload) {
        auto& state = *static_cast<SuspensionConstruction*>(payload);
        SuspensionBase& suspension = state.suspension;
        // Native EDI holds the original source across the base constructor.
        ::nfs::attrib::BehaviorComponent::ConstructEntry(&suspension, state.source, nullptr);
        void* const host = state.source->host;
        state.credit = 0;
        void* const registry = host != nullptr
            ? reinterpret_cast<void*>(reinterpret_cast<std::uintptr_t>(host) + 0x10u)
            : nullptr;
        suspension.suspensionInterface.table = NFS_AT(sharedUnitAndBaseInterface, 0x4);
        suspension.suspensionInterface.registry = registry;
        stl::SortedInsert8(registry, CodeAddress(0x00404040u),
                           &suspension.suspensionInterface);
        suspension.suspensionInterface.table = NFS_AT(rdata_008AAF88);
        // 6B1A7B holds the fresh owner between these two listener tables.
        SuspensionConstructionOwner* const attributeOwner = suspension.owner;
        suspension.suspensionInterface.table = NFS_AT(rdata_008ABEA8);
        state.credit = 1;
        suspension.PublishTables();
        const unsigned key = attrib::RefKey<attrib::ReferenceKey::Chassis>(attributeOwner, 0);
        attrib::HandleBindByKeyOrDefault<attrib::Lookup_696530>(
            &suspension.attributes, key);
        SuspensionConstructionOwner* const firstOwner = suspension.owner;
        suspension.unk_84 = 0;
        suspension.unk_88 = 0;
        suspension.unk_8c = 0;
        void* const firstRegistry = firstOwner->registry;
        state.credit = 2;
        suspension.CacheInterfaces(firstRegistry);
        // Runtime cleanup also runs on normal return; all members now belong
        // to the successfully constructed suspension rather than this frame.
        state.credit = -1;
    }

    static void ReleaseOne(void* payload) {
        auto& state = *static_cast<SuspensionConstruction*>(payload);
        const int credit = state.credit;
        state.credit = credit - 1;
        if (credit == 2) {
            state.suspension.attributes.Release();
        } else if (credit == 1) {
            sim::RegisteredInterface::ReleaseStorage(
                &state.suspension.suspensionInterface);
        } else if (credit == 0) {
            ::nfs::attrib::Behavior::ReleaseBaseEntry(&state.suspension);
        }
    }

    static void ReleaseRemaining(void* payload) {
        auto& state = *static_cast<SuspensionConstruction*>(payload);
        if (state.credit >= 0) {
            platform::RunWithRuntimeCleanup(&ReleaseOne, &ReleaseRemaining, &state);
        }
    }
};

SuspensionBase* SuspensionBase::Construct(SuspensionConstructionSource* source) {
    SuspensionConstruction construction{*this, source};
    platform::RunWithRuntimeCleanup(&SuspensionConstruction::ConstructMembers,
                                   &SuspensionConstruction::ReleaseRemaining,
                                   &construction);
    return this;
}

void SuspensionBase::PublishTables() {
    primaryTable = NFS_AT(rdata_008ABE74, 0x8);
    secondaryTable = NFS_AT(rdata_008ABE74);
}

void SuspensionBase::CacheInterfaces(void* firstRegistry) {
    cachedInterfaces[0] = stl::SortedFindValue8(firstRegistry, CodeAddress(0x004039c0u));
    cachedInterfaces[1] = stl::SortedFindValue8(owner->registry, CodeAddress(0x00403f90u));
    cachedInterfaces[2] = stl::SortedFindValue8(owner->registry, CodeAddress(0x00404020u));
    cachedInterfaces[3] = stl::SortedFindValue8(owner->registry, CodeAddress(0x00404010u));
    cachedInterfaces[4] = stl::SortedFindValue8(owner->registry, CodeAddress(0x0068a830u));
    cachedInterfaces[5] = stl::SortedFindValue8(owner->registry, CodeAddress(0x00604250u));
    cachedInterfaces[6] = stl::SortedFindValue8(owner->registry, CodeAddress(0x0068cc70u));
}

void* NFS_THISCALL SuspensionBase::ConstructEntry(void* self, void* source) {
    return static_cast<SuspensionBase*>(self)->Construct(
        static_cast<SuspensionConstructionSource*>(source));
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b1a20, nfs::car::SuspensionBase::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b1a20, nfs::car::SuspensionBase::ConstructEntry);
