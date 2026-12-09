#include "game/frontend/race/pursuit_data.h"
#include "game/race/status/race_publication.h"
#include "game/race/status/active_race.h"
#include "game/sim/world.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/pause_menu_screen.h"
#include "game/frontend/screens/customtuningscreen.h"

#include "game/frontend/widgets/icon_panel_item.h"
#include "game/race/parameters/race_parameters.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

namespace nfs::frontend {
bool VersionMatches_56dc00();
}

namespace nfs::frontend {
struct PauseMenuScreen::ChoiceSpec {
    unsigned key;
    unsigned help;
    IconPanelItem::PauseOption option;
    unsigned table;
    unsigned cleanupName;
    bool tuningAvailability;
};
namespace {
// A borrowed view of the three session cells this catalogue observes.
struct SessionView {
    unsigned char unk_0[0x1960];
    unsigned mode;
    unsigned kind;
    const race::RaceParameters* parameters;
};
static_assert(offsetof(SessionView, mode) == 0x1960);
static_assert(offsetof(SessionView, kind) == 0x1964);
static_assert(offsetof(SessionView, parameters) == 0x1968);
volatile SessionView* CurrentSession() {
    return *reinterpret_cast<SessionView* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}
unsigned char CurrentRank() {
    void* const database = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    auto* const profile = *reinterpret_cast<unsigned char* volatile*>(static_cast<unsigned char*>(database) + 0x10);
    return static_cast<volatile unsigned char*>(profile)[0xb0];
}
bool IsChallenge(const race::RaceParameters* race) {
    return race != nullptr && race->ReadFlag(0x1c650104u, 15u) != 0;
}

struct ChoiceConstruction {
    unsigned key;
    unsigned help;
    IconPanelItem::PauseOption option;
    unsigned table;
    unsigned cleanupName;
    bool tuningAvailability;
    IconPanelItem* volatile allocation = nullptr;
    IconPanelItem* item = nullptr;
    volatile bool armed = false;
};
void ReleaseChoice(void* payload) {
    auto& state = *static_cast<ChoiceConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        ::nfs::memory::runtime::Release(state.allocation);
    }
}
void ConstructChoice(void* payload) {
    auto& state = *static_cast<ChoiceConstruction*>(payload);
    state.allocation = static_cast<IconPanelItem*>(::nfs::memory::runtime::Allocate(0x4c));
    state.armed = true;
    IconPanelItem* const item = state.allocation;
    if (item != nullptr) {
        if (state.option == IconPanelItem::PauseOption::Inline) {
            item->Initialize(state.key, reinterpret_cast<void*>(state.help), nullptr);
            auto* const fields = static_cast<volatile IconPanelItem*>(item);
            fields->table = state.table;
            fields->unk_45 = 1;
            state.item = item;
        } else {
            const unsigned char available = state.tuningAvailability
                ? CustomTuningScreen::CurrentCarHasTuning() : 0;
            state.item = item->InitializePauseOption(state.option, state.key,
                reinterpret_cast<void*>(state.help), nullptr, available);
        }
    }
    state.armed = false;
}
}

void PauseMenuScreen::AppendChoice(const ChoiceSpec& choice) {
    ChoiceConstruction state{choice.key, choice.help, choice.option, choice.table,
                             choice.cleanupName, choice.tuningAvailability};
    platform::RunWithRuntimeCleanup(ConstructChoice, ReleaseChoice, &state);
    menu.AppendOption(state.item);
}

void PauseMenuScreen::Append(Choice choice, unsigned help) {
    // The names come from the native construction cleanup records.
    ChoiceSpec spec{};
    switch (choice) {
    case Choice::ResumeRace:
        spec = {0x12bb5ea2u, 0xded357e7u, IconPanelItem::PauseOption::ResumeRace, 0,
                NFS_AT(rdata_0089D2A4), false}; break;
    case Choice::SwitchToTuning:
        spec = {0x12bb5ea2u, 0x01bd185cu, IconPanelItem::PauseOption::SwitchToTuning, 0,
                NFS_AT(rdata_0089D2B4), false}; break;
    case Choice::RestartRace:
        spec = {0xb295a6b6u, 0xf893afa1u, IconPanelItem::PauseOption::RestartRace, 0,
                NFS_AT(rdata_0089D32C), false}; break;
    case Choice::SwitchToOptions:
        spec = {0x520de4e3u, 0x2b5a03a8u, IconPanelItem::PauseOption::SwitchToOptions, 0,
                NFS_AT(rdata_0089D2C8), false}; break;
    case Choice::ResumeFreeRoam:
        spec = {0x483238fdu, 0x6a3672a2u, IconPanelItem::PauseOption::ResumeFreeRoam, 0,
                NFS_AT(rdata_0089D2DC), true}; break;
    case Choice::QuitMainMenu:
        spec = {0x4c9e34e6u, 0xe950b7afu, IconPanelItem::PauseOption::QuitMainMenu, 0,
                NFS_AT(rdata_0089D304), false}; break;
    case Choice::QuitQuickRace:
        spec = {0x4c9e34e6u, 0x4349998bu, IconPanelItem::PauseOption::QuitQuickRace, 0,
                NFS_AT(rdata_0089D2F0), false}; break;
    case Choice::QuitRaceToFreeRoam:
        spec = {0x56ffbd2cu, 0x9dc599b0u, IconPanelItem::PauseOption::QuitRaceToFreeRoam, 0,
                NFS_AT(rdata_0089D314), false}; break;
    case Choice::QuitRace:
        spec = {0x4c9e34e6u, 0x3c14c420u, IconPanelItem::PauseOption::QuitRace, 0,
                NFS_AT(rdata_0089C294), false}; break;
    }
    if (help != 0) spec.help = help;
    AppendChoice(spec);
}

