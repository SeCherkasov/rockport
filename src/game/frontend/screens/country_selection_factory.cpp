#include "game/frontend/screens/country_selection_screen.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
namespace {
struct CountryScreenCreation {
    void* const volatile& setup;
    CountrySelectionScreen* volatile placement = nullptr;
    volatile bool armed = false;
    CountrySelectionScreen* result = nullptr;

    static void Construct(void* payload) {
        auto& state = *static_cast<CountryScreenCreation*>(payload);
        auto* const block = static_cast<CountrySelectionScreen*>(
            memory::runtime::Allocate(0xe4));
        state.placement = block;
        // Native state0 is active even on the null-allocation branch.
        state.armed = true;
        if (block != nullptr) {
            // Read original S4 only after allocation and the null test.
            void* const setup = state.setup;
            state.result = block->Initialize(setup);
        }
        state.armed = false;
    }

    static void ReleaseUnfinished(void* payload) {
        auto& state = *static_cast<CountryScreenCreation*>(payload);
        if (state.armed) {
            state.armed = false;
            // Native action870330:652B40(block,country-tag,0). The accepted
            // runtime release contract ignores the trailing debug metadata.
            memory::runtime::Release(state.placement);
        }
    }
};
}  // namespace

CountrySelectionScreen* CountrySelectionScreen::Create(void* setup) {
    CountryScreenCreation state{setup};
    platform::RunWithRuntimeCleanup(CountryScreenCreation::Construct,
                                    CountryScreenCreation::ReleaseUnfinished,
                                    &state);
    return state.result;
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0054a8b0, nfs::frontend::CountrySelectionScreen::Create);
NFS_DIAGNOSTIC_CODE(0x0054a8b0, nfs::frontend::CountrySelectionScreen::Create);
