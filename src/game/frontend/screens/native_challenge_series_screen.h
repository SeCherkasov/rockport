#pragma once
#include "game/frontend/screens/native_quit_dialog.h"
#include "game/frontend/map/native_track_map.h"
#include "game/race/database/native_quick_race_catalog.h"
#include "game/race/session/native_race_launch.h"
#include <optional>
namespace nfs::frontend::native {
bool PrepareNativeChallengeLaunch(const std::filesystem::path&,
    const race::native::NativeQuickRaceEvent&,race::native::NativeRaceLaunch&,std::string& error);
// ChallengeSeriesScreen: 7B5630, 7AE950, 7A4190 and 7AE680. The
// controller owns the authored 4x3 window; gameplay owns accepted launches.
class NativeChallengeSeriesScreen {
public:
    struct Row {
        race::native::NativeQuickRaceEvent event;
        unsigned record=0,icon=0;float goal=0,cash=0;bool won=false;
    };
    bool BindPackage(NativePackage&,NativePackageRegistry&,NativeTextResources&,
                     const std::filesystem::path&,std::span<const std::uint8_t> profile,
                     std::string& error,bool burgerKingUnlocked=false);
    bool BindMap(const NativeTrackMapFrame&,render::TextureArchive&,
                 const std::filesystem::path&,std::string& error);
    bool HandleMessage(MainMenuEvent);
    void Update(float seconds);
    unsigned ButtonGuid(unsigned hit) const;
    NativePackage* DialogPackage(){return dialog_.Active()?&dialog_.Package():nullptr;}
    bool DialogActive() const{return dialog_.Active();}
    bool AllowsNavigation(std::uint32_t message) const {
        if(!package_ || leaving_ || dialog_.Active())return false;
        if(message==0x9120409eu)return selected_%4!=0;
        if(message==0xb5971bf1u)return selected_%4<3 && selected_+1<rows_.size();
        if(message==0x911c0a4bu)return selected_>=4;
        return selected_+4<rows_.size();
    }
    std::span<const Row> Rows() const{return rows_;}
    std::size_t SelectedIndex() const{return selected_;}
    std::size_t FirstVisible() const{return first_;}
    const Row* Selected() const{return selected_<rows_.size()?&rows_[selected_]:nullptr;}
    std::span<const MainMenuEvent> PendingEvents() const{return events_;}
    void ClearEvents(){events_.clear();}
    MainMenuTransition TakeTransition();
    std::optional<race::native::NativeQuickRaceEvent> TakeLaunchRequest();
    std::optional<bool> TakeTransmissionSelection(){return std::exchange(launchManual_,{});}
    bool TakeTutorialRequest();
    void TutorialFinished();
    const std::string& Error() const{return error_;}
private:
    void BeginLeave();
    bool LoadRows(const std::filesystem::path&,std::span<const std::uint8_t>,bool burgerKingUnlocked,std::string&);
    void Select(std::size_t);
    void Publish();
    void RefreshVisuals();
    NativePackage* package_=nullptr;
    NativePackageRegistry* registry_=nullptr;
    NativeTextResources* text_=nullptr;
    std::vector<Row> rows_;
    std::vector<MainMenuEvent> events_;
    std::size_t selected_=0,first_=0;
    unsigned remembered_=0;
    bool mapReady_=false;
    bool tutorialRequested_=false;
    bool leaving_=false;
    bool choosingTransmission_=false,manualTransmission_=false;
    NativeTrackMap map_;
    NativeQuitDialog dialog_;
    MainMenuTransition transition_;
    std::optional<race::native::NativeQuickRaceEvent> launch_;
    std::optional<bool> launchManual_;
    std::string error_;
};
}
