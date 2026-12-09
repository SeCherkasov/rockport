#pragma once
#include "game/frontend/screens/native_main_menu_screen.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/car/parts/native_car_part_resolver.h"
#include "game/frontend/garage/native_car_performance.h"
#include <array>
#include <optional>
#include <utility>
namespace nfs::frontend::native {
class NativeTextResources;
// CustomizePaint palettes and ordinary/Junkman performance selection.
// The shared cart stages signed RideInfo parts and native upgrade levels.
class NativeMenuPaint {
public:
    static std::string_view Destination(std::string_view package,unsigned category,unsigned action);
    void SetPerformanceCategory(unsigned category){performanceCategory_=category;}
    void SetPaintCategory(unsigned category){paintCategory_=category;paintSlot_=category==0x303u?78:76;}
    void BeginVinyl(const NativePlayerCar& car,unsigned category){SetPaintCategory(category);vinylCar_=car;}
    void SetProfile(std::span<const std::uint8_t> profile);
    void BeginCar(const NativePlayerCar& car);
    void AdoptPendingParts(const NativePlayerCar& car,unsigned title=0);
    bool HasPartChanges()const;
    bool BindPackage(NativePackage&,const NativeTextResources&,const std::filesystem::path&,
                     const NativePlayerCar&,std::string& error,unsigned language=0);
    bool HandleMessage(MainMenuEvent);
    bool CanNavigate(std::uint32_t message)const;
    void Update(float seconds);
    std::uint32_t ButtonGuid(std::uint32_t hit) const;
    const NativePlayerCar* TakePreview();
    const NativePlayerCar& Original()const{return original_;}
    bool HasPendingPaint()const;
    bool HasPerformanceChanges()const;
    bool StageMaximumPerformance(const std::filesystem::path&,const NativePlayerCar&,std::string& error);
    bool BindShoppingCart(NativePackage&,const NativeTextResources&,std::string& error);
    void CartCaller(std::string_view caller){cartCaller_=caller;}
    bool TakeCheckoutRequest(){return std::exchange(checkoutRequested_,false);}
    NativePlayerCar PendingCar()const;
    void DiscardPaint(){pendingPaint_.reset();pendingUpgrades_={};pendingJunkman_={};pendingParts_={};}
    void PaintApplied(){original_=PendingCar();DiscardPaint();}
    MainMenuTransition TakeTransition();
    std::span<const MainMenuEvent> PendingEvents()const{return events_;}
    void ClearEvents(){events_.clear();}
    std::span<const int> Palette()const{return palettes_[brand_];}
    unsigned SelectedIndex()const{return selected_[brand_];}
    unsigned Brand()const{return brand_;}
private:
    void Publish();
    void PublishCart();
    bool BindPerformance(NativePackage&,const NativeTextResources&,const std::filesystem::path&,
                         const NativePlayerCar&,std::string&);
    void PublishPerformance();
    void RefreshPerformancePreview();
    unsigned SelectedPerformanceLevel()const;
    bool PerformanceLevelAvailable(unsigned level)const;
    std::vector<unsigned> CartKinds()const;
    unsigned PartCartKind(unsigned slot)const;
    void DiscardUnchecked();
    void Select(unsigned);
    void Label(unsigned,unsigned);
    void Text(unsigned,std::u16string_view);
    NativeCarPartResolver parts_;
    std::filesystem::path root_;
    std::vector<std::uint8_t> profile_;
    NativePackage* package_=nullptr;
    const NativeTextResources* text_=nullptr;
    NativePlayerCar original_,preview_;
    bool originalBound_=false;
    std::array<std::optional<std::int16_t>,139> pendingParts_{};
    std::array<unsigned,139> pendingPartTitles_{};
    NativeCarPerformance performance_;
    MainMenuScreen performanceMenu_;
    std::array<unsigned,7> maximumUpgrades_{};
    std::array<std::optional<unsigned>,7> pendingUpgrades_{};
    std::array<bool,7> pendingJunkman_{};
    std::array<int,7> unlockedOrdinals_{};
    bool allUpgradesAvailable_=false,junkmanUnlocked_=false,junkmanAvailable_=false;
    bool performanceActive_=false,performanceLoaded_=false,paintPartsLoaded_=false;
    unsigned performanceCategory_=0x207u,performanceKind_=5,performanceSelected_=0;
    unsigned inductionTitle_=0xbb6812bbu;
    std::array<std::vector<int>,3> palettes_;
    std::array<unsigned,3> selected_{};
    std::optional<std::pair<unsigned,std::array<unsigned,3>>> showcasePalette_;
    unsigned brand_=0;
    unsigned paintSlot_=76;
    unsigned paintCategory_=0x301u,layerCount_=0;
    std::optional<NativePlayerCar> vinylCar_;
    bool VinylPalette()const{return paintCategory_>=0x402u && paintCategory_<=0x409u;}
    float previewSeconds_=0;
    bool previewPending_=false;
    std::optional<std::int16_t> pendingPaint_;
    bool cartActive_=false,checkoutRequested_=false;
    std::array<bool,147> cartRetain_{};
    unsigned cartSelected_=0,cartFirst_=0;
    std::string cartCaller_="Paint.fng";
    float cartX_=0,cartY_=0,cartBackingLeft_=0,cartMarkHeight_=0;
    std::vector<MainMenuEvent> events_;
    MainMenuTransition transition_{};
};
}
