#include "game/frontend/engine/native_global_layers.h"

#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/render/resources/texture_archive.h"
#include "game/time/published_clock_ticks.h"

#include <array>
#include <bit>
#include <string>

namespace nfs::frontend::native {
namespace {
void Visible(NativeObject& object, bool shown) {
    // FEObject::ShowTree/HideTree (0x00514CC0/0x00514C70) preserve suppressed
    // objects. A parent visibility gate also hides all of its descendants.
    if (shown && (object.flags & 0x40u) != 0) return;
    object.flags |= 0x02400000u;
    if (shown) object.flags &= ~1u;
    else object.flags |= 1u;
}
void Localize(NativeObject& object, std::uint32_t key) {
    object.textHash = key;
    object.flags &= ~2u;
    object.text.clear();
}
}

bool NativeGlobalLayers::Initialize(NativePackageRegistry& registry,
                                    NativeTextResources& text,
                                    render::TextureArchive& textures,
                                    std::string& error) {
    registry_ = &registry;
    text_ = &text;
    textures_ = &textures;
    trax_ = nullptr;
    traxEvents_.Clear();
    trackActive_ = movieActive_ = false;
    trackPending_ = false;
    trackStamp_ = 0;
    error.clear();
    return true;
}

bool NativeGlobalLayers::BindMainMenuButtons(NativePackage& package, std::string& error) {
    auto* quit = package.FindHash(0xc0a32823u);
    auto* statistics = package.FindHash(0xd6463100u);
    auto* quitLabel = package.FindHash(0x001335f0u);
    auto* statisticsLabel = package.FindHash(0xe010d8e7u);
    if (!quit || !statistics || !quitLabel || !statisticsLabel ||
        quit->kind != 5 || statistics->kind != 5 ||
        quitLabel->kind != 2 || statisticsLabel->kind != 2) {
        error = "MainMenu.fng is missing its authored Quit/Game Stats controls";
        return false;
    }
    // The controls and their key images are authored in MainMenu.fng. Keep
    // their transforms, textures and click responses; bind only live state.
    Localize(*quitLabel, 0xc51fbf74u);       // PC_QUIT
    Localize(*statisticsLabel, 0x7f7340afu);
    Visible(*quit, true);
    Visible(*statistics, true); // The shortcut remains visible when loading an alias is cancelled.
    error.clear();
    return true;
}

bool NativeGlobalLayers::PublishTrack(TraxNowPlaying track, bool movieActive,
                                      std::string& error, bool driving) {
    if (!registry_ || !text_ || !textures_) {
        error = "frontend global layers are not initialized";
        return false;
    }
    // SummonChyron (0x00595ED0) suppresses publication during a movie. Do not
    // let the authored placeholder song become visible without playback data.
    movieActive_ = movieActive;
    if (movieActive) return true;
    if (track.title.empty() || track.artist.empty()) {
        error = "now-playing notification requires title and artist";
        return false;
    }
    auto* package = registry_->Materialize("EA_Trax.fng", error);
    if (!package) return false;
    const std::array<std::uint32_t, 3> keys{0xf5387816u, 0x11db9e17u, 0x48097852u};
    const std::array<std::string_view, 3> lines{track.title, track.artist, track.album};
    std::array<NativeObject*, 3> objects{};
    std::array<std::u16string, 3> decoded;
    float widest = 0;
    for (std::size_t i = 0; i < keys.size(); ++i) {
        objects[i] = package->FindHash(keys[i]);
        if (!objects[i] || objects[i]->kind != 2) {
            error = "EA_Trax.fng is missing its authored track text fields";
            return false;
        }
        auto* font = text_->BindFont(objects[i]->resourceHash, *textures_);
        if (!font) { error = "EA Trax text font is not resident"; return false; }
        // SettleTraxHud (0x0058D670) uses a 256-word widening buffer and picks
        // the 185/250-unit layout from the widest of these exact font runs.
        std::array<unsigned short, 256> wide{};
        const std::string line(lines[i]);
        text_->Widen(line.c_str(), wide);
        decoded[i].assign(reinterpret_cast<const char16_t*>(wide.data()));
        const auto address = static_cast<std::uint16_t>(
            reinterpret_cast<std::uintptr_t>(wide.data()));
        const float width = static_cast<float>(font->font.MeasureRun(
            {wide.data(), address}, objects[i]->flags, 0, 0));
        if (!(widest > width)) widest = width;
    }
    for (auto& object : package->Objects()) object.SelectScript(0x001744b3u);
    for (std::size_t i = 0; i < objects.size(); ++i) {
        objects[i]->text = std::move(decoded[i]);
        objects[i]->textHash = 0xffffffffu;
        objects[i]->flags |= 2u;
    }
    traxEvents_.Clear();
    trax_ = package;
    const std::uint32_t layout = widest <= 185.0f ? 0x57521f29u :
                                 widest <= 250.0f ? 0x57520493u : 0x73d17048u;
    traxEvents_.Dispatch(*trax_, {layout});
    traxEvents_.Dispatch(*trax_, {NativePackageRegistry::NameHash(driving ? "TRAX_POS_1" : "TRAX_POS_2")});
    traxEvents_.Dispatch(*trax_, {NativePackageRegistry::NameHash(driving ? "WIDESCREEN_MODEHUD" : "WIDESCREEN_MODE")});
    // SummonChyron595ED0 stamps the published wall clock. MaybeRebuild595E80
    // waits 20000 quarter-millisecond ticks outside FE mode3, independently
    // of the elapsed time supplied to the package animation.
    trackStamp_ = std::bit_cast<std::uint32_t>(copy::publishedWallClockTicks);
    trackPending_ = driving;
    trackActive_ = trackStamp_ != 0u && trackStamp_ != 0x7fffffffu;
    error.clear();
    return true;
}

void NativeGlobalLayers::StopTrack() {
    trackActive_ = false;
    trackPending_ = false;
    trackStamp_ = 0;
    traxEvents_.Clear();
}
void NativeGlobalLayers::Advance(std::int32_t elapsedMilliseconds) {
    AdvanceSeconds(static_cast<float>(elapsedMilliseconds)/1000.f);
}
void NativeGlobalLayers::AdvanceSeconds(float elapsedSeconds) {
    if (trackActive_ && !movieActive_ && trax_) {
        if (trackPending_) {
            const auto now = std::bit_cast<std::uint32_t>(copy::publishedWallClockTicks);
            const auto elapsed = std::bit_cast<std::int32_t>(now - trackStamp_);
            if (elapsed < 20000) return;
            trackPending_ = false;
            // SettleTraxHud58D670 starts the authored scripts at this point;
            // none of the waiting interval belongs to their animation.
            return;
        }
        traxEvents_.AdvanceSeconds(*trax_,elapsedSeconds);
    }
}
std::vector<MainMenuEvent> NativeGlobalLayers::TakeNotifications() {
    return traxEvents_.TakeNotifications();
}
std::vector<FrontendPackageRequest> NativeGlobalLayers::TakePackageRequests() {
    return traxEvents_.TakePackageRequests();
}
} // namespace nfs::frontend::native
