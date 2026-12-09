#include "game/frontend/screens/native_settings_screen.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/portoptions.h"
#include <array>
#include <utility>

namespace nfs::frontend::native {
namespace {
unsigned Hash(std::string_view name) { return NativePackageRegistry::NameHash(name); }
}

bool NativeSettingsScreen::Matches(std::string_view package, std::uint32_t flags) {
    if ((flags & 0x10u) == 0) return false;
    const auto hash = Hash(package);
    return hash == Hash("MainMenu_Sub.fng") || hash == Hash("Options.fng") ||
           hash == Hash("OptionsPCDisplay.fng") || hash==Hash("Credits.fng") || NativeMenuJukebox::Matches(package) || hash==Hash("Options_PC_Controller.fng");
}

bool NativeSettingsScreen::BindPackage(NativePackage& package,
        const NativeTextResources& text,const NativeLanguageSelection& language,audio::NativeMenuMusic& music,bool pad,
        std::span<const std::uint8_t> profile,std::string& error,bool endGame) {
    activePackage_=&package;
    pageEvents_.clear();
    pageLeaving_ = false;
    transition_ = {};
    selector_ = package.Hash() == Hash("MainMenu_Sub.fng");
    creditsActive_=package.Hash()==Hash("Credits.fng");
    if(jukeboxActive_ && !NativeMenuJukebox::Matches(package.Name()))music.CancelPreview();
    jukeboxActive_=NativeMenuJukebox::Matches(package.Name());
    controlsActive_=package.Hash()==Hash("Options_PC_Controller.fng");
    if(controlsActive_)return controls_.BindPackage(package,text,profile,pad,error);
    if(jukeboxActive_)return jukebox_.BindPackage(package,text,music.Tracks(),profile,error);
    if(creditsActive_)return credits_.BindPackage(package,std::filesystem::current_path(),language,error,true,endGame);
    if (selector_) {
        // SettingsMainScreen::AppendSettingsRows for the local frontend.
        constexpr std::array choices{
            MainMenuOption{0xf37af144u, kExtendedOptionsTitle, 0u},
            MainMenuOption{0xf37af144u, 0xe76cd783u, 0u},
            MainMenuOption{0x8a006328u, 0xe8e24508u, 2u},
            MainMenuOption{0x4df98fb2u, 0xd0cf6ee1u, 3u},
            MainMenuOption{0xd708efefu, 0xf760eabeu, 1u},
            MainMenuOption{0xa04a7b26u, 0x04dc6db5u, 4u},
            MainMenuOption{0xc52ccbf6u,0xdcfb6b36u,5u},
            MainMenuOption{0x51009e20u, 0x0905101fu, 6u}};
        if (!menu_.BindCatalogue(package, choices, 0, error, category_)) return false;
        if (auto* title = package.FindHash(0xb71b576du)) {
            const auto publish = [&](auto&& self, NativeObject& object) -> void {
                if (object.kind == 2) {
                    object.textHash = 0x4eca678cu;
                    object.text.clear();
                    object.flags &= ~2u;
                }
                for (const auto child : object.children) self(self, package.Objects()[child]);
            };
            publish(publish, *title);
        }
        return true;
    }
    if (!options_.BindPackage(package, text, error)) return false;
    constexpr unsigned pages[]{NativeRaceOptions::ExtendedCategory, 0, 2, 3, 1, 4};
    options_.OpenPage(pages[category_]);
    return true;
}

bool NativeSettingsScreen::HandleMessage(MainMenuEvent event) {
    if(controlsActive_){
        const bool handled=controls_.HandleMessage(event);
        if(controls_.TakeGamepadOptionsRequest()){padOptions_=true;transition_={"Options.fng"};}
        else if(auto next=controls_.TakeTransition(); !next.package.empty())transition_={"MainMenu_Sub.fng"};
        return handled;
    }
    if(jukeboxActive_) {
        if(event.message==0x0c407210u && event.first) {
            if(const auto* widget=activePackage_->FindGuid(jukebox_.ButtonGuid(event.first))) {
                if(widget->hash==0x73dcb662u)event={0x406415e3u};
                else if(widget->hash==0xc0a32823u)event={0x911ab364u};
                else if(widget->hash==0xd6463100u)event={0xc519bfc3u};
                else if(widget->hash==0x01bcfc29u)event={0xc519bfc4u};
            }
        }
        const bool handled=jukebox_.HandleMessage(event);
        if(auto next=jukebox_.TakeTransition(); !next.package.empty())transition_={"MainMenu_Sub.fng"};
        return handled;
    }
    if(creditsActive_) {
        const bool handled=credits_.HandleMessage(event);
        if(auto next=credits_.TakeTransition(); !next.package.empty())transition_=next;
        return handled;
    }
    if (!selector_) {
        if (pageLeaving_) {
            if (event.message == 0xe1fde1d1u) {
                transition_ = {padOptions_ ? "Options_PC_Controller.fng" : "MainMenu_Sub.fng"};
                padOptions_ = false;
            }
        } else if (options_.Input(event)) {
            // OptionsScreen completes the return on the authored LEAVE notification.
            pageLeaving_ = true;
            pageEvents_.push_back({0xcb1aa27fu});
        }
        return true;
    }
    const bool handled = menu_.HandleMessage(event);
    const auto action = menu_.TakeCompletedAction();
    if (action.message == 0x911ab364u) transition_ = {"MainMenu.fng"};
    else if (action.message == 0x0c407210u) {
        category_ = static_cast<unsigned>(menu_.SelectedIndex());
        transition_ = {category_ == 7 ? "Credits.fng" : category_ == 6 ? "EA_Trax_Jukebox.fng" : category_ == 5 ? "Options_PC_Controller.fng" : category_ == 2 ? "OptionsPCDisplay.fng" : "Options.fng"};
    }
    return handled;
}

MainMenuTransition NativeSettingsScreen::TakeTransition() {
    return std::exchange(transition_, {});
}
}
