#include "game/frontend/screens/native_menu_decals.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/screens/native_quit_dialog.h"

namespace nfs::frontend::native {
bool NativeMenuDecals::BindPackage(NativePackage& package,const NativeTextResources& text,
        const std::filesystem::path& root,const NativePlayerCar& car,unsigned region,unsigned location,std::string& error){
    if(package.Name()!="Decals.fng"){error="ordinary decal selector requires Decals.fng";return false;}
    if(region<0x501||region>0x506||((region==0x503||region==0x504)&&(location<0x601||location>0x606))){error="invalid decal region/location";return false;}
    if(root_!=root){if(!resolver_.Load(root,error))return false;root_=root;}
    package_=&package;text_=&text;region_=region;location_=location;slot_=NativeDecalSlot(region,location);error_.clear();transition_={};
    title_=location>=0x601&&location<=0x606?0x7d212cfau+location-0x601:NativeDecalRegions()[region-0x501].title;
    const int installed=car.parts[slot_];installed_=installed;
    const unsigned own=resolver_.TaggedValue(installed,0xebb03e66u);
    named_=installed<0||own==resolver_.TaggedValue(installed,NativePackageRegistry::NameHash("NAME"));
    return BindPalette(car,error);
}
bool NativeMenuDecals::BindPalette(const NativePlayerCar& car,std::string& error){
    const auto candidates=NativeDecalVariants(resolver_,car.modelName,slot_,named_);
    if(candidates.size()<2){error="decal slot has no authored variants in the selected palette";return false;}
    if(!parts_.BindSlot(*package_,*text_,root_,car,location_,slot_,title_,0,error,candidates))return false;
    PublishPalette();return true;
}
void NativeMenuDecals::PublishPalette(){
    package_->SetTreeVisible(0x53639a10u,true);
    package_->SetTreeVisible(0x18a4384fu,true);
    package_->SetTreeVisible(0xd0582febu,parts_.SelectedPart()==installed_);
    if(auto* label=package_->FindHash(0x889bacb6u)){
        label->text.clear();label->textHash=named_?0x41f0a3a5u:0x436a98e9u;label->flags=(label->flags&~2u)|0x00400000u;
    }
}
std::uint32_t NativeMenuDecals::ButtonGuid(std::uint32_t hit)const {
    constexpr unsigned extra[]{0x53639a10u,0x18a4384fu};
    const auto guid=package_?NativeButtonGuid(*package_,hit,extra):0;
    return guid?guid:parts_.ButtonGuid(hit);
}
bool NativeMenuDecals::HandleMessage(MainMenuEvent event){
    if(event.message==0x0c407210u&&event.first){
        if(const auto* object=package_->FindGuid(ButtonGuid(unsigned(event.first)))){
            if(object->hash==0x53639a10u)event={0x5073ef13u};
            else if(object->hash==0x18a4384fu)event={0xc519bfbfu};
        }
    }
    if(event.message==0xc519bfbfu){transition_={"Showcase.fng"};return true;}
    // PaintSelectionScreen::TogglePalette retains the selected brand when
    // switching between its normal and _WHITE part records.
    if(event.message==0x5073ef13u||event.message==0xd9feec59u||event.message==0xc519bfc4u){
        NativePlayerCar car=parts_.PendingCar();
        car.parts[slot_]=static_cast<std::int16_t>(parts_.SelectedPart());
        const unsigned brand=resolver_.TaggedValue(car.parts[slot_],0xebb03e66u);
        named_=!named_;
        const auto next=NativeDecalVariants(resolver_,car.modelName,slot_,named_);
        for(int part:next)if(part>=0&&resolver_.TaggedValue(part,0xebb03e66u)==brand){car.parts[slot_]=static_cast<std::int16_t>(part);break;}
        if(!BindPalette(car,error_))return false;
        return true;
    }
    return parts_.HandleMessage(event);
}
void NativeMenuDecals::Update(float seconds){parts_.Update(seconds);PublishPalette();}
}
