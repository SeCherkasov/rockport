#pragma once
#include "game/car/parts/native_car_part_resolver.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/frontend/screens/native_main_menu_screen.h"
#include <optional>
#include <utility>

namespace nfs::render {class TextureArchive;}
namespace nfs::frontend::native {
class NativeTextResources;
class NativeMenuPaint;
// Authored CustomizeHud/Parts/Spoiler/Rims catalogs share the same signed
// RideInfo part indices. The shopping-cart owner retains the transaction.
class NativeMenuParts {
public:
    static std::string_view Destination(unsigned category);
    static bool Supports(unsigned category);
    static unsigned SlotTitle(unsigned slot);
    unsigned TitleKey()const{return title_;}
    int SelectedPart()const{return selected_<parts_.size()?parts_[selected_]:-1;}
    void SetProfile(std::span<const std::uint8_t> profile){profile_.assign(profile.begin(),profile.end());}
    bool PrepareResources(render::TextureArchive&,void* device,std::string& error);
    bool BindPackage(NativePackage&,const NativeTextResources&,const std::filesystem::path&,
                     const NativePlayerCar&,unsigned category,std::string& error);
    bool BindSlot(NativePackage&,const NativeTextResources&,const std::filesystem::path&,
                  const NativePlayerCar&,unsigned category,unsigned slot,unsigned title,unsigned icon,std::string& error,
                  std::span<const int> candidates={});
    bool HandleMessage(MainMenuEvent);
    bool CanNavigate(std::uint32_t message)const {
        return !parts_.empty() && (message==0x9120409eu ? selected_>0 :
            message==0xb5971bf1u && selected_+1<parts_.size());
    }
    void Update(float seconds);
    std::uint32_t ButtonGuid(std::uint32_t hit) const;
    const NativePlayerCar* TakePreview();
    const NativePlayerCar& PendingCar()const{return preview_;}
    bool TakeStageRequest(){return std::exchange(stageRequested_,false);}
    MainMenuTransition TakeTransition(){return std::exchange(transition_,{});}
    std::span<const MainMenuEvent> PendingEvents()const{return events_;}
    void ClearEvents(){events_.clear();}
    unsigned Category()const{return category_;}
    int RimDiameter()const{return rimDiameter_;}
    unsigned SpoilerStyle()const{return spoilerStyle_;}
    static unsigned RimBrand(unsigned category);
private:
    void Publish();
    bool BindWindow(std::string& error);
    void Select(unsigned);
    bool RebuildPartVariants(std::string& error);
    void StepRimDiameter(int direction);
    void StepSpoilerStyle(int direction);
    NativeCarPartResolver resolver_;
    std::filesystem::path root_;
    NativePackage* package_=nullptr;
    const NativeTextResources* text_=nullptr;
    NativePlayerCar original_,preview_;
    MainMenuScreen menu_;
    std::vector<int> parts_;
    std::vector<int> variantParts_;
    std::vector<std::uint8_t> profile_;
    unsigned category_=0,slot_=0,selected_=0;
    std::optional<int> showcasePart_;
    unsigned title_=0,icon_=0;
    unsigned first_=0,capacity_=1;
    unsigned rpmCeiling_=7000;
    bool gaugeReady_=false;
    bool rimsActive_=false,spoilersActive_=false;
    unsigned spoilerStyle_=0;
    int rimDiameter_=0,rimMinimum_=0,rimMaximum_=0;
    float previewSeconds_=0;
    bool previewPending_=false,stageRequested_=false;
    std::vector<MainMenuEvent> events_;
    MainMenuTransition transition_{};
};
}
