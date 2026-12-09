#include "game/frontend/language/language_services.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/career/career_session_detail.h"
#include "game/frontend/widgets/icon_panel_item.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace career_session_detail;
struct CareerSessionScreen::Choice {
    unsigned key;
    unsigned help;
    unsigned table;
    unsigned cleanupName;
    bool relayPress;
};
namespace {
struct ChoiceConstruction {
    unsigned key;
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
            state.item->Initialize(state.key, Pointer(state.help), nullptr);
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
void* CareerSessionScreen::AppendChoice(const Choice& choice) {
    ChoiceConstruction state{choice.key, choice.help, choice.table,
                             choice.cleanupName, choice.relayPress};
    platform::RunWithRuntimeCleanup(ChoiceConstruction::Construct, ChoiceConstruction::Release, &state);
    // A null allocation is still passed to the accepted append operation.
    menu.AppendOption(state.item);
    return state.item;
}
void CareerSessionScreen::BuildMenu() {
    void* const heldProfile = Profile();
    if ((At<unsigned char>(heldProfile, 0xAC) & 1u) != 0) {
        if ((At<unsigned>(heldProfile, 0xAC) & 0x800u) == 0)
            AppendChoice({0xC1C089CEu, 0xE072DB21u, NFS_AT(rdata_0089C428, 0x28),
                          NFS_AT(rdata_0089DA74), false});
        AppendChoice({0xE7353BE7u, 0x17E18F87u, NFS_AT(rdata_0089C428, 0x30),
                      NFS_AT(rdata_0089DA64), true});
    } else {
        AppendChoice({0xE7353BE7u, 0x6005281Eu, NFS_AT(rdata_0089C428, 0x30),
                      NFS_AT(rdata_0089DA64), true});
    }
    void* const finalChoice = AppendChoice({0x2287E063u, 0x0018ECFFu,
        NFS_AT(rdata_0089C428, 0x38), NFS_AT(rdata_0089DA58), true});
    ConfigureNavigation(finalChoice);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(this)), 0x03C458C1u, 0x8FFF61F2u);
    ::nfs::frontend::language::SetObjectTextKey(const_cast<char*>(Package(this)), 0xB5C74226u, 0x8FFF61F2u);
    if (At<unsigned char>(World(), 3) != 0) PublishPlayerName();
    using Refresh = void NFS_THISCALL(void*);
    void* const table = Pointer(static_cast<volatile CareerSessionScreen*>(this)->menu.base.table);
    At<Refresh*>(table, 0xC)(this);
    ShowRide_5a3b60(World());
}
}  // namespace nfs::frontend
