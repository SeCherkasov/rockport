#include "game/world/original_data/world_object_slots.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/world/roads/trackstreamer.h"
#include "game/frontend/screens/movie_request_state.h"
#include "game/frontend/widescreen.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/in_game_movie_screens.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/audio/original_data/objects.h"

#include "core/hook.h"
#include "game/frontend/manager/manager.h"
#include "game/memory/runtime_memory.h"
#include "game/message/events/arena.h"
#include "game/runtime/frame.h"
#include "game/world/streaming/track_streamer_readiness.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void*, const char*);
void CopyName_515e60(void*, const char*);
void NFS_THISCALL Clear_526050(void*);
}
namespace nfs::init { void* NFS_THISCALL Construct_621e80(void*, unsigned); }
namespace nfs::leaf18 { bool TestGlobals_4b8c40(); }
namespace nfs::memory { void* BumpAllocate(unsigned); }
namespace nfs::str { int CompareNoCase(const char*, const char*); }

namespace nfs::frontend {
namespace {
template<class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template<class Screen> struct ScreenCreation {
    void* const volatile* setup;
    Screen* volatile block = nullptr;
    Screen* result = nullptr;
    volatile bool credited = false;

    static void __attribute__((noipa, force_align_arg_pointer)) Construct(void* payload) {
        auto& state = *static_cast<ScreenCreation*>(payload);
        auto* const block = static_cast<Screen*>(memory::runtime::Allocate(0x50));
        state.block = block;
        state.credited = true;
        if (block != nullptr) {
            // Read the borrowed incoming S4 only after allocation and null gate.
            void* const setup = *state.setup;
            state.result = block->Initialize(setup);
        }
        state.credited = false;
    }
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) ReleaseUnfinished(void* payload) {
        auto& state = *static_cast<ScreenCreation*>(payload);
        if (state.credited) {
            state.credited = false;
            // The factory's own unwind action releases only this held block.
            memory::runtime::Release(state.block);
        }
    }
};

struct __attribute__((may_alias)) MovieRecord {
    const char* package;
    const char* movie;
    unsigned widget;
    unsigned char movieFlag;
    unsigned char hasSubtitles;
    unsigned char unk_e[2];
};
static_assert(sizeof(MovieRecord) == 0x10);
static_assert(offsetof(MovieRecord, movieFlag) == 0xc);

// Retail 58ED22 walks the flags at +0xc; 58ED76 compares against the
// corresponding one-past address. Loading tips begin at the end of the rows.
volatile MovieRecord movieRecords[] = {
    {reinterpret_cast<const char*>(copy::raw::rdata_008972F4),
     reinterpret_cast<const char*>(copy::raw::rdata_0089AC80), 0x58BCF5B6u, 0, 0, {}},
    {reinterpret_cast<const char*>(copy::raw::rdata_008972E4),
     reinterpret_cast<const char*>(copy::raw::rdata_008A00F8), 0x58BCF5B6u, 0, 0, {}},
    {reinterpret_cast<const char*>(copy::raw::rdata_008972D8),
     reinterpret_cast<const char*>(copy::raw::rdata_0089ABD4 + 0xc), 0x58BCF5B6u, 1, 1, {}},
    {reinterpret_cast<const char*>(copy::raw::rdata_008972C4),
     reinterpret_cast<const char*>(copy::raw::rdata_008A00EC), 0x72CF9F38u, 1, 0, {}},
    {reinterpret_cast<const char*>(copy::raw::rdata_008972AC),
     reinterpret_cast<const char*>(copy::raw::rdata_008A00DC), 0x72CF9F38u, 1, 0, {}},
    {reinterpret_cast<const char*>(copy::raw::rdata_00897298),
     reinterpret_cast<const char*>(copy::raw::rdata_0089AC80), 0x58BCF5B6u, 0, 0, {}},
    {reinterpret_cast<const char*>(copy::raw::rdata_00897284),
     reinterpret_cast<const char*>(copy::raw::rdata_008A00F8), 0x58BCF5B6u, 0, 0, {}},
    {reinterpret_cast<const char*>(copy::raw::rdata_00897274),
     reinterpret_cast<const char*>(copy::raw::rdata_0089ABD4 + 0xc), 0x58BCF5B6u, 1, 1, {}},
    {reinterpret_cast<const char*>(copy::raw::rdata_00897260),
     reinterpret_cast<const char*>(copy::raw::rdata_008A00EC), 0x58BCF5B6u, 1, 0, {}},
    {reinterpret_cast<const char*>(copy::raw::rdata_00897248),
     reinterpret_cast<const char*>(copy::raw::rdata_008A00DC), 0x72CF9F38u, 1, 0, {}},
};

template<class Screen> struct MovieConstruction {
    Screen* const screen;
    void* volatile* setup;
    volatile int stage = -1;

    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) ReleaseOne(void* payload) {
        auto& state = *static_cast<MovieConstruction*>(payload);
        const int stage = state.stage;
        state.stage = stage - 1;
        if (stage == 2) {
            // Own funclets read the reused incoming setup cell, not held event.
            message::EventArena::Account(*state.setup);
        } else if (stage == 1) {
            Clear_526050(&state.screen->subtitles);
        } else if (stage == 0) {
            state.screen->base.Destroy();
        }
    }
    static void __attribute__((noipa, force_align_arg_pointer,
        optimize("no-optimize-sibling-calls"))) ReleaseRemaining(void* payload) {
        if (static_cast<MovieConstruction*>(payload)->stage >= 0) {
            platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
        }
    }
};
}

