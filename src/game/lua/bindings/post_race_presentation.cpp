#include "game/net/sessions/online_manager_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/message/names/shared_message_keys.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/sim/world.h"
#include "game/lua/bindings/post_race_presentation.h"
#include "core/original.h"
#include "game/race/status/race_status.h"
#include "game/race/parameters/race_parameters.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio { bool NFS_THISCALL IsMusicActive_701070(void*); }
namespace nfs::race { unsigned NFS_THISCALL Pending_735620(void*); }
namespace nfs::sweep06 { void* NFS_THISCALL UCrc32_UCrc32(void*, const char*); }
namespace nfs::message {
void* NFS_THISCALL MControlPathfinder_MControlPathfinder(void*, unsigned char,
    unsigned, unsigned, unsigned);
void* NFS_THISCALL Construct_641fe0(void*, unsigned);
void* NFS_THISCALL Construct_623a90(void*, void*, unsigned, unsigned);
}
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void*);
void* NFS_THISCALL EShowResults_EShowResults(void*, unsigned, unsigned char);
unsigned BitOfIndex_573020(unsigned);
}

namespace nfs::lua {
namespace {
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class T> volatile T& Field(void* object, unsigned offset) {
    return Global<T>(reinterpret_cast<unsigned>(object) + offset);
}
race::RaceStatus* CurrentRace() {
    return Global<race::RaceStatus*>(::nfs::race::PublishedRaceStatus::Address());
}
} // namespace

struct PostRacePresentation::Construction {
    void* storage;
    Screen screen;
    bool armed;
};

void PostRacePresentation::Construct(void* context) {
    auto& state = *static_cast<Construction*>(context);
    switch (state.screen) {
    case Screen::Milestones:
        message::Construct_641fe0(state.storage, 0);
        break;
    case Screen::Pause:
        message::Construct_623a90(state.storage, nullptr, 1, 0);
        break;
    case Screen::Results:
        frontend::EShowResults_EShowResults(state.storage, 0, 0);
        break;
    }
    // Normal construction transfers the event to the existing event system.
    state.armed = false;
}

void PostRacePresentation::Rollback(void* context) {
    auto& state = *static_cast<Construction*>(context);
    if (state.armed) {
        state.armed = false;
        message::EventArena::Account(state.storage);
    }
}

void PostRacePresentation::Queue(Screen screen) {
    const unsigned bytes = screen == Screen::Milestones ? 12u :
        screen == Screen::Pause ? 20u : 16u;
    void* const storage = message::EventArena::Allocate(bytes);
    if (storage == nullptr) return;
    Construction state{storage, screen, true};
    platform::RunWithRuntimeCleanup(Construct, Rollback, &state);
}

bool PostRacePresentation::ShowOnline() {
    // Native Pending's contract here is AL; its upper result bits are irrelevant.
    if (static_cast<unsigned char>(race::Pending_735620(
            reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)))) == 0) return false;
    Queue(Screen::Results);
    return true;
}

void PostRacePresentation::SendPursuitControl(unsigned kind) {
    // The constructor can reach the CRC word: reload it only after construction.
    volatile unsigned crc;
    sweep06::UCrc32_UCrc32(const_cast<unsigned*>(&crc),
        reinterpret_cast<const char*>(NFS_AT(eventMessageKey)));
    unsigned message[8];
    void* const built = message::MControlPathfinder_MControlPathfinder(
        message, 0, kind, 0, 0);
    Field<unsigned>(built, 4) = crc;
    frontend::Hermes_Message_Deliver(built);
}

void PostRacePresentation::ShowPursuit(bool won, bool music) {
    if (music) SendPursuitControl(won ? 14u : 15u);
    Queue(won ? Screen::Milestones : Screen::Pause);
}

void PostRacePresentation::ShowPhotoFinish() {
    // Native captures the port owner before publishing the photo flag.
    void* const portOwner = Global<void*>(NFS_AT(bss_0091CF90));
    Global<unsigned char>(NFS_AT(bss_0091CF41)) = 1;
    const unsigned port = static_cast<unsigned>(static_cast<int>(
        Field<signed char>(portOwner, 12)));
    const unsigned parameter = frontend::BitOfIndex_573020(port);
    void* const screens = Global<void*>(NFS_AT(publishedFrontendController));
    ::nfs::frontend::ScreenPackageStack::Push(screens,
        reinterpret_cast<unsigned char*>(NFS_AT(rdata_00897420)), nullptr,
        reinterpret_cast<void*>(parameter), 1);
}

void PostRacePresentation::ShowIncoming(const volatile unsigned char* won) {
    auto* const initialStatus = CurrentRace();
    if (initialStatus != nullptr) race::RaceStatus::FinalizeRaceStats(initialStatus);
    if (ShowOnline()) return;
    auto* const status = CurrentRace();
    if (status == nullptr) return;
    auto* const parameters = static_cast<race::RaceParameters*>(
        static_cast<volatile race::RaceStatus*>(status)->parameters);
    if (parameters->ReadFlag(0x2b1f54f6u, 7u) != 0) {
        void* const sound = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
        const bool music = sound != nullptr && audio::IsMusicActive_701070(sound);
        // This read follows the pursuit and music callbacks, from the actual cell.
        const bool heldWon = *won != 0;
        ShowPursuit(heldWon, music);
        return;
    }
    if (static_cast<volatile race::RaceStatus*>(CurrentRace())->racePhase != 1) return;
    if (*won != 0 && ::nfs::sim::SimulationWorld::UserMode() != 1) {
        ShowPhotoFinish();
        return;
    }
    Queue(Screen::Results);
}

} // namespace nfs::lua