void PauseMenuScreen::AppendInline(Choice choice, unsigned help) {
    ChoiceSpec spec{};
    switch (choice) {
    case Choice::ResumeRace:
        spec = {0x12bb5ea2u, 0xded357e7u, IconPanelItem::PauseOption::Inline, NFS_AT(rdata_0089B890, 0x9bc),
                NFS_AT(rdata_0089D2A4), false}; break;
    case Choice::RestartRace:
        spec = {0xb295a6b6u, 0xf893afa1u, IconPanelItem::PauseOption::Inline, NFS_AT(rdata_0089B890, 0x9cc),
                NFS_AT(rdata_0089D32C), false}; break;
    case Choice::SwitchToOptions:
        spec = {0x520de4e3u, 0x2b5a03a8u, IconPanelItem::PauseOption::Inline, NFS_AT(rdata_0089B890, 0x9d4),
                NFS_AT(rdata_0089D2C8), false}; break;
    case Choice::QuitQuickRace:
        spec = {0x4c9e34e6u, 0x4349998bu, IconPanelItem::PauseOption::Inline, NFS_AT(rdata_0089B890, 0x9ec),
                NFS_AT(rdata_0089D2F0), false}; break;
    case Choice::QuitRace:
        spec = {0x4c9e34e6u, 0x3c14c420u, IconPanelItem::PauseOption::Inline, NFS_AT(rdata_0089B890, 0x9fc),
                NFS_AT(rdata_0089C294), false}; break;
    default: __builtin_unreachable();
    }
    if (help != 0) spec.help = help;
    AppendChoice(spec);
}

void PauseMenuScreen::BuildRestrictedOptions() {
    if (CurrentSession()->kind == 2) {
        if (CurrentRank() <= 0xf && !VersionMatches_56dc00()) {
            Append(Choice::RestartRace);
            Append(Choice::QuitRace);
            Append(Choice::QuitRaceToFreeRoam);
        } else {
            AppendInline(Choice::RestartRace);
            AppendInline(Choice::QuitRace, 0x690e9b7cu);
        }
    } else {
        AppendInline(Choice::RestartRace);
        const auto* const race = CurrentSession()->parameters;
        if (IsChallenge(race)) Append(Choice::QuitMainMenu);
        else AppendInline(Choice::QuitQuickRace);
    }
}

void PauseMenuScreen::BuildRaceOptions(
    bool raceInProgress, const race::RaceParameters* const volatile& parameters) {
    if (!raceInProgress) {
        bool includeQuit = true;
        bool includeTuning = true;
        unsigned help = 0x690e9b7cu;
        if (CurrentRank() > 0xf) includeTuning = false;
        else if (VersionMatches_56dc00()) {}
        else if (static_cast<const volatile PursuitData&>(CurrentPursuitData()).inPursuit != 0) includeQuit = false;
        else help = 0x3c14c420u;
        Append(Choice::SwitchToTuning);
        if (includeQuit) Append(Choice::QuitRace, help);
        if (includeTuning) Append(Choice::ResumeFreeRoam);
        Append(Choice::SwitchToOptions);
        return;
    }
    const auto* const race = parameters;
    const bool epic = race != nullptr && race->Read<unsigned char>(0x4393f69bu) != 0;
    const bool includeTuning = CurrentRank() <= 0xf;
    const bool returnToFreeRoam = includeTuning && !(VersionMatches_56dc00() || epic);
    Append(Choice::ResumeRace);
    Append(Choice::RestartRace);
    Append(Choice::QuitRace, returnToFreeRoam ? 0x3c14c420u : 0x690e9b7cu);
    if (returnToFreeRoam) Append(Choice::QuitRaceToFreeRoam);
    if (includeTuning) Append(Choice::ResumeFreeRoam);
    Append(Choice::SwitchToOptions);
}

void PauseMenuScreen::BuildFreeRoamOptions() {
    if (::nfs::sim::SimulationWorld::UserMode() == 1) {
        AppendInline(Choice::ResumeRace);
        AppendInline(Choice::RestartRace);
        AppendInline(Choice::QuitQuickRace);
        AppendInline(Choice::SwitchToOptions);
        return;
    }
    AppendInline(Choice::ResumeRace);
    AppendInline(Choice::RestartRace);
    const auto* const race = CurrentSession()->parameters;
    if (IsChallenge(race)) Append(Choice::QuitMainMenu);
    else Append(Choice::QuitQuickRace);
    if (!::nfs::race::IsTollboothRaceActive() && !IsChallenge(race))
        Append(Choice::ResumeFreeRoam);
    AppendInline(Choice::SwitchToOptions);
}

void PauseMenuScreen::BuildOptions() {
    if (PrepareRestrictedSelection()) {
        BuildRestrictedOptions();
        return;
    }
    auto* const session = CurrentSession();
    if (session->kind == 2) BuildRaceOptions(session->mode != 0, session->parameters);
    else BuildFreeRoamOptions();
}
}  // namespace nfs::frontend
