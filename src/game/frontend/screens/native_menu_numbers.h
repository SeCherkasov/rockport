#pragma once
#include "game/frontend/screens/native_main_menu_screen.h"
#include "game/frontend/screens/native_visual_decal_catalog.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include <utility>

namespace nfs::frontend::native {
class NativeTextResources;
// CustomizeNumberScreen (7B8B80/7C0B30), including its four synchronized slots.
class NativeMenuNumbers {
public:
    void SetCash(unsigned cash){cash_=cash;}
    void SetProfile(std::span<const std::uint8_t> profile){profile_.assign(profile.begin(),profile.end());}
    bool BindPackage(NativePackage&,const NativeTextResources&,const std::filesystem::path&,
                     const NativePlayerCar&,std::string& error,const NativePlayerCar* installed=nullptr);
    bool HandleMessage(MainMenuEvent);
    void Update(float seconds);
    std::uint32_t ButtonGuid(std::uint32_t hit)const;
    const NativePlayerCar* TakePreview();
    const NativePlayerCar& PendingCar()const{return preview_;}
    bool TakeStageRequest(){return std::exchange(stageRequested_,false);}
    MainMenuTransition TakeTransition(){return std::exchange(transition_,{});}
    std::span<const MainMenuEvent> PendingEvents()const{return events_;}
    void ClearEvents(){events_.clear();}
private:
    void Publish();
    void Change(int direction);
    void Text(unsigned hash,std::string_view value);
    void Stage(bool remove);
    bool Available(int part)const;
    NativeCarPartResolver resolver_;
    std::filesystem::path root_;
    NativePackage* package_=nullptr;
    const NativeTextResources* text_=nullptr;
    NativePlayerCar original_,preview_;
    std::array<std::vector<int>,2> variants_;
    std::array<int,2> digit_{{-1,-1}};
    std::array<int,2> installedParts_,cartParts_;
    std::vector<std::uint8_t> profile_;
    unsigned side_=0,cash_=0;
    float previewSeconds_=0;
    bool previewPending_=false,stageRequested_=false;
    std::vector<MainMenuEvent> events_;
    MainMenuTransition transition_{};
};
}
