#pragma once
#include "game/frontend/screens/native_menu_parts.h"
#include "game/frontend/screens/native_visual_decal_catalog.h"

namespace nfs::frontend::native {
// PaintSelectionScreen (7B83A0/7BE040), ordinary named/white decal palettes.
class NativeMenuDecals {
public:
    void SetProfile(std::span<const std::uint8_t> profile){parts_.SetProfile(profile);}
    bool BindPackage(NativePackage&,const NativeTextResources&,const std::filesystem::path&,
                     const NativePlayerCar&,unsigned region,unsigned location,std::string& error);
    bool HandleMessage(MainMenuEvent);
    bool CanNavigate(std::uint32_t message)const{return parts_.CanNavigate(message);}
    void Update(float seconds);
    std::uint32_t ButtonGuid(std::uint32_t hit)const;
    const NativePlayerCar* TakePreview(){return parts_.TakePreview();}
    const NativePlayerCar& PendingCar()const{return parts_.PendingCar();}
    bool TakeStageRequest(){return parts_.TakeStageRequest();}
    MainMenuTransition TakeTransition(){return transition_.package.empty()?parts_.TakeTransition():std::exchange(transition_,{});}
    std::span<const MainMenuEvent> PendingEvents()const{return parts_.PendingEvents();}
    void ClearEvents(){parts_.ClearEvents();}
    unsigned ReturnCategory()const{return location_>=0x601&&location_<=0x606?region_:0x305u;}
    const std::string& Error()const{return error_;}
private:
    bool BindPalette(const NativePlayerCar&,std::string& error);
    void PublishPalette();
    NativeMenuParts parts_;
    NativeCarPartResolver resolver_;
    std::filesystem::path root_;
    NativePackage* package_=nullptr;
    const NativeTextResources* text_=nullptr;
    unsigned region_=0x501,location_=0x501,slot_=0x53,title_=0x301dedd3;
    int installed_=-1;
    bool named_=true;
    std::string error_;
    MainMenuTransition transition_{};
};
}
