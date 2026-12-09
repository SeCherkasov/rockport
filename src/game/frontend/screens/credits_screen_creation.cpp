#include "game/frontend/screens/credits_screen.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
namespace {
struct CreditsScreenCreation {
    void* const volatile& setup;
    CreditsScreen* volatile storage = nullptr;
    CreditsScreen* result = nullptr;
    volatile bool armed = false;

    static void Construct(void* payload) {
        auto& c = *static_cast<CreditsScreenCreation*>(payload);
        auto* const storage = static_cast<CreditsScreen*>(
            ::nfs::memory::runtime::Allocate(0x48));
        c.storage = storage;
        c.armed = true; // Native credit zero includes a null allocation.
        if (storage != nullptr) {
            void* const setup = c.setup; // Late read of the original public S4.
            c.result = CreditsScreen::Construct(storage, setup);
        }
        c.armed = false;
    }
    static void ReleaseUnfinished(void* payload) {
        auto& c = *static_cast<CreditsScreenCreation*>(payload);
        if (c.armed) {
            c.armed = false;
            ::nfs::memory::runtime::Release(c.storage);
        }
    }
};
}  // namespace

CreditsScreen* CreditsScreen::CreateBorrowed(void* const volatile& setup) {
    CreditsScreenCreation c{setup};
    platform::RunWithRuntimeCleanup(CreditsScreenCreation::Construct,
                                    CreditsScreenCreation::ReleaseUnfinished, &c);
    return c.result;
}

// Native571B00 whole91bytes; cdecl1/bareRET/full constructor reply or null.
CreditsScreen* CreditsScreen::Create(void* setup) {
    return CreateBorrowed(setup);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00571b00, nfs::frontend::CreditsScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00571b00, nfs::frontend::CreditsScreen::Create);