const char* InGameAnyMovieScreen::SelectPackageName() {
    return widescreen::UseRetailWidescreenAssets()
        ? reinterpret_cast<const char*>(NFS_AT(rdata_00897354))
        : reinterpret_cast<const char*>(NFS_AT(rdata_008973B4));
}

InGameAnyMovieScreen* InGameAnyMovieScreen::CreateBorrowed(void* const volatile* setup) {
    ScreenCreation<InGameAnyMovieScreen> state{setup};
    platform::RunWithRuntimeCleanup(ScreenCreation<InGameAnyMovieScreen>::Construct,
        ScreenCreation<InGameAnyMovieScreen>::ReleaseUnfinished, &state);
    return state.result;
}
InGameAnyMovieScreen* InGameAnyMovieScreen::Create(void* setup) {
    return CreateBorrowed(reinterpret_cast<void* const volatile*>(&setup));
}
MovieScreen* MovieScreen::CreateBorrowed(void* const volatile* setup) {
    ScreenCreation<MovieScreen> state{setup};
    platform::RunWithRuntimeCleanup(ScreenCreation<MovieScreen>::Construct,
        ScreenCreation<MovieScreen>::ReleaseUnfinished, &state);
    return state.result;
}
MovieScreen* MovieScreen::Create(void* setup) {
    return CreateBorrowed(reinterpret_cast<void* const volatile*>(&setup));
}

InGameAnyMovieScreen* InGameAnyMovieScreen::Initialize(void* setup) {
    return InitializeBorrowed(reinterpret_cast<void* volatile*>(&setup));
}
InGameAnyMovieScreen* InGameAnyMovieScreen::InitializeBorrowed(void* volatile* setup) {
    MovieConstruction<InGameAnyMovieScreen> state{this, setup};
    platform::RunWithRuntimeCleanup(InitializeOperation,
        MovieConstruction<InGameAnyMovieScreen>::ReleaseRemaining, &state);
    return this;
}
void InGameAnyMovieScreen::InitializeOperation(void* payload) {
    auto& state = *static_cast<MovieConstruction<InGameAnyMovieScreen>*>(payload);
    auto* const screen = state.screen;
    screen->base.Initialize(*state.setup);
    state.stage = 0;
    auto* const fields = static_cast<volatile InGameAnyMovieScreen*>(screen);
    fields->base.table = NFS_AT(rdata_008A0FBC, 0xc);
    screen->subtitles.Initialize();
    state.stage = 1;
    fields->savedControllerPrompts = FEManager::Current()->allowControllerPromptsDuringSimulation;
    FEManager::Current()->allowControllerPromptsDuringSimulation = 0;
    while (NFS_OBJ(carLoaderStorage, .field_14) != 0 ||
           world::TrackLoadingInProgress(&::nfs::world::TrackStreamer::Current()) ||
           ::nfs::Named<bool()>(&::nfs::leaf18::TestGlobals_4b8c40)()) {
        game::UpdateLoadingFrame();
    }
    const char* const trax = reinterpret_cast<const char*>(NFS_AT(rdata_00897414));
    if (::nfs::Named<bool NFS_THISCALL(void*, const char*)>(&NameExists_516b50)(
            NFS_OBJ(publishedFrontendController), trax)) {
        ScreenPackageStack::Current()->PopUncontrolledPackage(trax);
    }
    const char* const movie = MovieRequestState::LoadingName();
    CopyName_515e60(FEPackage::FindCurrentObjectByHash(fields->base.packageName, 0x0348ff9fu), movie);
    screen->subtitles.OpenWhenEnabled(movie, fields->base.packageName);
    void* const event = memory::BumpAllocate(0xc);
    *state.setup = event;
    state.stage = 2;
    if (event != nullptr) {
        ::nfs::Named<void* NFS_THISCALL(void*, unsigned)>(&::nfs::init::Construct_621e80)(
            event, 0x014035fbu);
    }
    state.stage = -1;
}

