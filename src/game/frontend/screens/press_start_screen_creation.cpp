#include "game/frontend/screens/press_start_screen.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
namespace {
struct PressStartScreenCreation {
    void* const volatile& setup;
    PressStartScreen* volatile storage = nullptr;
    PressStartScreen* result = nullptr;
    volatile bool armed = false;

    static void Construct(void* payload) {
        auto& c = *static_cast<PressStartScreenCreation*>(payload);
        auto* const storage = static_cast<PressStartScreen*>(
            ::nfs::memory::runtime::Allocate(0x34));
        c.storage = storage;
        c.armed = true; // Native credit zero includes a null allocation.
        if (storage != nullptr) {
            void* const setup = c.setup; // Late read of the original public S4.
            c.result = PressStartScreen::Construct(storage, setup);
        }
        c.armed = false;
    }
    static void ReleaseUnfinished(void* payload) {
        auto& c = *static_cast<PressStartScreenCreation*>(payload);
        if (c.armed) {
            c.armed = false;
            ::nfs::memory::runtime::Release(c.storage);
        }
    }
};
}  // namespace

PressStartScreen* PressStartScreen::CreateBorrowed(void* const volatile& setup) {
    PressStartScreenCreation c{setup};
    platform::RunWithRuntimeCleanup(PressStartScreenCreation::Construct,
                                    PressStartScreenCreation::ReleaseUnfinished, &c);
    return c.result;
}

// Native570C60 whole91bytes; cdecl1/bareRET/full constructor reply or null.
PressStartScreen* PressStartScreen::Create(void* setup) {
    return CreateBorrowed(setup);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00570c60, nfs::frontend::PressStartScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00570c60, nfs::frontend::PressStartScreen::Create);
