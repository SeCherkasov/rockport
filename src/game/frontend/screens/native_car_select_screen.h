#pragma once

#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/frontend/screens/native_quick_race_screen.h"
#include "game/frontend/widgets/heat_level_numeric.h"
#include "game/race/session/native_race_launch.h"

namespace nfs::render { class TextureArchive; }
namespace nfs::frontend::native {
class NativeTextResources;

// Retail Car_Select.fng / GarageScreen (7C1770, 7BF7B0), local Quick Race.
void PublishNativeCarPerformance(NativePackage&,const render::TextureArchive&,const NativePlayerCar*);
class NativeCarSelectScreen {
public:
    bool BindPackage(NativePackage&, const NativePlayerCarCatalog&,
        race::native::NativeRaceLaunch&, std::uint32_t selectionFlags,
        const NativeTextResources&, const render::TextureArchive&, std::string& error,unsigned stampKey=0);
    bool HandleMessage(MainMenuEvent);
    void ReloadCatalog(const NativePlayerCarCatalog&,unsigned selectedRecord);
    void Update(float seconds);
    void PreviewReady();
    std::span<const MainMenuEvent> PendingEvents() const { return events_; }
    void ClearEvents() { events_.clear(); }
    NativeQuickRaceTransition TakeTransition();
    const NativePlayerCar* SelectedCar() const;
    std::uint64_t PreviewRevision() const { return previewRevision_; }
    unsigned Category() const { return category_; }
    std::size_t SelectedIndex() const { return selected_; }
    std::size_t CarCount() const { return choices_.size(); }
    bool InputLive() const { return inputLive_; }
    bool AllowsNavigation(std::uint32_t message) const {
        if(!inputLive_)return false;
        if(message==0x9120409eu || message==0xb5971bf1u)return choices_.size()>1;
        return (selectionFlags_&0x21u)==0;
    }
private:
    bool FirstCarLot() const { return (selectionFlags_&0x8001u)==0x8001u; }
    bool CareerGarage() const { return (selectionFlags_&0x8001u)==1u; }
    void Rebuild();
    void Refresh();
    void PublishPerformance();
    void PublishCareerHeat();
    void StepCar(int direction);
    void StepCategory(int direction);
    NativePackage* package_ = nullptr;
    const NativePlayerCarCatalog* catalog_ = nullptr;
    race::native::NativeRaceLaunch* launch_ = nullptr;
    const NativeTextResources* text_ = nullptr;
    const render::TextureArchive* textures_ = nullptr;
    std::vector<const NativePlayerCar*> choices_;
    std::array<std::uint32_t,4> remembered_{};
    std::vector<MainMenuEvent> events_;
    NativeQuickRaceTransition transition_{};
    std::uint32_t selectionFlags_ = 0, pending_ = 0;
    unsigned category_ = 1;
    unsigned stampKey_=0;
    std::size_t selected_ = 0;
    std::uint64_t previewRevision_ = 0;
    float selectionSeconds_ = 0;
    bool inputLive_ = false,returningFromShowcase_=false;
    bool previewPending_=false;
    HeatLevelMeterState heat_{};
    bool heatBound_=false;
};
}
