#include "game/sim/interface_index_storage.h"
#include "game/frontend/screens/tutorial_movie_names.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/race/status/race_publication.h"
#include "game/frontend/widescreen.h"
#include "game/frontend/screens/quit_to_frontend_event.h"
#include "game/lua/bindings/script_intro_movies.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/message/events/arena.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/status/race_status.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend { void PlaySafehouseIntroMovie_525d20(); }
namespace nfs::world { void StoreScalar_7696b0(float value); }
namespace nfs::message {
void* NFS_THISCALL Construct_62f820(void* self, const char* name);
unsigned* MNotifyMovieFinished__GetKind(unsigned* out);
void* NFS_THISCALL Post_654af0(void* message, unsigned channel);
}

namespace nfs::lua {
namespace {

struct __attribute__((may_alias)) SafehouseActivity {
    unsigned unk00;
    attrib::CollectionHandle collection;
};
struct __attribute__((may_alias)) SafehouseManager {
    unsigned char unk00[0x108];
    unsigned collection;
    unsigned pendingCollection;
    unsigned char introPending;
};
struct __attribute__((may_alias)) IntroProfile {
    unsigned char unk00[0xac];
    unsigned completedTutorials;
    unsigned char safehouseIntroState;
};
struct __attribute__((may_alias)) IntroProfiles {
    unsigned char unk00[0x10];
    IntroProfile* first;
};
struct __attribute__((may_alias)) LocalMoviePlayers {
    void** entries;
    unsigned unk04;
    unsigned count;
};
using ProfileIndex = int NFS_THISCALL(void* player);
struct __attribute__((may_alias)) MoviePlayerTable {
    unsigned unk00[7];
    ProfileIndex* profileIndex;
};
struct __attribute__((may_alias)) MoviePlayer {
    MoviePlayerTable* table;
};
struct MovieFinishedMessage {
    unsigned kind;
    unsigned recipient;
    unsigned bytes;
    unsigned payload;
};
static_assert(__builtin_offsetof(SafehouseActivity, collection) == 4);
static_assert(__builtin_offsetof(SafehouseManager, collection) == 0x108);
static_assert(__builtin_offsetof(SafehouseManager, pendingCollection) == 0x10c);
static_assert(__builtin_offsetof(SafehouseManager, introPending) == 0x110);
static_assert(__builtin_offsetof(IntroProfile, completedTutorials) == 0xac);
static_assert(__builtin_offsetof(IntroProfile, safehouseIntroState) == 0xb0);
static_assert(__builtin_offsetof(IntroProfiles, first) == 0x10);
static_assert(__builtin_offsetof(LocalMoviePlayers, count) == 8);
static_assert(__builtin_offsetof(MoviePlayerTable, profileIndex) == 0x1c);
static_assert(sizeof(MovieFinishedMessage) == 0x10);

SafehouseManager* ReadSafehouseManager() {
    return reinterpret_cast<SafehouseManager*>(::nfs::attrib::GameplayManager::Current());
}
IntroProfiles* ReadProfiles() {
    return *reinterpret_cast<IntroProfiles* volatile*>(NFS_AT(bss_0091CF90));
}
race::RaceStatus* ReadRaceStatus() {
    return *reinterpret_cast<race::RaceStatus* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}
volatile LocalMoviePlayers& LocalPlayers() {
    return *reinterpret_cast<volatile LocalMoviePlayers*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
}

IntroProfile* IndexedProfile(IntroProfiles* profiles, int index) {
    // The native index is a full register: the byte displacement wraps at 32 bits.
    const unsigned address = reinterpret_cast<unsigned>(profiles) +
        __builtin_offsetof(IntroProfiles, first) + static_cast<unsigned>(index) * 4u;
    return *reinterpret_cast<IntroProfile* volatile*>(address);
}

} // namespace

struct ScriptIntroMovies::MovieRequest {
    unsigned volatile* actualActivity;
    const char* tutorial;
    void* volatile allocation;
    volatile bool constructionArmed;
};

void ScriptIntroMovies::PublishSafehouseActivity(void* activity) {
    if (activity == nullptr) return;
    const unsigned key = static_cast<SafehouseActivity*>(activity)->collection.Key();
    static_cast<volatile SafehouseManager&>(*ReadSafehouseManager()).collection = key;
    static_cast<volatile SafehouseManager&>(*ReadSafehouseManager()).pendingCollection = key;
    static_cast<volatile SafehouseManager&>(*ReadSafehouseManager()).introPending = 1u;
}

void ScriptIntroMovies::ConstructMovie(void* payload) {
    auto& request = *static_cast<MovieRequest*>(payload);
    const bool safehouse = request.actualActivity != nullptr;
    void* const event = message::EventArena::Allocate(safehouse ? 0x10u : 0xcu);
    request.allocation = event;
    if (safehouse) *request.actualActivity = reinterpret_cast<unsigned>(event);
    request.constructionArmed = true;
    if (event != nullptr) {
        if (safehouse) {
            const char* const package = frontend::widescreen::SelectRetailIntroMoviePackage();
            ::nfs::frontend::QuitToFrontendEvent::ConstructEntry(event, 2u, package);
        } else {
            message::Construct_62f820(event, request.tutorial);
        }
    }
    request.constructionArmed = false;
}

void ScriptIntroMovies::UnwindMovie(void* payload) {
    auto& request = *static_cast<MovieRequest*>(payload);
    if (!request.constructionArmed) return;
    request.constructionArmed = false;
    // Safehouse funclet876590 reloads the reused incoming cell; tutorial's
    // funclet876730 instead reloads its own saved allocation word.
    void* const event = request.actualActivity != nullptr
        ? reinterpret_cast<void*>(*request.actualActivity) : request.allocation;
    message::EventArena::Account(event);
}

void ScriptIntroMovies::BeginSafehouseIncoming(unsigned volatile* actualActivity) {
    void* const activity = reinterpret_cast<void*>(*actualActivity);
    PublishSafehouseActivity(activity);
    IntroProfile* const profile = static_cast<volatile IntroProfiles&>(*ReadProfiles()).first;
    static_cast<volatile IntroProfile&>(*profile).safehouseIntroState = 0x10u;
    frontend::PlaySafehouseIntroMovie_525d20();
    world::StoreScalar_7696b0(0.0f);
    MovieRequest request{actualActivity, nullptr, nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructMovie, UnwindMovie, &request);
}

const char* ScriptIntroMovies::SelectTutorial() {
    race::RaceStatus* const initialStatus = ReadRaceStatus();
    if (initialStatus == nullptr) return nullptr;
    if (*reinterpret_cast<volatile int*>(NFS_AT(bss_00926064)) != 0) return nullptr;
    if (static_cast<volatile race::RaceStatus&>(*initialStatus).mode != 2) return nullptr;
    if (LocalPlayers().count == 0) return nullptr;
    void* const player = *static_cast<void* volatile*>(LocalPlayers().entries);
    if (player == nullptr) return nullptr;
    MoviePlayerTable* const table = static_cast<volatile MoviePlayer&>(
        *static_cast<MoviePlayer*>(player)).table;
    const int index = static_cast<volatile MoviePlayerTable&>(*table).profileIndex(player);
    IntroProfiles* const profiles = ReadProfiles();
    race::RaceStatus* const currentStatus = ReadRaceStatus();
    IntroProfile* const profile = IndexedProfile(profiles, index);
    void* const parameters = static_cast<volatile race::RaceStatus&>(*currentStatus).parameters;
    if (parameters == nullptr) return nullptr;

    unsigned bit;
    const char* name;
    switch (static_cast<race::RaceParameters*>(parameters)->RaceType()) {
    case 2:
        bit = 0x40u;
        name = frontend::kTutorialMovieNames->drag;
        break;
    case 4:
        bit = 0x100u;
        name = frontend::kTutorialMovieNames->tollbooth;
        break;
    case 5:
        bit = 0x80u;
        name = frontend::kTutorialMovieNames->speedtrap;
        break;
    default:
        return nullptr;
    }
    const unsigned completed = static_cast<volatile IntroProfile&>(*profile).completedTutorials;
    if ((completed & bit) != 0) return nullptr;
    static_cast<volatile IntroProfile&>(*profile).completedTutorials = completed | bit;
    return name;
}

void ScriptIntroMovies::NotifyMovieFinished() {
    unsigned kind;
    message::MNotifyMovieFinished__GetKind(&kind);
    MovieFinishedMessage finished{kind, 0u, 0x10u, 0u};
    message::Post_654af0(&finished, 0x20d60dbfu);
}

void ScriptIntroMovies::PlayTutorial() {
    const char* const tutorial = SelectTutorial();
    if (tutorial == nullptr) {
        NotifyMovieFinished();
        return;
    }
    MovieRequest request{nullptr, tutorial, nullptr, false};
    platform::RunWithRuntimeCleanup(ConstructMovie, UnwindMovie, &request);
}

} // namespace nfs::lua
