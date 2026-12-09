#pragma once
#include "game/car/parts/native_car_part_resolver.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/frontend/screens/native_main_menu_screen.h"
#include <array>
#include <utility>
namespace nfs::render {class TextureArchive;}
namespace nfs::frontend::native {
class NativeTextResources;
// HudColourSelectionScreen571860: one real gauge style and its three
// original colour slots, staged together in the customization transaction.
class NativeMenuGaugeColours {
public:
    void SetProfile(std::span<const std::uint8_t> bytes){profile_.assign(bytes.begin(),bytes.end());}
    bool BindPackage(NativePackage&,const NativeTextResources&,const std::filesystem::path&,
                     const NativePlayerCar& selected,const NativePlayerCar& installed,std::string& error);
    bool PrepareResources(render::TextureArchive&,void* device,std::string& error);
    bool HandleMessage(MainMenuEvent);
    void Update(float seconds);
    std::uint32_t ButtonGuid(std::uint32_t hit)const;
    const NativePlayerCar* TakePreview(){if(!previewPending_)return nullptr;previewPending_=false;return &preview_;}
    const NativePlayerCar& PendingCar()const{return preview_;}
    bool TakeStageRequest(){return std::exchange(stageRequested_,false);}
    MainMenuTransition TakeTransition(){return std::exchange(transition_,{});}
    std::span<const MainMenuEvent> PendingEvents()const{return events_;}
    void ClearEvents(){events_.clear();}
private:
    void Publish();
    void SelectColour(unsigned);
    unsigned Colour(int part,unsigned fallback)const;
    NativeCarPartResolver resolver_;
    std::filesystem::path root_;
    NativePackage* package_=nullptr;
    const NativeTextResources* text_=nullptr;
    NativePlayerCar selected_,preview_;
    MainMenuScreen menu_;
    std::array<std::vector<int>,3> palettes_;
    std::array<unsigned,3> selections_{};
    std::vector<std::uint8_t> profile_;
    unsigned channel_=0,rpmCeiling_=7000,colourCells_=0;
    bool previewPending_=false,stageRequested_=false;
    std::vector<MainMenuEvent> events_;
    MainMenuTransition transition_{};
};
}
