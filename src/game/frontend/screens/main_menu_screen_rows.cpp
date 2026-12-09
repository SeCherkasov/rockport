#include "game/memory/runtime_memory.h"
#include "game/frontend/save/storage_feature_gates.h"
#include "game/frontend/flow/availability_override.h"
#include "game/frontend/flow/content_mode.h"
#include "game/frontend/screens/main_menu_screen.h"

#include "core/config.h"
#include "game/frontend/widgets/icon_panel_item.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"
#include "game/lua/original_data/objects.h"

namespace nfs::frontend { unsigned char ButtonByte_571e80(const char*); }

namespace nfs::frontend {
struct MainMenuScreen::OptionSpec {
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
    IconPanelItem* volatile item = nullptr;
    volatile bool allocationArmed = false;
};
void ReleaseChoiceAllocation(void* payload) {
    auto& state = *static_cast<ChoiceConstruction*>(payload);
    if (state.allocationArmed) {
        state.allocationArmed = false;
        ::nfs::memory::runtime::Release(state.item);
    }
}
void ConstructChoice(void* payload) {
    auto& state = *static_cast<ChoiceConstruction*>(payload);
    state.item = static_cast<IconPanelItem*>(::nfs::memory::runtime::Allocate(0x4c));
    state.allocationArmed = true;
    IconPanelItem* const item = state.item;
    if (item != nullptr) {
        item->Initialize(state.name, reinterpret_cast<void*>(state.help), nullptr);
        auto* const fields = static_cast<volatile IconPanelItem*>(item);
        fields->table = state.table;
        if (state.relayPress) fields->unk_45 = 1;
    }
    // Ownership has left the construction credit before AppendOption, even for null.
    state.allocationArmed = false;
}
}

void MainMenuScreen::AppendChoice(const OptionSpec& choice) {
    ChoiceConstruction state{choice.name, choice.help, choice.table,
                             choice.cleanupName, choice.relayPress};
    platform::RunWithRuntimeCleanup(ConstructChoice, ReleaseChoiceAllocation, &state);
    menu.AppendOption(state.item);
}

void MainMenuScreen::BuildCatalogue(bool restricted) {
    // Each cleanup name is the corresponding native EH funclet's second argument.
    const OptionSpec career{0x03704f3du, 0x5815a2b5u, NFS_AT(rdata_0089B890, 0x95c),
                            NFS_AT(rdata_0089E4E8), false};
    const OptionSpec quickRace{0x9a962438u, 0xcc8cb746u, NFS_AT(rdata_0089B890, 0x964),
                               NFS_AT(rdata_0089E520), true};
    const OptionSpec challenge{0x4e6fbb02u, 0x54020a7au, NFS_AT(rdata_0089B890, 0x96c),
                               NFS_AT(rdata_0089E510), false};
    const OptionSpec statistics{0xb0c46023u, 0x1afd5be6u, NFS_AT(rdata_0089B890, 0x984),
                                NFS_AT(rdata_0089E500), false};
    const OptionSpec lan{0xd13a2e66u, 0xd6db74deu, NFS_AT(rdata_0089B890, 0x974),
                         NFS_AT(rdata_0089E4E0), false};
    const OptionSpec online{0x771849a5u, 0x74fb90a8u, NFS_AT(rdata_0089B890, 0x97c),
                            NFS_AT(rdata_0089E4D4), false};
    const OptionSpec alias{0x6b303856u, 0xbcb18f38u, NFS_AT(rdata_0089B890, 0x98c),
                           NFS_AT(rdata_0089E4C0), false};
    const OptionSpec exit{0x3058fe37u, 0x19a8c0afu, NFS_AT(rdata_0089B890, 0x994),
                          NFS_AT(rdata_0089E4F4), false};
    if (!restricted) AppendChoice(career);
    AppendChoice(quickRace);
    AppendChoice(challenge);
    AppendChoice(statistics);
    if (!restricted) {
        if (NetworkMenuEnabled()) {
            AppendChoice(lan);
            AppendChoice(online);
        }
        if (*reinterpret_cast<const volatile int*>(NFS_ADDR(::nfs::frontend::StorageGates().storageEnabled)) != 0)
            AppendChoice(alias);
    }
    AppendChoice(exit);
    if (restricted) {
        static_cast<volatile unsigned char&>(::nfs::frontend::ContentAvailabilityOverride::Byte()) = 1;
    }
}

void MainMenuScreen::PublishSelection() {
    auto* const fields = static_cast<volatile MainMenuScreen*>(this);
    const unsigned flag = ButtonByte_571e80(fields->menu.base.packageName);
    if (fields->menu.active != 0) {
        fields->menu.scroller.suspended = 0;
        fields->menu.scroller.expanding = 1;
        fields->menu.scroller.collapsing = 0;
        fields->menu.selectionWord = 0;
    }
    using Show = void NFS_THISCALL(void*, unsigned);
    void* const table = *reinterpret_cast<void* volatile*>(&menu.scroller);
    auto* const show = static_cast<Show* volatile*>(table)[0x40 / 4];
    show(&menu.scroller, flag);
    using Refresh = void NFS_THISCALL(void*);
    void* const ownTable = *reinterpret_cast<void* volatile*>(this);
    auto* const refresh = static_cast<Refresh* volatile*>(ownTable)[0xc / 4];
    refresh(this);
    RefreshProfile();
}

void MainMenuScreen::BuildOptions() {
    void* const database = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    *reinterpret_cast<volatile unsigned*>(static_cast<unsigned char*>(database) + 0x12c) = 0;
    void* const portDatabase = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    using SetPort = void NFS_THISCALL(void*, int, int);
    CodeAt<SetPort>(0x0056dba0u)(portDatabase, 0, -1);
    BuildCatalogue(::nfs::frontend::ContentMode::Current() != 0);
    auto* const fields = static_cast<volatile MainMenuScreen*>(this);
    using Caption = void(const char*, unsigned, unsigned);
    CodeAt<Caption>(0x00525220u)(fields->menu.base.packageName, 0xb71b576du, 0xb24aae58u);
    PublishSelection();
}
}  // namespace nfs::frontend