MovieScreen* MovieScreen::Initialize(void* setup) {
    return InitializeBorrowed(reinterpret_cast<void* volatile*>(&setup));
}
MovieScreen* MovieScreen::InitializeBorrowed(void* volatile* setup) {
    MovieConstruction<MovieScreen> state{this, setup};
    platform::RunWithRuntimeCleanup(InitializeOperation,
        MovieConstruction<MovieScreen>::ReleaseRemaining, &state);
    return this;
}
void MovieScreen::InitializeOperation(void* payload) {
    auto& state = *static_cast<MovieConstruction<MovieScreen>*>(payload);
    auto* const screen = state.screen;
    using State = void* NFS_THISCALL(void*, unsigned, unsigned);
    using Sound = void(unsigned, int, const char*);
    screen->base.Initialize(*state.setup);
    state.stage = 0;
    auto* const fields = static_cast<volatile MovieScreen*>(screen);
    fields->base.table = NFS_AT(rdata_008A17D0, 4);
    fields->movieFlag = 0;
    screen->subtitles.Initialize();
    state.stage = 1;
    void* const event = memory::BumpAllocate(0x10);
    *state.setup = event;
    state.stage = 2;
    if (event != nullptr) {
        ::nfs::CodeAt<State>(0x006253d0u)(event, 1, 1);
    }
    state.stage = 1;
    ::nfs::audio::SoundChannelFlags::Apply(1, 0xb,
        reinterpret_cast<const char*>(NFS_AT(rdata_008A0F64)));
    for (auto& row : movieRecords) {
        auto* const record = &row;
        const char* const recordPackage = record->package;
        const char* const package = fields->base.packageName;
        if (::nfs::Named<int(const char*, const char*)>(&::nfs::str::CompareNoCase)(
                package, recordPackage) != 0) {
            continue;
        }
        const unsigned char flag = record->movieFlag;
        const char* const matchedPackage = fields->base.packageName;
        fields->movieFlag = flag;
        // Native loads the movie word before widget lookup; keep it held.
        const char* const movie = record->movie;
        const unsigned widget = record->widget;
        void* const object = FEPackage::FindCurrentObjectByHash(matchedPackage, widget);
        CopyName_515e60(object, movie);
        if (record->hasSubtitles != 0) {
            const char* const currentPackage = fields->base.packageName;
            const char* const currentMovie = record->movie;
            screen->subtitles.OpenWhenEnabled(currentMovie, currentPackage);
        }
    }
    state.stage = -1;
}

InGameAnyMovieScreen* NFS_THISCALL InGameAnyMovieScreen::InitializeStorage(
        InGameAnyMovieScreen* self, void* setup) {
    return self->InitializeBorrowed(reinterpret_cast<void* volatile*>(&setup));
}
MovieScreen* NFS_THISCALL MovieScreen::InitializeStorage(MovieScreen* self, void* setup) {
    return self->InitializeBorrowed(reinterpret_cast<void* volatile*>(&setup));
}

