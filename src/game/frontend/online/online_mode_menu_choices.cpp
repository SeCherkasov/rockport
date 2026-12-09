#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/online/online_mode_menu_detail.h"
#include "game/frontend/flow/content_mode.h"

namespace nfs::frontend {
using namespace online_mode_menu_detail;
namespace {
struct __attribute__((may_alias)) ModeOption {
    IconPanelItem item;
    unsigned mode;
};
static_assert(sizeof(ModeOption) == 0x50);
static_assert(offsetof(ModeOption, mode) == 0x4c);
}

struct OnlineModeMenuScreen::OptionConstruction {
    unsigned key;
    unsigned help;
    unsigned tag;
    bool taggedConstructor;
    ModeOption* block = nullptr;
    void* result = nullptr;
    bool credited = false;
};

void OnlineModeMenuScreen::ConstructOption(void* payload) {
    auto& state = *static_cast<OptionConstruction*>(payload);
    state.block = static_cast<ModeOption*>(memory::runtime::Allocate(0x50));
    state.credited = true;
    if (state.block != nullptr) {
        if (state.taggedConstructor) {
            // Existing tagged-item ABI: self/key/help/tag, RET12, full pointer.
            using ConstructTagged = void* NFS_THISCALL(void*, unsigned, void*, void*);
            state.result = CodeAt<ConstructTagged>(0x007aa880u)(
                state.block, state.key, Pointer(state.help), Pointer(state.tag));
        } else {
            state.block->item.Initialize(state.key, Pointer(state.help), nullptr);
            At<unsigned>(state.block) = NFS_AT(rdata_008B75A4, 0xc);
            static_cast<volatile ModeOption*>(state.block)->mode = state.tag;
            state.result = state.block;
        }
    }
    state.credited = false;
}

void OnlineModeMenuScreen::ReleaseOption(void* payload) {
    auto& state = *static_cast<OptionConstruction*>(payload);
    if (state.credited) {
        state.credited = false;
        ::nfs::memory::runtime::Release(state.block);
    }
}

void OnlineModeMenuScreen::AppendChoice(unsigned key, unsigned help, unsigned tag,
                                       bool taggedConstructor) {
    OptionConstruction state{key, help, tag, taggedConstructor};
    platform::RunWithRuntimeCleanup(ConstructOption, ReleaseOption, &state);
    menu.AppendOption(state.result);
}

void OnlineModeMenuScreen::RestoreButtonSelection(unsigned button) {
    if (At<unsigned char>(this, 0x129) != 0) {
        At<unsigned char>(this, 0x11c) = 0;
        At<unsigned char>(this, 0x119) = 1;
        At<unsigned char>(this, 0x11a) = 0;
        At<unsigned>(this, 0x110) = 0;
    }
    using SelectButton = void NFS_THISCALL(void*, unsigned);
    void* const list = &menu.scroller;
    void* const table = At<void*>(list);
    auto* const select = At<SelectButton*>(table, 0x40);
    select(list, button);
}

void OnlineModeMenuScreen::BuildOptions() {
    if (::nfs::frontend::ContentMode::Current() != 0) {
        AppendChoice(0xe9638d3eu, 0x034fa2c1u, 1);
        // Earlier option callbacks may have changed the current mode.
        if (::nfs::frontend::ContentMode::Current() == 1) {
            AppendChoice(0x2521e5ebu, 0xb94fd70eu, 0);
            AppendChoice(0xaaab31e9u, 0x6f547e4cu, 2);
            AppendChoice(0x1a091045u, 0xa15e4505u, 4);
        }
    } else {
        AppendChoice(0xe9638d3eu, 0x034fa2c1u, 1);
        AppendChoice(0x2521e5ebu, 0xb94fd70eu, 0);
        AppendChoice(0xaaab31e9u, 0x6f547e4cu, 2);
        void* const world = World();
        const unsigned flags = At<unsigned>(world, 0x12c);
        if ((flags & 0x48u) == 0) {
            if ((flags & 4u) == 0 || At<unsigned char>(world) != 2) {
                AppendChoice(0x3a015595u, 0x4930f5fcu, 3, true);
            }
            AppendChoice(0x66c9a7b6u, 0xee1edc76u, 5);
        }
    }
    const unsigned button = ButtonByte_571e80(Package());
    RestoreButtonSelection(button);
    const char* const package = Package();
    void* const engine = Engine();
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(engine), Pointer(0x21828323u), package, 0);
}
}  // namespace nfs::frontend
