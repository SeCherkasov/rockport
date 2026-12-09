#include "game/frontend/language/language_services.h"
#include "game/frontend/save/storage_feature_gates.h"
#include "game/text/percent_text.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/career/career_main_detail.h"
#include "game/frontend/widgets/icon_panel_item.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace career_main_detail;
struct CareerMainScreen::Choice {
    unsigned name;
    unsigned help;
    unsigned table;
    unsigned cleanupName;
    bool relayPress;
};
namespace {
struct ChoiceConstruction {
    unsigned name;
    unsigned help;
    unsigned table;
    unsigned cleanupName;
    bool relayPress;
    IconPanelItem* item = nullptr;
    volatile bool armed = false;
    static void Construct(void* payload) {
        auto& state = *static_cast<ChoiceConstruction*>(payload);
        state.item = static_cast<IconPanelItem*>(memory::runtime::Allocate(0x4C));
        state.armed = true;
        if (state.item != nullptr) {
            state.item->Initialize(state.name, Pointer(state.help), nullptr);
            auto& item = *static_cast<volatile IconPanelItem*>(state.item);
            item.table = state.table;
            if (state.relayPress) item.unk_45 = 1;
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
void CareerMainScreen::AppendChoice(const Choice& choice) {
    ChoiceConstruction state{choice.name, choice.help, choice.table,
                             choice.cleanupName, choice.relayPress};
    platform::RunWithRuntimeCleanup(ChoiceConstruction::Construct, ChoiceConstruction::Release, &state);
    menu.AppendOption(state.item);
}
void CareerMainScreen::BuildChoices() {
    AppendChoice({0x12BB5EA2u, 0x01BD185Cu, NFS_AT(rdata_0089C428), NFS_AT(rdata_0089DA04), true});
    AppendChoice({0x2C14AC23u, 0x80B9FF9Bu, NFS_AT(rdata_0089C428, 0x18), NFS_AT(rdata_0089D9FC), false});
    AppendChoice({0xC6A1A6E0u, 0x00D5F627u, NFS_AT(rdata_0089C428, 8), NFS_AT(rdata_0089D9F0), false});
    if ((At<unsigned>(Profile(), 0xAC) & 0x10u) != 0)
        AppendChoice({0x2FD8B206u, 0xAC22F27Eu, NFS_AT(rdata_0089C428, 0x10), NFS_AT(rdata_0089D9E4), false});
    if (Global<unsigned>(NFS_ADDR(::nfs::frontend::StorageGates().storageEnabled)) != 0)
        AppendChoice({0x228B7E32u, 0x001C8ACEu, NFS_AT(rdata_0089C428, 0x20), NFS_AT(rdata_0089D9DC), true});
}
void CareerMainScreen::BuildMenu() {
    BuildChoices();
    auto& fields = *static_cast<volatile CareerMainScreen*>(this);
    const unsigned flag = ButtonByte_571e80(fields.menu.base.packageName);
    if (fields.menu.active != 0) {
        fields.menu.scroller.suspended = 0;
        fields.menu.scroller.expanding = 1;
        fields.menu.scroller.collapsing = 0;
        fields.menu.selectionWord = 0;
    }
    using Show = void NFS_THISCALL(void*, unsigned);
    void* const table = Pointer(fields.menu.scroller.table);
    Show* const show = At<Show*>(table, 0x40);
    show(&menu.scroller, flag);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(this)), 0x03C458C1u, 0xE596C4A3u);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(this)), 0xB5C74226u, 0xE596C4A3u);
    const unsigned language = text::GameLanguage::Current();
    const char* const suffix = language == 7 || language == 13 || language == 1 || language == 2 || language == 6
        ? ::nfs::text::SpacedPercentSuffix() : ::nfs::text::PercentSuffix();
    ClearPlayerMaster();
    PublishTotals(suffix);
    using Refresh = void NFS_THISCALL(void*);
    void* const ownTable = Pointer(fields.menu.base.table);
    Refresh* const refresh = At<Refresh*>(ownTable, 0xC);
    refresh(this);
    ShowRide_5a3b60(World());
}
}  // namespace nfs::frontend
