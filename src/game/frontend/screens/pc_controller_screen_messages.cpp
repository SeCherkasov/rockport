#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/input/bindings/action_binding_runtime.h"
#include "game/input/devices/action_device.h"
#include "game/frontend/screens/unpause_event.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/pc_controller_screen.h"
#include "game/frontend/portoptions.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend { void* AcquireSharedRecord_634370(); }
namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::frontend {
namespace {
template <class T> volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
void* Config() { return *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90)); }
bool g_gamepadOptionsInRace = false;
using Dialog = void*(void*, const char*, int, unsigned, unsigned, unsigned, unsigned, unsigned, int, unsigned);
struct RaceMessageConstruction {
    void* volatile block = nullptr;
    volatile bool armed = false;
};
void ReleaseRaceMessage(void* payload) {
    auto& state = *static_cast<RaceMessageConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        using Release = void(void*, unsigned);
        CodeAt<Release>(0x00627420u)(state.block, 8);
    }
}
void BuildRaceMessage(void* payload) {
    auto& state = *static_cast<RaceMessageConstruction*>(payload);
    state.block = memory::BumpAllocate(8);
    void* const block = state.block;
    state.armed = true;
    if (block != nullptr) {
        ::nfs::frontend::UnpauseEvent::ConstructEntry(block);
    }
    state.armed = false;
}
}

void PCControllerScreen::ConstructRaceMessage() {
    RaceMessageConstruction state;
    platform::RunWithRuntimeCleanup(BuildRaceMessage, ReleaseRaceMessage, &state);
}

const char* PCControllerScreen::DialogShell() {
    return reinterpret_cast<const char*>(static_cast<volatile PCControllerScreen*>(this)->inRace != 0
        ? NFS_AT(rdata_0089736C) : NFS_AT(rdata_0089E580));
}

void PCControllerScreen::UpdateDirtyFlag() {
    unsigned char dirty = 1;
    if (At<unsigned char>(Config(), 4) == 0 && BindingsMatch()) dirty = 0;
    At<unsigned char>(Config(), 4) = dirty;
}

void PCControllerScreen::OpenGamepadOptions() {
    // Leaving this package adopts current binding edits just like its Back
    // route. The submenu has independent, immediately saved port options.
    UpdateDirtyFlag();
    void* const registry = Config();
    void* const profile = At<void*>(registry, 0x10);
    At<unsigned>(profile, 0x24) = kGamepadOptionsPage;
    g_gamepadOptionsInRace = static_cast<volatile PCControllerScreen*>(this)->inRace != 0;
    const bool paused = g_gamepadOptionsInRace &&
        (At<unsigned>(registry, 0x12c) & 0x48u) == 0;
    void* const screens = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    using Open = void NFS_THISCALL(void*, const char*, unsigned, unsigned, unsigned);
    const char* const package = reinterpret_cast<const char*>(paused
        ? NFS_AT(rdata_00897450) : NFS_AT(rdata_0089E55C));
    ScreenPackageStack::SwitchAs<Open>(screens, package, paused ? 1u : 0u, 0u, 0u);
}

void ReturnFromGamepadOptions(bool inRace) {
    // Generic Options may select its plain package in a race according to the
    // registry flags. Its own race byte then cannot identify our source page.
    inRace = inRace || g_gamepadOptionsInRace;
    g_gamepadOptionsInRace = false;
    At<unsigned>(At<void*>(Config(), 0x10), 0x24) = 5;
    void* const screens = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    using Open = void NFS_THISCALL(void*, const char*, unsigned, unsigned, unsigned);
    const char* const package = reinterpret_cast<const char*>(inRace
        ? NFS_AT(rdata_008971A8) : NFS_AT(rdata_0089E540));
    ScreenPackageStack::SwitchAs<Open>(screens, package, inRace ? 1u : 0u, 0u, 0u);
}

