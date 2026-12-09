#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/attrib/legacy/behavior.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/object.h"
#include "game/input/player/player_input.h"

#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {
using ConstructBase = void NFS_THISCALL(void*, void*, unsigned);
using Plain = void NFS_THISCALL(void*);
using ReleaseAllocation = void(void*, unsigned);

struct Lifecycle {
    PlayerInput* input;
    void* parameters;
    volatile bool armed = false;
};

void ReleaseBase(void* payload) {
    auto& state = *static_cast<Lifecycle*>(payload);
    if (state.armed) {
        state.armed = false;
        attrib::Behavior::ReleaseBaseEntry(state.input);
    }
}

void InitializeInput(void* payload) {
    auto& state = *static_cast<Lifecycle*>(payload);
    PlayerInput* const input = state.input;
    auto* const fields = static_cast<volatile PlayerInput*>(input);
    attrib::Behavior::ConstructEntry(input, state.parameters, 0u);
    void* const owner = *reinterpret_cast<void* const volatile*>(
        reinterpret_cast<unsigned>(state.parameters) + 4u);
    state.armed = true;
    void* const list = owner != nullptr
        ? reinterpret_cast<void*>(reinterpret_cast<unsigned>(owner) + 0x10u)
        : nullptr;
    input->controls.Register(list);
    fields->controls.table = NFS_AT(rdata_008AB590, 0x38u);
    fields->vtable = NFS_AT(rdata_008AB590, 8u);
    fields->secondaryTable = NFS_AT(rdata_008AB590);
    input->controls.InitializeValues();
    state.armed = false;
}

void DestroyInput(void* payload) {
    auto& state = *static_cast<Lifecycle*>(payload);
    PlayerInput* const input = state.input;
    auto* const fields = static_cast<volatile PlayerInput*>(input);
    fields->vtable = NFS_AT(rdata_008AB590, 8u);
    fields->secondaryTable = NFS_AT(rdata_008AB590);
    fields->controls.table = NFS_AT(rdata_008AB590, 0x38u);
    void* const registry = fields->controls.list;
    state.armed = true;
    input->controls.Unregister(registry);
    state.armed = false;
    fields->vtable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorPrimaryTableOffset);
    fields->secondaryTable = NFS_AT(sharedBaseDispatchTables, ::nfs::copy::kBehaviorSecondaryTableOffset);
    reinterpret_cast<::nfs::sim::SimObject*>(input)->Destroy();
}

struct Allocation {
    unsigned parameters;
    PlayerInput* volatile block = nullptr;
    volatile bool armed = false;
};

void ReleaseBlock(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        CodeAt<ReleaseAllocation>(0x006681b0u)(state.block, 0x74u);
    }
}

void CreateInput(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<PlayerInput*>(::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0x74u, nullptr));
    state.armed = true;
    PlayerInput* const input = state.block;
    if (input != nullptr) {
        input->Initialize(reinterpret_cast<void*>(state.parameters));
        auto* const fields = static_cast<volatile PlayerInput*>(input);
        fields->vtable = NFS_AT(rdata_008AB610, 0x4cu);
        fields->secondaryTable = NFS_AT(rdata_008AB610, 0x44u);
        fields->controls.table = NFS_AT(rdata_008AB610);
    }
    state.armed = false;
}
}  // namespace

void PlayerInput::Initialize(void* parameters) {
    Lifecycle state{this, parameters};
    platform::RunWithRuntimeCleanup(InitializeInput, ReleaseBase, &state);
}
void PlayerInput::Destroy() {
    Lifecycle state{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyInput, ReleaseBase, &state);
}
PlayerInput* PlayerInput::CreateStamped(unsigned parameters) {
    Allocation state{parameters};
    platform::RunWithRuntimeCleanup(CreateInput, ReleaseBlock, &state);
    return state.block;
}
PlayerInput* PlayerInput::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0u &&
        Opaque(reinterpret_cast<unsigned>(this)) != 0u) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, this, 0x74u, nullptr);
    }
    return this;
}

}  // namespace nfs::input
