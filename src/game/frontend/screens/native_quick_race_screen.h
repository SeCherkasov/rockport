#pragma once

#include "game/frontend/screens/native_main_menu_screen.h"

namespace nfs::frontend::native {

enum class NativeCareerEntry { None, ConfirmFreeRoam, ConfirmRace, FreeRoam, Race, ConfirmFirstCar, BuyFirstCar, NotEnoughCash, PlayFirstRivalMovie, StartRivalChallenge, AdvanceRivalRank, PickRivalReward, FinishRivalRewards, ConfirmMilestone, Milestone, ConfirmBounty, Bounty, BountyTutorial, PursuitTutorial, ConfirmNewCareer, NewCareer, LoadProfile, ConfirmSaveProfile, SaveProfile, SelectGarageCar, ConfirmSellCar, SellCar, ReleaseImpoundedCar };

struct NativeQuickRaceTransition {
    std::string_view package;
    std::uint32_t selectionFlags = 0;
    std::uint8_t frontendMode = 0;
    std::int32_t raceType = -1;
    NativeCareerEntry careerEntry = NativeCareerEntry::None;
};

// MainMenu_Sub.fng, mode-factory bit 2: constructor 7BA3F0, catalogue
// 7AA730, notification 7A2E20. The i686 owner has a historical customization
// name; its real destinations are Quick_Race_Brief and the custom race menu.
// The same package/scroller also publishes CareerMain's native entry choices.
class NativeQuickRaceScreen {
public:
    static bool Matches(std::string_view package, std::uint32_t selectionFlags);
    static bool CareerMode(std::uint32_t selectionFlags) {
        return (selectionFlags & (1u | 0x100u)) != 0 &&
               (selectionFlags & 0x10u) == 0;
    }
    static bool SafeHouseMode(std::uint32_t flags) { return CareerMode(flags) && (flags & 1u); }
    bool BindPackage(NativePackage& package, bool restricted,
                     std::uint32_t selectionFlags, std::string& error,std::uint32_t careerFlags=0,
                     bool signedIn=true,bool storageEnabled=true);
    bool HandleMessage(MainMenuEvent event);
    void Update(float seconds);
    std::span<const MainMenuOption> Options() const { return menu_.Options(); }
    std::size_t SelectedIndex() const { return menu_.SelectedIndex(); }
    bool InputLive() const { return menu_.InputLive(); }
    bool AllowsSound(std::uint32_t message) const { return menu_.AllowsSound(message); }
    std::span<const MainMenuEvent> PendingEvents() const { return menu_.PendingEvents(); }
    void ClearEvents() { menu_.ClearEvents(); }
    NativeQuickRaceTransition TakeTransition();

private:
    MainMenuScreen menu_;
    NativeQuickRaceTransition transition_{};
    std::uint32_t selectionFlags_ = 0;
    bool raceTypes_ = false;
    bool backDisabled_ = false;
    bool signedIn_ = true;
    bool storageEnabled_ = true;
    std::size_t selectedType_ = 0;
    std::size_t selectedCareer_ = 0, selectedSafeHouse_ = 0, selectedQuick_ = 0;
};

} // namespace nfs::frontend::native
