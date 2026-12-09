#include "game/race/original_data/objects.h"
#include "game/race/states/gameplay_state.h"

#include "core/original.h"
#include "game/memory/pools/fast_memory.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {

GameplayState* GameplayState::Initialize(const unsigned* description) {
    object.Initialize(description, static_cast<unsigned>(kKind));
    static_cast<volatile GameplayObject*>(&object)->vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, state));
    return this;
}

void GameplayState::Destroy() {
    static_cast<volatile GameplayObject*>(&object)->vtable = NFS_AT(gameplayObjectInterfaceTables,
        __builtin_offsetof(::nfs::copy::GameplayObjectInterfaceTables, state));
    object.Destroy();
}

GameplayState* GameplayState::Delete(GameplayState* state, unsigned flags) {
    state->Destroy();
    if ((flags & 1u) != 0 && state != nullptr) {
        memory::FastMem::Global().Free(state, sizeof(GameplayState), nullptr);
    }
    return state;
}

}  // namespace nfs::race
