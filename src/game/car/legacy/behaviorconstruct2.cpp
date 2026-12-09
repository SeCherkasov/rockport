#include "core/field.h"
#include "game/sim/registered_interface.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/car/physics/model_lifetime.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
using ModelConstruct = void* NFS_THISCALL(
    void*, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned, unsigned);
using RegisterScenery = void NFS_THISCALL(void*, unsigned, void*);
}

// 67BAA0: the four incoming words describe this model's scenery and attributes.
PlaceableSceneryModel* NFS_THISCALL PlaceableSceneryModel::Construct(
        PlaceableSceneryModel* self, unsigned key, void* entry, unsigned attributesWord, void* scenery) {
    CodeAt<ModelConstruct>(0x006722c0u)(
        self, key, reinterpret_cast<unsigned>(entry), 0x9756df79u, 0u,
        attributesWord, reinterpret_cast<unsigned>(scenery), 0u, 0u);
    struct Registration {
        PlaceableSceneryModel* owner;
        bool rollback = true;
    } registration{self};
    platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& state = *static_cast<Registration*>(payload);
            auto* const owner = state.owner;
            void* const registry = owner != nullptr
                ? static_cast<void*>(&owner->base.model.object.interfaceRegistry) : nullptr;
            auto& node = owner->sceneryRegistration;
            node.table = NFS_AT(sharedUnitAndBaseInterface, offsetof(copy::SharedUnitAndBaseInterface, deleteCallback));
            node.registry = registry;
            CodeAt<RegisterScenery>(0x005d7930u)(registry,
                sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::PlaceableScenery>(), &node);
            state.rollback = false;
        },
        [](void* payload) {
            const auto& state = *static_cast<Registration*>(payload);
            if (state.rollback) DestroyBase(state.owner);
        },
        &registration);
    auto& count = *OpaqueAt<volatile unsigned>(NFS_AT(bss_0092C670));
    count = count + 1u;
    auto& node = self->sceneryRegistration;
    node.table = NFS_AT(rdata_008A9504, 0x1c8);
    node.table = NFS_AT(rdata_008A9CB8, 0xc8);
    auto& model = self->base.model;
    model.object.table = NFS_AT(rdata_008A9CB8, 0xa4);
    model.object.taskInterface.table = NFS_AT(rdata_008A9CB8, 0x9c);
    model.attachmentInterface.table = NFS_AT(rdata_008A9CB8, 0x80);
    model.modelInterface.table = NFS_AT(rdata_008A9CB8);
    model.enrollmentInterface.table = NFS_AT(rdata_008A9A78, 0x234);
    self->base.membership.table = NFS_AT(rdata_008A9A78, 0x218);
    self->base.secondaryRegistration.table = NFS_AT(rdata_008A9A78, 0x210);
    return self;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067baa0, nfs::car::PlaceableSceneryModel::Construct);
NFS_DIAGNOSTIC_CODE(0x0067baa0, nfs::car::PlaceableSceneryModel::Construct);
