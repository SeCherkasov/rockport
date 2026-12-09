#include "game/frontend/screens/online_player_options_screen.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {

// Construction owns the heap block separately from the constructor's accepted
// base/list credits. A failed allocation never reads the incoming setup cell.
struct OnlinePlayerOptionsScreen::Allocation {
    void* const volatile* setup;
    void* block = nullptr;
    OnlinePlayerOptionsScreen* result = nullptr;
    volatile bool credited = false;
};

void OnlinePlayerOptionsScreen::ConstructAllocation(void* payload) {
    auto& allocation = *static_cast<Allocation*>(payload);
    allocation.block = memory::runtime::Allocate(sizeof(OnlinePlayerOptionsScreen));
    allocation.credited = true;
    if (allocation.block != nullptr) {
        void* const setup = *allocation.setup;
        allocation.result = static_cast<OnlinePlayerOptionsScreen*>(
            InitializeStorage(allocation.block, setup));
    }
    allocation.credited = false;
}

void OnlinePlayerOptionsScreen::ReleaseAllocation(void* payload) {
    auto& allocation = *static_cast<Allocation*>(payload);
    if (allocation.credited) {
        allocation.credited = false;
        // Own action871280 calls652B40 with unused debug name/zero words.
        // The accepted runtime binding releases only this block.
        memory::runtime::Release(allocation.block);
    }
}

OnlinePlayerOptionsScreen* OnlinePlayerOptionsScreen::CreateBody(
    void* const volatile* setup) {
    Allocation allocation{setup};
    platform::RunWithRuntimeCleanup(ConstructAllocation, ReleaseAllocation, &allocation);
    return allocation.result;
}

OnlinePlayerOptionsScreen* OnlinePlayerOptionsScreen::DeleteBody(
    OnlinePlayerOptionsScreen* screen, const volatile unsigned char* flags) {
    screen->Destroy();
    // Native5577B8 reads only the low byte of original S4 after Destroy.
    if ((*flags & 1u) != 0u) {
        memory::runtime::Release(screen);
    }
    return screen;
}

}  // namespace nfs::frontend
