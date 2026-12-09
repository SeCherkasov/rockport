#pragma once
#include "game/audio/effects/native_frontend_sound.h"

#include "game/frontend/screens/native_quit_dialog.h"
#include "game/frontend/screens/native_menu_controls.h"
#include "game/frontend/screens/native_menu_jukebox.h"
#include "game/frontend/screens/native_menu_credits.h"
#include "game/frontend/screens/native_main_menu_screen.h"
#include "game/frontend/screens/native_race_options.h"

namespace nfs::frontend::native {

// SettingsMainScreen 570660's options arm and its authored page routing.
class NativeSettingsScreen {
public:
    void SetNavigationSound(audio::NativeFrontendSound* sound) {
        options_.SetNavigationSound(sound);controls_.SetNavigationSound(sound);jukebox_.SetNavigationSound(sound);
    }
    static bool Matches(std::string_view package, std::uint32_t flags);
    bool BindPackage(NativePackage&, const NativeTextResources&, const NativeLanguageSelection&, audio::NativeMenuMusic&, bool pad, std::span<const std::uint8_t>, std::string& error,bool endGame=false);
    bool ReadProfile(std::span<const std::uint8_t> bytes, bool metric, std::string& error) {
        options_.UnbindPackage();
        return options_.ReadProfileOptions(bytes, 0, error, metric);
    }
    bool WriteProfile(std::span<std::uint8_t> bytes, std::string& error) const {
        if(controlsActive_)return bytes.empty() || controls_.WriteProfile(bytes,error);
        if(jukeboxActive_)return bytes.empty() || jukebox_.WriteProfile(bytes,error);
        return options_.WriteProfileOptions(bytes, 0, error);
    }
    void Update(float seconds) { if(selector_)menu_.Update(seconds);else if(controlsActive_)controls_.Update(seconds);else if(jukeboxActive_)jukebox_.Update(seconds);else if(!creditsActive_ && !controlsActive_)options_.RefreshPage(); }
    bool HandleMessage(MainMenuEvent);
    bool CreditsActive() const { return creditsActive_; }
    bool PageActive() const { return !selector_; }
    bool AllowsSound(std::uint32_t message) const { return !selector_ || menu_.AllowsSound(message); }
    float MenuMusicGain() const {
        const auto& gains=options_.Settings().audioGains;
        return audio::NativeFrontendChannelGain(gains[0],gains[2]);
    }
    float FrontendEffectsGain() const {
        const auto& gains=options_.Settings().audioGains;
        return audio::NativeFrontendChannelGain(gains[0],gains[4]);
    }
    std::span<const MainMenuOption> Options() const { return menu_.Options(); }
    std::uint32_t ButtonGuid(std::uint32_t hit) const { constexpr unsigned back[]{0xc0a32823u}; return controlsActive_ ? controls_.ButtonGuid(hit) : creditsActive_ && activePackage_ ? NativeButtonGuid(*activePackage_,hit,back) : jukeboxActive_ ? jukebox_.ButtonGuid(hit) : selector_ ? 0 : options_.ButtonGuid(hit); }
    std::span<const MainMenuEvent> PendingEvents() const { return controlsActive_ ? controls_.PendingEvents() : jukeboxActive_ ? jukebox_.PendingEvents() : creditsActive_ ? credits_.PendingEvents() : selector_ ? menu_.PendingEvents() : std::span<const MainMenuEvent>(pageEvents_); }
    void ClearEvents() { if(controlsActive_)controls_.ClearEvents();else if(jukeboxActive_)jukebox_.ClearEvents();else if(creditsActive_)credits_.ClearEvents();else if(selector_)menu_.ClearEvents();else pageEvents_.clear(); }
    std::span<const std::uint8_t> MusicProfile(std::span<const std::uint8_t> saved) const {
        return jukeboxActive_ ? jukebox_.PlaylistProfile() : saved;
    }
    NativeMenuControls* Controls(){return controlsActive_?&controls_:nullptr;}
    bool TakeVideoConfirmationRequest(){return options_.TakeVideoConfirmationRequest();}
    void ResolveVideoConfirmation(bool keep){if(options_.ResolveVideoConfirmation(keep)){pageLeaving_=true;pageEvents_.push_back({0x587c018bu});}}
    bool DiscardPromptRequested() {return jukeboxActive_ && jukebox_.DiscardPromptRequested();}
    void ConfirmDiscard(){jukebox_.ConfirmDiscard();}
    std::optional<unsigned> TakePreview(){return jukeboxActive_?jukebox_.TakePreviewRequest():std::nullopt;}
    MainMenuTransition TakeTransition();
private:
    MainMenuScreen menu_;
    NativeRaceOptions options_;
    std::vector<MainMenuEvent> pageEvents_;
    bool pageLeaving_ = false;
    MainMenuTransition transition_{};
    unsigned category_ = 0;
    NativeMenuControls controls_;
    bool controlsActive_=false,padOptions_=false;
    NativePackage* activePackage_=nullptr;
    NativeMenuJukebox jukebox_;
    bool jukeboxActive_=false;
    NativeMenuCredits credits_;
    bool selector_ = true,creditsActive_=false;
};
}
