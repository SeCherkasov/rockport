#include "game/input/player/input_player_drag.h"
#include "game/memory/legacy/memory.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {
using FreeFailedAllocation = void(void*, unsigned);

struct Allocation {
    void* parameters;
    InputPlayerDrag* volatile block = nullptr;
    volatile bool armed = false;
};

void ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        CodeAt<FreeFailedAllocation>(0x006681b0u)(state.block, 0x330u);
    }
}

void AllocateDrag(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<InputPlayerDrag*>(::nfs::memory::FastMemAlloc(
        ::nfs::memory::kFastMem, 0x330u, nullptr));
    state.armed = true;
    InputPlayerDrag* const drag = state.block;
    if (drag != nullptr) {
        drag->Initialize(state.parameters);
    }
    state.armed = false;
}
}  // namespace

void InputPlayerDrag::Initialize(void* parameters) {
    player.Initialize(parameters);
    auto* const fields = static_cast<volatile InputPlayer*>(&player);
    fields->vtable = NFS_AT(rdata_008AC658, 0xfcu);
    fields->secondaryTable = NFS_AT(rdata_008AC658, 0xf4u);
    fields->controlTable = NFS_AT(rdata_008AC658, 0xb0u);
    fields->playerTable = NFS_AT(rdata_008AC658, 0x98u);
}

InputPlayerDrag* InputPlayerDrag::Create(void* parameters) {
    Allocation state{parameters};
    platform::RunWithRuntimeCleanup(AllocateDrag, ReleaseAllocation, &state);
    return state.block;
}

}  // namespace nfs::input
