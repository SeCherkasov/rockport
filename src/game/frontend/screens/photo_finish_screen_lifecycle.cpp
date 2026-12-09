#include "game/time/published_clock_ticks.h"
#include "game/race/status/race_publication.h"
#include "game/camera/controllers/ice_manager.h"
#include "game/frontend/screens/photofinishscreen.h"
#include "game/audio/nis/sound_channel_flags.h"

#include "game/race/parameters/race_parameters.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

namespace nfs::frontend {
void* SelectNodeOfKind1_5251a0(const char*, const void*);
void SetDirectorValue_471b60(int, unsigned);
}
namespace nfs::str { unsigned Hash(const char*); }

namespace nfs::frontend {
namespace {
struct ScreenCredits {
    PhotoFinishScreen* screen;
    volatile int stage = -1;
};
void ReleaseRemaining(void*);
void ReleaseOne(void* payload) {
    auto& credits = *static_cast<ScreenCredits*>(payload);
    const int stage = credits.stage;
    credits.stage = stage - 1;
    if (stage == 1)
        SillyTextureStreamerManager::Unload(
            reinterpret_cast<SillyTextureStreamerManager*>(
                reinterpret_cast<unsigned char*>(credits.screen) + 0x3c));
    else if (stage == 0)
        credits.screen->base.Destroy();
}
void ReleaseRemaining(void* payload) {
    auto& credits = *static_cast<ScreenCredits*>(payload);
    if (credits.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
}
struct Construction : ScreenCredits {
    void* setup;
    volatile unsigned* allocationCell;
};
void* CurrentRace() {
    return *reinterpret_cast<void* volatile*>(::nfs::race::PublishedRaceStatus::Address());
}
const race::RaceParameters* Parameters(void* session) {
    return *reinterpret_cast<race::RaceParameters* volatile*>(
        static_cast<unsigned char*>(session) + 0x1968);
}
}

SillyTextureStreamerManager* PhotoFinishScreen::Streamer() {
    return reinterpret_cast<SillyTextureStreamerManager*>(
        reinterpret_cast<unsigned char*>(this) + 0x3c);
}

void PhotoFinishScreen::LoadFinishTexture() {
    // The flag is queried before the fresh session's kind is tested.
    const unsigned char boss = static_cast<unsigned char>(
        Parameters(CurrentRace())->ReadFlag(0xff5ee5d6u, 5));
    void* const session = CurrentRace();
    const unsigned kind = *reinterpret_cast<volatile unsigned*>(
        static_cast<unsigned char*>(session) + 0x1964);
    const char* name;
    if (kind == 2 && boss != 0)
        name = reinterpret_cast<const char*>(NFS_AT(rdata_008A1750));
    else
        name = reinterpret_cast<const char*>(Parameters(session)->Read<unsigned>(0x038a3b53u));
    auto* const fields = static_cast<volatile PhotoFinishScreen*>(this);
    fields->textureHash = str::Hash(name);
    const char* const package = fields->base.packageName;
    void* const image = SelectNodeOfKind1_5251a0(package, reinterpret_cast<const void*>(0x286a9cd4u));
    const unsigned hash = fields->textureHash;
    SillyTextureStreamerManager::Load(Streamer(), reinterpret_cast<void*>(hash), image);
}

PhotoFinishScreen* PhotoFinishScreen::Initialize(void* setup, volatile unsigned& allocationCell) {
    Construction state{{this}, setup, &allocationCell};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Construction*>(payload);
        auto* const self = state.screen;
        auto* const fields = static_cast<volatile PhotoFinishScreen*>(self);
        self->base.Initialize(state.setup);
        fields->base.table = NFS_AT(rdata_008A0F30);
        fields->summaryStarted = 0;
        fields->cinematicStarted = 0;
        const unsigned mode = reinterpret_cast<volatile unsigned*>(state.setup)[2];
        state.stage = 0;
        fields->mode = mode;
        fields->textureHash = 0;
        SillyTextureStreamerManager::Initialize(self->Streamer(),
            reinterpret_cast<const char*>(NFS_AT(rdata_008A1764)));
        const unsigned selectedMode = fields->mode;
        state.stage = 1;
        if (selectedMode == 0) self->LoadFinishTexture();
        fields->cinematicStarted = *reinterpret_cast<volatile unsigned*>(NFS_AT(publishedWallClockTicks));
        SetDirectorValue_471b60(1, 0x3f400000u);
        audio::SoundChannelFlags::Apply(1, 0xf, reinterpret_cast<void*>(NFS_AT(rdata_008A1744)));
        // The event credit nests inside the still-live streamer/base credits.
        PublishEvent(*state.allocationCell, Event::Slowdown);
        state.stage = -1;
    }, ReleaseRemaining, &state);
    return this;
}

void PhotoFinishScreen::Destroy() {
    ScreenCredits state{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<ScreenCredits*>(payload);
        auto* const self = state.screen;
        static_cast<volatile PhotoFinishScreen*>(self)->base.table = NFS_AT(rdata_008A0F30);
        state.stage = 1;
        SillyTextureStreamerManager::ReleaseCompleted(self->Streamer());
        volatile unsigned savedAllocation = 0;
        auto* const pending = reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CF40));
        if (*pending != 0) {
            *pending = 0;
            PublishEvent(savedAllocation, Event::Abandon);
        }
        const void* const empty = reinterpret_cast<const void*>(NFS_AT(sharedZeroSentinel));
        camera::ICEManager::SetPlaybackNamesEntry(
            reinterpret_cast<camera::ICEManager*>(NFS_AT(iceManagerStorage)),
            static_cast<const char*>(empty), static_cast<const char*>(empty));
        PublishEvent(savedAllocation, Event::Sound, 0);
        audio::SoundChannelFlags::Apply(0, 1, reinterpret_cast<void*>(NFS_AT(rdata_008A0F24)));
        *reinterpret_cast<volatile unsigned char*>(NFS_AT(bss_0091CF41)) = 0;
        // Disarm each action before calling it; a nested unwind still releases the base.
        state.stage = 0;
        SillyTextureStreamerManager::Unload(self->Streamer());
        state.stage = -1;
        self->base.Destroy();
    }, ReleaseRemaining, &state);
}
} // namespace nfs::frontend
