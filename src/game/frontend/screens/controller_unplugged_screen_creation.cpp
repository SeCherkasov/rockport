#include "game/frontend/screens/controller_unplugged_screen.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
namespace {
struct ControllerUnpluggedScreenCreation {
    void* const volatile& setup;
    ControllerUnpluggedScreen* volatile storage = nullptr;
    ControllerUnpluggedScreen* result = nullptr;
    volatile bool armed = false;

    static void Construct(void* payload) {
        auto& c = *static_cast<ControllerUnpluggedScreenCreation*>(payload);
        auto* const storage = static_cast<ControllerUnpluggedScreen*>(
            ::nfs::memory::runtime::Allocate(0x30));
        c.storage = storage;
        c.armed = true; // Native credit zero includes a null allocation.
        if (storage != nullptr) {
            void* const setup = c.setup; // Late read of the original public S4.
            c.result = ControllerUnpluggedScreen::Construct(storage, setup);
        }
        c.armed = false;
    }
    static void ReleaseUnfinished(void* payload) {
        auto& c = *static_cast<ControllerUnpluggedScreenCreation*>(payload);
        if (c.armed) {
            c.armed = false;
            ::nfs::memory::runtime::Release(c.storage);
        }
    }
};
}  // namespace

ControllerUnpluggedScreen* ControllerUnpluggedScreen::CreateBorrowed(void* const volatile& setup) {
    ControllerUnpluggedScreenCreation c{setup};
    platform::RunWithRuntimeCleanup(ControllerUnpluggedScreenCreation::Construct,
                                    ControllerUnpluggedScreenCreation::ReleaseUnfinished, &c);
    return c.result;
}

// Native570EA0 whole91bytes; cdecl1/bareRET/full constructor reply or null.
ControllerUnpluggedScreen* ControllerUnpluggedScreen::Create(void* setup) {
    return CreateBorrowed(setup);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00570ea0, nfs::frontend::ControllerUnpluggedScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00570ea0, nfs::frontend::ControllerUnpluggedScreen::Create);
