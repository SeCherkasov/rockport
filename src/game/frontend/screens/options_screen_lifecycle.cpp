#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/sim/world.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/uioptionsscreen.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
void ForgetGraphicsProfileOption(void* owner);
namespace {
template <class T>
volatile T& ReadGlobal(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

template <class T>
volatile T& At(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}

using Release = void(void*);
using Announce = void(unsigned, unsigned, unsigned);

struct Construction {
    UIOptionsScreen* screen;
    void* setup;
    volatile bool armed = false;
};

void ReleaseBase(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    if (construction.armed) {
        construction.armed = false;
        construction.screen->menu.Destroy();
    }
}

void InitializeScreen(void* payload) {
    auto& construction = *static_cast<Construction*>(payload);
    auto* const screen = construction.screen;
    auto* const fields = static_cast<volatile UIOptionsScreen*>(screen);
    screen->menu.Initialize(construction.setup);
    fields->field_0 = NFS_AT(rdata_0089CF60);
    fields->field_124 = At<unsigned>(construction.setup, 8) != 0 ? 1 : 0;
    fields->displaySettings = nullptr;
    fields->field_125 = 0;
    fields->tuningSettings = nullptr;
    fields->unk_134 = nullptr;
    fields->controlSettings = nullptr;
    fields->playerSettings = nullptr;
    fields->onlineSettings = nullptr;
    ReadGlobal<void*>(NFS_AT(bss_0091CA20)) = &screen->displaySettings;
    const unsigned char flag = fields->field_124;
    fields->field_154 = 0;
    fields->savedDisplaySettings = nullptr;
    construction.armed = true;
    fields->field_10c = static_cast<unsigned>(flag != 0) + 9u;

    void* const mode = At<void*>(ReadGlobal<void*>(NFS_AT(bss_0091CF90)), 0x10);
    if (At<unsigned>(mode, 0x24) == 4 && ::nfs::sim::SimulationWorld::UserMode() == 1) {
        const unsigned package = At<unsigned>(screen, 0x10);
        void* const screens = ReadGlobal<void*>(NFS_AT(publishedFrontendController));
        ScreenEventQueue::QueueForName(
            reinterpret_cast<const ScreenPackageStack*>(screens), 0x7db7b6d7u,
            reinterpret_cast<const char*>(package), -4, 0xff);
        const unsigned key =
            static_cast<unsigned>(ReadGlobal<unsigned>(NFS_AT(bss_0091CA24)) != 0) +
            0x7b070984u;
        CodeAt<Announce>(0x00525220u)(At<unsigned>(screen, 0x10), 0x53bf826du, key);
    }
    screen->Rebuild();
    construction.armed = false;
}

struct Allocation {
    void* setup;
    UIOptionsScreen* volatile block = nullptr;
    volatile bool armed = false;
};

void ReleaseFailedAllocation(void* payload) {
    auto& allocation = *static_cast<Allocation*>(payload);
    if (allocation.armed) {
        allocation.armed = false;
        ::nfs::memory::runtime::Release(allocation.block);
    }
}

void AllocateScreen(void* payload) {
    auto& allocation = *static_cast<Allocation*>(payload);
    allocation.block = static_cast<UIOptionsScreen*>(::nfs::memory::runtime::Allocate(0x158));
    allocation.armed = true;
    if (allocation.block != nullptr) {
        allocation.block->Initialize(allocation.setup);
    }
    allocation.armed = false;
}
}  // namespace

void UIOptionsScreen::Initialize(void* setup) {
    Construction construction{this, setup};
    platform::RunWithRuntimeCleanup(InitializeScreen, ReleaseBase, &construction);
}

void UIOptionsScreen::Destroy() {
    ForgetGraphicsProfileOption(this);
    auto* const fields = static_cast<volatile UIOptionsScreen*>(this);
    void* const first = fields->tuningSettings;
    fields->field_0 = NFS_AT(rdata_0089CF60);
    CodeAt<Release>(0x00652b00u)(first);
    CodeAt<Release>(0x00652b00u)(fields->unk_134);
    CodeAt<Release>(0x00652b00u)(fields->controlSettings);
    CodeAt<Release>(0x00652b00u)(fields->playerSettings);
    CodeAt<Release>(0x00652b00u)(fields->onlineSettings);
    CodeAt<Release>(0x00652b00u)(fields->displaySettings);
    void* const last = fields->savedDisplaySettings;
    fields->displaySettings = nullptr;
    CodeAt<Release>(0x00652b00u)(last);
    fields->savedDisplaySettings = nullptr;
    At<unsigned>(ReadGlobal<void*>(NFS_AT(bss_0091CA20)), 0) = 0;
    menu.Destroy();
}

UIOptionsScreen* UIOptionsScreen::Create(void* setup) {
    Allocation allocation{setup};
    platform::RunWithRuntimeCleanup(AllocateScreen, ReleaseFailedAllocation, &allocation);
    return allocation.block;
}
}  // namespace nfs::frontend
