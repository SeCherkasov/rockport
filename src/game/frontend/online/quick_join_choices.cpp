#include "game/net/sessions/online_manager_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/net/rooms/lobbycore.h"
#include "game/frontend/online/quick_join_detail.h"
#include "game/frontend/widgets/icon_panel_item.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace quick_join_detail;
struct OnlineQuickJoinScreen::Choice {
    unsigned name;
    unsigned help;
    unsigned table;
    unsigned cleanupName;
};
namespace {
struct ChoiceConstruction {
    unsigned name;
    unsigned help;
    unsigned table;
    unsigned cleanupName;
    IconPanelItem* item = nullptr;
    volatile bool armed = false;
    static void Construct(void* payload) {
        auto& state = *static_cast<ChoiceConstruction*>(payload);
        state.item = static_cast<IconPanelItem*>(memory::runtime::Allocate(0x4c));
        state.armed = true;
        if (state.item != nullptr) {
            state.item->Initialize(state.name, Pointer(state.help), nullptr);
            auto& item = *static_cast<volatile IconPanelItem*>(state.item);
            item.table = state.table;
            item.unk_45 = 1;
        }
        state.armed = false;
    }
    static void Release(void* payload) {
        auto& state = *static_cast<ChoiceConstruction*>(payload);
        if (state.armed) {
            state.armed = false;
            ::nfs::memory::runtime::Release(state.item);
        }
    }
};
}
void OnlineQuickJoinScreen::AppendChoice(const Choice& choice) {
    ChoiceConstruction state{choice.name, choice.help, choice.table, choice.cleanupName};
    platform::RunWithRuntimeCleanup(ChoiceConstruction::Construct, ChoiceConstruction::Release, &state);
    menu.AppendOption(state.item);
}
void OnlineQuickJoinScreen::BuildChoices() {
    if (Global<unsigned>(NFS_AT(onlineManagerStorage)) != 1) {
        net::TearDownPeerSession_79e610(::nfs::net::LobbyCore::Global(), 1);
        SetIfZero_7412a0(Pointer(NFS_AT(onlineManagerStorage)));
    }
    AppendChoice({0xe9638d3eu, 0x034fa2c1u, NFS_AT(rdata_0089C9EC, 0x1c), NFS_AT(rdata_0089CA28)});
    AppendChoice({0x2521e5ebu, 0xb94fd70eu, NFS_AT(rdata_0089C9EC, 0x0c), NFS_AT(rdata_0089CA1C)});
    AppendChoice({0xaaab31e9u, 0x6f547e4cu, NFS_AT(rdata_0089C9EC, 0x14), NFS_AT(rdata_0089CA10)});
    const unsigned selection = ButtonByte_571e80(Package(this));
    auto& screen = *View(this);
    if (screen.menu.active != 0) {
        screen.menu.scroller.suspended = 0;
        screen.menu.scroller.expanding = 1;
        screen.menu.scroller.collapsing = 0;
        screen.menu.selectionWord = 0;
    }
    using Select = void NFS_THISCALL(void*, unsigned);
    void* const scrollerTable = Pointer(screen.menu.scroller.table);
    Select* const select = At<Select*>(scrollerTable, 0x40);
    select(&menu.scroller, selection);
    using Refresh = void NFS_THISCALL(void*);
    void* const screenTable = Pointer(screen.menu.base.table);
    Refresh* const refresh = At<Refresh*>(screenTable, 0x0c);
    refresh(this);
}
}  // namespace nfs::frontend
