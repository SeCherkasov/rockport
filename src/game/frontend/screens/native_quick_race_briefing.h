#pragma once
#include "game/frontend/screens/native_quick_race_screen.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/race/session/native_race_launch.h"
#include <optional>

namespace nfs::frontend::native {
class NativeTextResources;
// Factory 570AE0 (BlacklistRollScreen): a 30-update roll of real unlocked
// races and eligible profile cars, followed by the authored leave completion.
class NativeQuickRaceBriefing {
public:
    bool BindPackage(NativePackage&,const race::native::NativeQuickRaceCatalog&,
                     std::span<const NativePlayerCar> rivals,NativeTextResources&,
                     const race::native::NativeQuickRaceFilter&,
                     std::span<const race::native::NativeRaceScore> scores,std::string& error);
    bool HandleMessage(MainMenuEvent);
    void Update(float seconds);
    std::span<const MainMenuEvent> PendingEvents() const {return events_;}
    void ClearEvents() {events_.clear();}
    bool InputLive() const {return package_ && remaining_==0 && !leaving_;}
    unsigned RemainingRollTicks() const {return remaining_;}
    const NativePlayerCar* SelectedCar() const {return rivals_.empty()?nullptr:&rivals_[rivalIndex_];}
    const race::native::NativeRaceLaunch& Selection() const {return selected_;}
    std::optional<race::native::NativeRaceLaunch> TakeLaunch();
    NativeQuickRaceTransition TakeTransition();
private:
    void BeginRoll();
    void AdvanceRoll();
    void Publish();
    NativePackage* package_=nullptr;
    NativeTextResources* text_=nullptr;
    std::vector<race::native::NativeQuickRaceEvent> races_;
    std::vector<NativePlayerCar> rivals_;
    std::vector<MainMenuEvent> events_;
    race::native::NativeRaceLaunch selected_{};
    std::optional<race::native::NativeRaceLaunch> launch_;
    NativeQuickRaceTransition transition_{};
    unsigned raceIndex_=0,rivalIndex_=0,remaining_=0;
    bool leaving_=false,back_=false;
};
}
