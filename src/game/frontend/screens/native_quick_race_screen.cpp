#include "game/frontend/screens/native_quick_race_screen.h"

#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/screens/native_quit_dialog.h"

#include <array>
#include <utility>

namespace nfs::frontend::native {

bool NativeQuickRaceScreen::Matches(std::string_view package,
                                    std::uint32_t selectionFlags) {
    // MakeByFlags_570660 tests options and career modes before bits 10/2.
    return NativePackageRegistry::NameHash(package) ==
               NativePackageRegistry::NameHash("MainMenu_Sub.fng") &&
           (CareerMode(selectionFlags) ||
            (selectionFlags & (0x10u | 1u | 0x100u | 4u)) == 4u);
}

bool NativeQuickRaceScreen::BindPackage(NativePackage& package, bool restricted,
                                        std::uint32_t selectionFlags,
                                        std::string& error,std::uint32_t careerFlags,bool signedIn,bool storageEnabled) {
    transition_ = {};
    selectionFlags_ = selectionFlags;
    signedIn_=signedIn;
    storageEnabled_=storageEnabled;
    raceTypes_ = (selectionFlags & 0x400u) != 0;
    backDisabled_=CareerMode(selectionFlags)&&!SafeHouseMode(selectionFlags)&&(careerFlags&0x800u);
    if (!Matches(package.Name(), selectionFlags)) {
        error = "package/mode does not belong to the race entry menu";
        return false;
    }
    if (CareerMode(selectionFlags)) {
        // CareerSessionScreen::BuildMenu 532890 is the career main menu;
        // CareerMainScreen::BuildMenu 532220 is the separate Safe House.
        if (!SafeHouseMode(selectionFlags)) {
            // 532890 keeps New Career and Load Profile after Resume. Bit 800
            // removes Resume and selects Load (CareerSession navigation).
            std::vector<MainMenuOption> choices;
            if ((careerFlags & 1u) && !(careerFlags & 0x800u))
                choices.push_back({0xc1c089ceu,0xe072db21u,0u});
            choices.push_back({0xe7353be7u,(careerFlags&1u)?0x17e18f87u:0x6005281eu,1u});
            choices.push_back({0x2287e063u,0x0018ecffu,2u});
            return menu_.BindCatalogue(package,choices,0x8fff61f2u,error,
                (careerFlags&0x800u)?choices.size()-1:selectedCareer_);
        }
        std::vector<MainMenuOption> choices{
            {0x12bb5ea2u, 0x01bd185cu, 0u},
            {0x2c14ac23u, 0x80b9ff9bu, 1u},
            {0xc6a1a6e0u, 0x00d5f627u, 2u}};
        if(careerFlags & 0x10u)choices.push_back({0x2fd8b206u,0xac22f27eu,3u});
        if(storageEnabled)choices.push_back({0x228b7e32u,0x001c8aceu,4u});
        return menu_.BindCatalogue(package, choices, 0xe596c4a3u, error, selectedSafeHouse_);
    }
    if (raceTypes_) {
        // OnlineModeMenuScreen::BuildOptions_7AA900 in the local mode.
        // Item reaction 7AA8B0 publishes the item's stored RaceType tag.
        constexpr std::array choices{
            MainMenuOption{0xe9638d3eu, 0x034fa2c1u, 1u},
            MainMenuOption{0x2521e5ebu, 0xb94fd70eu, 0u},
            MainMenuOption{0xaaab31e9u, 0x6f547e4cu, 2u},
            MainMenuOption{0x3a015595u, 0x4930f5fcu, 3u},
            MainMenuOption{0x66c9a7b6u, 0xee1edc76u, 5u}};
        // Restricted content exposes the first authored race type only. The
        // caller currently supplies the retail mode through restricted=false.
        const auto catalogue = restricted
            ? std::span<const MainMenuOption>(choices).first(1)
            : std::span<const MainMenuOption>(choices);
        // RefreshLabels targets group B71B576D. SetObjectTextKey (525220)
        // publishes its language key to both text leaves bound by the scroller.
        if (!menu_.BindCatalogue(package, catalogue, 0x1f203817u, error, selectedType_))
            return false;
        // The real mode owner queues this package event after rebuilding.
        // It is dispatched by the session with the other owner messages.
        menu_.QueuePackageEvent(0x21828323u);
        return true;
    }
    // BuildChoices_7AA730, reaction slots 7AA6C0 and 7AA710. These are
    // texture/localization keys; their bytes remain in the installed bundles.
    constexpr std::array choices{
        MainMenuOption{0xe6313967u, 0xb5e8f82fu, 0u},
        MainMenuOption{0x2a49b5e2u, 0x25bbd4c3u, 1u}};
    return menu_.BindCatalogue(package,
        std::span<const MainMenuOption>(choices).subspan(restricted ? 1 : 0),
        0xcdf0cc03u, error, selectedQuick_);
}

bool NativeQuickRaceScreen::HandleMessage(MainMenuEvent event) {
    if(backDisabled_&&event.message==0x911ab364u)return false;
    if (event.message==0x0c407210u && event.first) {
        constexpr unsigned back[]{0xc0a32823u};
        if(NativeButtonGuid(*menu_.Package(),unsigned(event.first),back)) {
            if(backDisabled_)return false;
            event.message=0x911ab364u;
            menu_.QueuePackageEvent(0x587c018bu);
        }
    }
    if (CareerMode(selectionFlags_) && !SafeHouseMode(selectionFlags_) && menu_.InputLive() &&
        event.message==0x0c407210u) {
        const auto& option=menu_.Options()[menu_.SelectedIndex()];
        if ((!event.first || event.first==option.objectGuid) && option.selectionBits==2u) {
            selectedCareer_=menu_.SelectedIndex();
            transition_={"",selectionFlags_,1,-1,NativeCareerEntry::LoadProfile};
            return true;
        }
        // PickPort 532750 asks storage before starting over an existing career.
        if ((!event.first || event.first==option.objectGuid) && option.selectionBits==1u &&
            (!signedIn_ || option.help==0x17e18f87u)) {
            selectedCareer_=menu_.SelectedIndex();
            transition_={"",selectionFlags_,1,-1,signedIn_?NativeCareerEntry::ConfirmNewCareer:NativeCareerEntry::NewCareer};
            return true;
        }
    }
    if (SafeHouseMode(selectionFlags_) && menu_.InputLive() && event.message==0x0c407210u) {
        const auto& option=menu_.Options()[menu_.SelectedIndex()];
        // CResumeFreeRoam::Notify (51FF10) opens the modal on button press.
        // Its owner and garage remain visible while the player chooses.
        if (option.selectionBits==0 && (!event.first || event.first==option.objectGuid)) {
            transition_={"",selectionFlags_,1,-1,NativeCareerEntry::ConfirmFreeRoam};
            return true;
        }
        if(option.selectionBits==4 && (!event.first || event.first==option.objectGuid)) {
            selectedSafeHouse_=menu_.SelectedIndex();
            transition_={"",selectionFlags_,1,-1,NativeCareerEntry::ConfirmSaveProfile};
            return true;
        }
    }
    const bool handled = menu_.HandleMessage(event);
    const auto completed = menu_.TakeCompletedAction();
    // 7A2E20 runs its screen-switch arm only after IconScrollerMenu has
    // replayed the remembered action in response to the real E1FDE1D1.
    if (completed.message == 0x911ab364u) {
        if (CareerMode(selectionFlags_)) {
            if (SafeHouseMode(selectionFlags_)) selectedSafeHouse_=0;
            else selectedCareer_=0;
        } else if (!raceTypes_) selectedQuick_=0;
        selectedType_ = 0; // SetLastButton_571EB0(package, 0) on Back.
        // CareerMain::ReturnToGarage (531EA0) skips the profile menu when storage is disabled.
        if (SafeHouseMode(selectionFlags_) && !storageEnabled_) {
            transition_={"MainMenu.fng",selectionFlags_ & ~1u,0};
            return handled;
        }
        transition_ = SafeHouseMode(selectionFlags_)
            ? NativeQuickRaceTransition{"MainMenu_Sub.fng", 0x100u, 1}
            : raceTypes_ && !CareerMode(selectionFlags_)
            ? NativeQuickRaceTransition{"MainMenu_Sub.fng", selectionFlags_ & ~0x400u, 1}
            : NativeQuickRaceTransition{"MainMenu.fng", selectionFlags_, 0};
    } else if (completed.message == 0x0c407210u) {
        const auto mode = menu_.Options()[menu_.SelectedIndex()].selectionBits;
        if (CareerMode(selectionFlags_)) {
            if (SafeHouseMode(selectionFlags_)) selectedSafeHouse_=menu_.SelectedIndex();
            else selectedCareer_=menu_.SelectedIndex();
            transition_ = !SafeHouseMode(selectionFlags_) ? NativeQuickRaceTransition{"MainMenu_Sub.fng",1u,1} :
                mode==0?NativeQuickRaceTransition{"",selectionFlags_,1,-1,NativeCareerEntry::ConfirmFreeRoam}:
                NativeQuickRaceTransition{mode==2?"Car_Select.fng":mode==3?"RapSheetLogin.fng":
                    "SafeHouseReputationOverview.fng",selectionFlags_,1};
        } else if (raceTypes_) {
            selectedType_ = menu_.SelectedIndex();
            transition_ = {"Track_Select.fng", selectionFlags_, 1, static_cast<std::int32_t>(mode)};
        } else {
            selectedQuick_=menu_.SelectedIndex();
            if (mode == 0) transition_ = {"Quick_Race_Brief.fng", selectionFlags_, 1};
            else if (mode == 1) transition_ = {"MainMenu_Sub.fng", selectionFlags_ | 0x400u, 1};
        }
    }
    return handled;
}

void NativeQuickRaceScreen::Update(float seconds) {
    menu_.Update(seconds);
    if(!menu_.Package())return;
    auto& package=*menu_.Package();
    if(auto* back=package.FindHash(0xc0a32823u)) {
        const auto show=[&](auto&& self,NativeObject& object)->void {
            object.flags=(object.flags&~1u)|0x02400000u|(backDisabled_?1u:0u);
            for(auto child:object.children)self(self,package.Objects()[child]);
        };show(show,*back);
    }
}

NativeQuickRaceTransition NativeQuickRaceScreen::TakeTransition() {
    return std::exchange(transition_, {});
}

} // namespace nfs::frontend::native
