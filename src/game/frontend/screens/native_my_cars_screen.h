#pragma once

#include "game/frontend/screens/native_main_menu_screen.h"
#include "game/frontend/garage/native_player_car_catalog.h"

namespace nfs::render { class TextureArchive; }
namespace nfs::frontend::native {

// GarageCarSelectionScreen (factory 571680) owns MyCarsManager.fng.
// This native browsing owner keeps its custom-car filter and 5x2 icon window.
class NativeMyCarsScreen {
public:
    bool BindPackage(NativePackage&, const NativePlayerCarCatalog&,
                     const render::TextureArchive&, std::string& error);
    static bool BindCustomization(MainMenuScreen&,NativePackage&,unsigned model,unsigned category,std::string& error,unsigned physicsKey=0);
    bool HandleMessage(MainMenuEvent);
    bool CanNavigate(std::uint32_t message) const;
    void Update(float seconds);
    const NativePlayerCar* SelectedCar() const;
    const NativePlayerCar* Highlighted() const {return selected_<cars_.size()?cars_[selected_]:nullptr;}
    void Remember(unsigned key) { remembered_=key;rememberAdd_=false; }
    bool TakeDeleteRequest() {const bool requested=deleteRequested_;deleteRequested_=false;return requested;}
    std::uint32_t ButtonGuid(std::uint32_t hit) const;
    std::span<const MainMenuEvent> PendingEvents() const { return events_; }
    void ClearEvents() { events_.clear(); }
    MainMenuTransition TakeTransition();
private:
    void BeginLeave();
    void Select(std::size_t);
    void PublishSelection();
    void Publish();
    NativePackage* package_ = nullptr;
    const render::TextureArchive* textures_ = nullptr;
    std::vector<const NativePlayerCar*> cars_;
    std::vector<MainMenuEvent> events_;
    MainMenuTransition transition_{};
    std::size_t selected_ = 0, first_ = 0;
    std::uint32_t remembered_ = 0xffffffffu;
    float previewSeconds_ = 0;
    bool rememberAdd_=false,ready_ = false,deleteRequested_=false;
    bool leaving_=false;
};
}