void PCControllerScreen::LeaveScreen() {
    UpdateDirtyFlag();
    void* const screens = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
    using Push = void NFS_THISCALL(void*, const char*, int, int, int);
    if (static_cast<volatile PCControllerScreen*>(this)->inRace != 0) {
        ::nfs::frontend::ScreenPackageStack::SwitchAs<Push>(screens, reinterpret_cast<const char*>(NFS_AT(rdata_00897464)), 1, 0, 0);
    } else if ((At<unsigned>(Config(), 0x12c) & 8u) != 0) {
        ::nfs::frontend::ScreenPackageStack::SwitchAs<Push>(screens, reinterpret_cast<const char*>(NFS_AT(rdata_0089B044)), 0, 0, 0);
    } else {
        ::nfs::frontend::ScreenPackageStack::SwitchAs<Push>(screens, reinterpret_cast<const char*>(NFS_AT(rdata_0089D1F0)), 0, 0, 0);
    }
}

void PCControllerScreen::ShowDefaultsDialog() {
    const char* const shell = DialogShell();
    void* const package = const_cast<char*>(static_cast<volatile PCControllerScreen*>(this)->base.packageName);
    CodeAt<Dialog>(0x00598c00u)(package, shell, 1, 0x70e01038, 0x417b25e4,
        0xd05fc3a3, 0x34dc1bcf, 0x34dc1bcf, 1, 0x8aef5ae8);
}

void PCControllerScreen::ConfirmChanges() {
    static_cast<void>(At<void*>(AcquireSharedRecord_634370(), 8));
    if (!input::DeviceRegistry::HasRegisteredGamepad()) return;
    if (BindingsMatch()) {
        SyncDeviceMode();
        return;
    }
    const char* const shell = DialogShell();
    void* const package = const_cast<char*>(static_cast<volatile PCControllerScreen*>(this)->base.packageName);
    CodeAt<Dialog>(0x00598c00u)(package, shell, 1, 0x70e01038, 0x417b25e4,
        0xb850b019, 0x06dc9631, 0x34dc1bcf, 1, 0xf98fa043);
}

void PCControllerScreen::HandleMessage(unsigned message, unsigned second, unsigned third, unsigned fourth) {
    auto* const fields = static_cast<volatile PCControllerScreen*>(this);
    // Native 5A58B0 adjusts this by +2C and forwards to 5A5810. It is not a
    // recursive route back to this handler. All four incoming words go first.
    ArrayScroller::DispatchFromOwner(this, message, second, third, fourth);
    if (message > 0xb5af2461u) {
        if (message > 0xd05fc3a3u) {
            if (message == 0xd9feec59u) ConfirmChanges();
            else if (message == 0xe1fde1d1u) LeaveScreen();
            return;
        }
        if (message == 0xd05fc3a3u) { RestoreDefaults(); return; }
        if (message == 0xb850b019u) { UpdateDirtyFlag(); SyncDeviceMode(); return; }
        if (message == 0xc519bfc4u) { ShowDefaultsDialog(); return; }
        if (message != 0xc98356bau) return;
        void* const shared = AcquireSharedRecord_634370();
        // 54612F compares before the unconditional +8 read, then branches.
        const unsigned char capturingNow = fields->capturing;
        const auto* const device = At<volatile input::ActionDevice*>(shared, 8);
        if (capturingNow == 1 && device->capturingBinding == 0) ToggleBindingCapture();
        return;
    }
    if (message == 0xb5af2461u) {
        if (fields->inRace != 0) ConstructRaceMessage();
        return;
    }
    if (message > 0x5073ef13u) {
        if (message == 0x911ab364u) {
            const char* const package = fields->base.packageName;
            ScreenEventQueue::QueueForName(
                reinterpret_cast<const ScreenPackageStack*>(*reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController))),
                0x587c018b, static_cast<const char*>(static_cast<const void*>(package)), -4, 0xff);
        } else if (message == 0x936a6a7fu) {
            ToggleBindingCapture();
        }
        return;
    }
    if (message == 0x5073ef13u) { ConfirmChanges(); return; }
    if (message == 0x06dc9631u) { CommitBindings(); SyncDeviceMode(); return; }
    if (message == 0x2dcc19c8u) { AcquireSharedRecord_634370(); HighlightSelection(); return; }
    if (message != 0x36d64627u || fields->deviceKind != 3) return;
    void* const profile = At<void*>(Config(), 0x10);
    At<unsigned char>(profile, 0x84) = At<unsigned char>(profile, 0x84) == 0 ? 1 : 0;
    using Refresh = unsigned NFS_THISCALL(void*);
    void* const table = At<void*>(&scroller, 0);
    At<Refresh*>(table, 8)(&scroller);
}
}  // namespace nfs::frontend