void InGameAnyMovieScreen::Destroy() {
    MovieConstruction<InGameAnyMovieScreen> state{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyOperation,
        MovieConstruction<InGameAnyMovieScreen>::ReleaseRemaining, &state);
}
void InGameAnyMovieScreen::DestroyOperation(void* payload) {
    auto& state = *static_cast<MovieConstruction<InGameAnyMovieScreen>*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile InGameAnyMovieScreen*>(screen);
    fields->base.table = NFS_AT(rdata_008A0FBC, 0xc);
    const unsigned char saved = fields->savedControllerPrompts;
    state.stage = 1;
    FEManager::Current()->allowControllerPromptsDuringSimulation = saved;
    MovieRequestState::SetActive(false);
    state.stage = 0;
    Clear_526050(&screen->subtitles);
    state.stage = -1;
    screen->base.Destroy();
}
void MovieScreen::Destroy() {
    MovieConstruction<MovieScreen> state{this, nullptr};
    platform::RunWithRuntimeCleanup(DestroyOperation,
        MovieConstruction<MovieScreen>::ReleaseRemaining, &state);
}
void MovieScreen::DestroyOperation(void* payload) {
    auto& state = *static_cast<MovieConstruction<MovieScreen>*>(payload);
    auto* const screen = state.screen;
    static_cast<volatile MovieScreen*>(screen)->base.table = NFS_AT(rdata_008A17D0, 4);
    state.stage = 0;
    Clear_526050(&screen->subtitles);
    state.stage = -1;
    screen->base.Destroy();
}
InGameAnyMovieScreen* InGameAnyMovieScreen::Delete(const unsigned& flags) {
    Destroy();
    // Native58F2A8 reads original S4's low byte only after destruction.
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}
MovieScreen* MovieScreen::Delete(const unsigned& flags) {
    Destroy();
    // Native58EDA8 reads original S4's low byte only after destruction.
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        memory::runtime::Release(this);
    }
    return this;
}
void NFS_THISCALL InGameAnyMovieScreen::DestroyStorage(InGameAnyMovieScreen* self) {
    self->Destroy();
}
void NFS_THISCALL MovieScreen::DestroyStorage(MovieScreen* self) {
    self->Destroy();
}
InGameAnyMovieScreen* NFS_THISCALL InGameAnyMovieScreen::DeleteStorage(
        InGameAnyMovieScreen* self, unsigned flags) {
    return self->Delete(flags);
}
MovieScreen* NFS_THISCALL MovieScreen::DeleteStorage(MovieScreen* self, unsigned flags) {
    return self->Delete(flags);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x0056b680, nfs::frontend::InGameAnyMovieScreen::SelectPackageName);
NFS_DIAGNOSTIC_CODE(0x0056b680, nfs::frontend::InGameAnyMovieScreen::SelectPackageName);
NFS_BIND_CODE(0x0058f2c0, nfs::frontend::InGameAnyMovieScreen::Create);
NFS_DIAGNOSTIC_CODE(0x0058f2c0, nfs::frontend::InGameAnyMovieScreen::Create);
NFS_BIND_CODE(0x00591bb0, nfs::frontend::MovieScreen::Create);
NFS_DIAGNOSTIC_CODE(0x00591bb0, nfs::frontend::MovieScreen::Create);
NFS_BIND_CODE(0x0058f180, nfs::frontend::InGameAnyMovieScreen::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x0058f180, nfs::frontend::InGameAnyMovieScreen::InitializeStorage);
NFS_BIND_CODE(0x0058eca0, nfs::frontend::MovieScreen::InitializeStorage);
NFS_DIAGNOSTIC_CODE(0x0058eca0, nfs::frontend::MovieScreen::InitializeStorage);
NFS_BIND_CODE(0x0057e390, nfs::frontend::InGameAnyMovieScreen::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0057e390, nfs::frontend::InGameAnyMovieScreen::DestroyStorage);
NFS_BIND_CODE(0x0058edc0, nfs::frontend::MovieScreen::DestroyStorage);
NFS_DIAGNOSTIC_CODE(0x0058edc0, nfs::frontend::MovieScreen::DestroyStorage);
NFS_BIND_CODE(0x0058f2a0, nfs::frontend::InGameAnyMovieScreen::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0058f2a0, nfs::frontend::InGameAnyMovieScreen::DeleteStorage);
NFS_BIND_CODE(0x0058eda0, nfs::frontend::MovieScreen::DeleteStorage);
NFS_DIAGNOSTIC_CODE(0x0058eda0, nfs::frontend::MovieScreen::DeleteStorage);
