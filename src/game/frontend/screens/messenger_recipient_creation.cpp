#include "game/frontend/screens/messenger_recipient_screen.h"

#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {

// 557D50: allocation is held under native state0 until Initialize returns.
// Its reply is retained separately; the allocation alone belongs to cleanup.
struct MessengerRecipientScreen::Creation {
    void* const volatile* originalSetup;
    MessengerRecipientScreen* volatile allocation = nullptr;
    MessengerRecipientScreen* result = nullptr;
    volatile bool allocationCredit = false;

    static void Build(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        auto* const object = static_cast<MessengerRecipientScreen*>(
            memory::runtime::Allocate(0xecu));
        state.allocation = object;
        asm volatile("" ::: "memory");
        state.allocationCredit = true;
        asm volatile("" ::: "memory");
        if (object != nullptr) {
            // Original S4 is read only after allocation and the nonnull test.
            void* const setup = *state.originalSetup;
            state.result = object->Initialize(setup);
        }
        asm volatile("" ::: "memory");
        state.allocationCredit = false;
    }

    static void Release(void* payload) {
        auto& state = *static_cast<Creation*>(payload);
        if (state.allocationCredit) {
            state.allocationCredit = false;
            memory::runtime::Release(state.allocation);
        }
    }
};

MessengerRecipientScreen* MessengerRecipientScreen::CreateBorrowed(
    void* const volatile* originalSetup) {
    Creation state{originalSetup};
    platform::RunWithRuntimeCleanup(Creation::Build, Creation::Release, &state);
    return state.result;
}

MessengerRecipientScreen* MessengerRecipientScreen::Create(void* setup) {
    return CreateBorrowed(reinterpret_cast<void* const volatile*>(&setup));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00557d50, nfs::frontend::MessengerRecipientScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00557d50, nfs::frontend::MessengerRecipientScreen::Create);
