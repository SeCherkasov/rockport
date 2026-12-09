#include "core/original_data/shared/angular_and_sample_constants.h"
#include "game/frontend/settings/online_match_settings_rows.h"
#include "game/frontend/screens/uiwidgetmenu.h"
#include "core/hook.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
// A borrowed configuration prefix; no allocation extent is asserted.
struct __attribute__((may_alias)) MatchConfiguration {
    unsigned char unk_0[0x12c];
    unsigned flags;
    unsigned char unk_130[8];
    unsigned char playerCount;
    unsigned char unk_139[0x27];
    unsigned disconnectChoice;
    unsigned minimumDisconnectChoice;
};
static_assert(offsetof(MatchConfiguration, playerCount) == 0x138);
static_assert(offsetof(MatchConfiguration, disconnectChoice) == 0x160);
static_assert(offsetof(MatchConfiguration, minimumDisconnectChoice) == 0x164);
volatile MatchConfiguration* Configuration() {
    return *reinterpret_cast<MatchConfiguration* volatile*>(NFS_AT(bss_0091CF90));
}

struct SettingsRowsConstruction {
    UIWidgetMenu* const menu;
    const char* volatile& scratch;
    void* volatile firstBlock = nullptr;
    volatile int stage = -1;

    void* Allocate(unsigned bytes, int credit) {
        void* const block = memory::runtime::Allocate(bytes);
        if (credit < 2) firstBlock = block;
        else scratch = static_cast<const char*>(block);
        stage = credit;
        return block;
    }
    void Publish(void* row) {
        stage = -1;
        menu->AppendEntry(row);
    }
    void AppendToggle(unsigned table, unsigned flag, int credit) {
        auto* const row = static_cast<FEToggleWidget*>(Allocate(0x5c, credit));
        if (row != nullptr) {
            row->Initialize(static_cast<unsigned char>(flag));
            static_cast<volatile FEToggleWidget*>(row)->table = table;
        }
        Publish(row);
    }
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) Operate(void* payload) {
        auto& state = *static_cast<SettingsRowsConstruction*>(payload);
        const bool compact = ((Configuration()->flags >> 6) & 1u) != 0;
        state.AppendToggle(NFS_AT(rdata_008B75E0, 0x3c), compact ? 0u : 1u, compact ? 0 : 1);
        // Native reads original S4 only after the first row has been handed off.
        const char* const variant = state.scratch;
        if (*reinterpret_cast<const volatile unsigned char*>(variant) != 0) {
            state.AppendToggle(NFS_AT(rdata_008B7670, 0x21c), 1, 2);
        }
        state.AppendToggle(NFS_AT(rdata_008B7670, 0xb4), 1, 3);
        state.AppendToggle(NFS_AT(rdata_008B7670, 0x3c), 1, 4);
        state.AppendToggle(NFS_AT(rdata_008B7670, 0x78), 1, 5);
        auto* const players = static_cast<OL_NumPlayers*>(state.Allocate(0x64, 6));
        if (players != nullptr) players->Initialize(1);
        state.Publish(players);
        // This is a fresh configuration pointer/flag read, independent of compact.
        if (((Configuration()->flags >> 6) & 1u) != 0) return;
        auto* const disconnect = static_cast<OL_DisconnectPercentage*>(state.Allocate(0x60, 7));
        if (disconnect != nullptr) disconnect->Initialize(1);
        state.Publish(disconnect);
        state.AppendToggle(NFS_AT(rdata_008B75E0), 1, 8);
    }
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) ReleaseUnfinished(void* payload) {
        auto& state = *static_cast<SettingsRowsConstruction*>(payload);
        const int stage = state.stage;
        if (stage >= 0) {
            state.stage = -1;
            // Credits 0/1 use the held local; 2..8 read the reused native S4.
            void* const block = stage < 2 ? state.firstBlock : const_cast<char*>(state.scratch);
            memory::runtime::Release(block);
        }
    }
};
}  // namespace

OL_NumPlayers* OL_NumPlayers::Initialize(unsigned flag) {
    widget.Initialize(static_cast<unsigned char>(flag));
    auto* const fields = static_cast<volatile OL_NumPlayers*>(this);
    fields->widget.table = NFS_AT(rdata_008B7670);
    fields->initialPlayerLimit = *reinterpret_cast<const volatile unsigned char*>(NFS_AT(lobbySharedLimits));
    fields->selectedPlayerCount = Configuration()->playerCount;
    return this;
}
OL_DisconnectPercentage* OL_DisconnectPercentage::Initialize(unsigned flag) {
    widget.Initialize(static_cast<unsigned char>(flag));
    auto* const fields = static_cast<volatile OL_DisconnectPercentage*>(this);
    fields->widget.table = NFS_AT(rdata_008B7670, 0xf0);
    fields->minimumChoice = Configuration()->minimumDisconnectChoice;
    Configuration()->disconnectChoice = 6;
    return this;
}
OL_NumPlayers* NFS_THISCALL OL_NumPlayers::InitializeStorage(OL_NumPlayers* self, unsigned flag) {
    return self->Initialize(flag);
}
OL_DisconnectPercentage* NFS_THISCALL OL_DisconnectPercentage::InitializeStorage(
        OL_DisconnectPercentage* self, unsigned flag) {
    return self->Initialize(flag);
}
void UIWidgetMenu::BuildOnlineSettingsRows(const char* variant) {
    BuildOnlineSettingsRowsBorrowed(reinterpret_cast<const char* volatile&>(variant));
}
void UIWidgetMenu::BuildOnlineSettingsRowsBorrowed(const char* volatile& scratch) {
    SettingsRowsConstruction state{this, scratch};
    platform::RunWithRuntimeCleanup(SettingsRowsConstruction::Operate,
        SettingsRowsConstruction::ReleaseUnfinished, &state);
}
void NFS_THISCALL UIWidgetMenu::BuildOnlineSettingsRowsStorage(UIWidgetMenu* self, const char* variant) {
    self->BuildOnlineSettingsRowsBorrowed(reinterpret_cast<const char* volatile&>(variant));
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x007ac5f0, nfs::frontend::UIWidgetMenu::BuildOnlineSettingsRowsStorage);
NFS_DIAGNOSTIC_CODE(0x007ac5f0, nfs::frontend::UIWidgetMenu::BuildOnlineSettingsRowsStorage);
NFS_BIND_CODE(0x007abb20, nfs::frontend::OL_NumPlayers::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x007abb20, nfs::frontend::OL_NumPlayers::InitializeStorage);
NFS_BIND_CODE(0x007abe60, nfs::frontend::OL_DisconnectPercentage::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x007abe60, nfs::frontend::OL_DisconnectPercentage::InitializeStorage);
