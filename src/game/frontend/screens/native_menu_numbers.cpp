#include "game/frontend/screens/native_menu_numbers.h"
#include "game/frontend/screens/native_quit_dialog.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/garage/native_part_availability.h"
#include <algorithm>

namespace nfs::frontend::native {
namespace {
constexpr unsigned Left=0x2a08ba92u,Right=0x1a88dc05u;
constexpr unsigned Slots[]{0x71,0x72,0x69,0x6a};
}
bool NativeMenuNumbers::BindPackage(NativePackage& p,const NativeTextResources& text,
        const std::filesystem::path& root,const NativePlayerCar& car,std::string& error,const NativePlayerCar* installed){
    if(p.Name()!="Numbers.fng"||!p.FindHash(Left)||!p.FindHash(Right)){error="number selector requires the authored Numbers.fng";return false;}
    if(root_!=root){if(!resolver_.Load(root,error))return false;root_=root;}
    if(!ReadNativeNumberVariants(resolver_,car.modelName,variants_,error))return false;
    package_=&p;text_=&text;original_=preview_=car;side_=0;digit_={-1,-1};
    for(unsigned side=0;side<2;++side){
        installedParts_[side]=(installed?*installed:car).parts[0x71+side];
        cartParts_[side]=car.parts[0x71+side];
    }
    for(unsigned side=0;side<2;++side){const auto found=std::find(variants_[side].begin(),variants_[side].end(),int(car.parts[0x71+side]));
        if(found!=variants_[side].end())digit_[side]=int(found-variants_[side].begin());}
    transition_={};events_={{0x1a7240f3u},{0x1b3909aau,p.FindHash(Left)->guid}};
    previewPending_=stageRequested_=false;previewSeconds_=0;Publish();return true;
}
void NativeMenuNumbers::Text(unsigned hash,std::string_view value){
    const auto write=[&](auto&& self,NativeObject& object)->void{
        if(object.kind==2){std::vector<unsigned short> wide(value.size()*2+1);const std::string input(value);text_->Widen(input.c_str(),wide);
            object.text.assign(wide.begin(),std::find(wide.begin(),wide.end(),0));object.textHash=0xffffffffu;object.flags|=0x00400002u;}
        for(auto child:object.children)self(self,package_->Objects()[child]);
    };
    if(auto* object=package_->FindHash(hash))write(write,*object);
}
void NativeMenuNumbers::Publish(){
    if(!package_)return;
    for(unsigned hash:{0x03c458c1u,0xb5c74226u})Text(hash,text_->Lookup(0x6857e5acu));
    Text(Left,digit_[0]<0?"-":std::to_string(digit_[0]));Text(Right,digit_[1]<0?"-":std::to_string(digit_[1]));
    const bool shown=digit_[0]>=0&&digit_[1]>=0;
    const bool locked=shown&&(!Available(variants_[0][digit_[0]])||!Available(variants_[1][digit_[1]]));
    package_->SetTreeVisible(0x7a8355d9u,shown);
    package_->SetTreeVisible(0xcffb7033u,locked);
    package_->SetTreeVisible(0x8d1559a4u,false);
    package_->SetTreeVisible(0xf2492598u,false);
    for(unsigned hash:{0xc0a32823u,0x73dcb662u,0xd6463100u,0x18a4384fu,0xafc82772u}){
        package_->SetTreeVisible(hash,true);
        if(auto* object=package_->FindHash(hash);object&&object->currentScriptHash!=0x5079c8f8u)object->SelectScript(0x5079c8f8u);
    }
    const std::array<int,2> selected{preview_.parts[0x71],preview_.parts[0x72]};
    const bool equipped=selected==installedParts_,queued=selected==cartParts_;
    package_->SetTreeVisible(0xd0582febu,equipped||queued);
    if(auto* icon=package_->FindHash(0xd0582febu))icon->resourceHash=equipped?0x696ae039u:0x1a777e25u;
    events_.push_back({0x1b3909aau,package_->FindHash(side_?Right:Left)->guid});
}
bool NativeMenuNumbers::Available(int part)const {
    // CodeFor5768A0 maps all four number slots to unlock43; 58A020
    // admits stock level0 and the profile's ordinary part level/overrides.
    return NativeCustomPartAvailable(profile_,resolver_,0x71,part);
}
void NativeMenuNumbers::Change(int direction){
    if(digit_[0]<0||digit_[1]<0)digit_={0,0};
    else digit_[side_]=(digit_[side_]+direction+10)%10;
    preview_=original_;
    for(unsigned side=0;side<2;++side){const auto part=static_cast<std::int16_t>(variants_[side][digit_[side]]);
        preview_.parts[0x71+side]=part;preview_.parts[0x69+side]=part;}
    previewPending_=true;previewSeconds_=0;Publish();
}
void NativeMenuNumbers::Stage(bool remove){
    if(remove){preview_=original_;for(unsigned slot:Slots)preview_.parts[slot]=-1;digit_={-1,-1};Publish();}
    else if(digit_[0]<0||digit_[1]<0||!Available(variants_[0][digit_[0]])||!Available(variants_[1][digit_[1]]))return;
    cartParts_={preview_.parts[0x71],preview_.parts[0x72]};
    stageRequested_=true;Publish();
    if(remove){previewPending_=true;previewSeconds_=0;}
}
std::uint32_t NativeMenuNumbers::ButtonGuid(std::uint32_t hit)const {
    if(!package_)return 0;
    for(unsigned hash:{Left,Right})if(const auto* object=package_->FindHash(hash);object&&object->guid==hit)return hit;
    constexpr unsigned buttons[]{0xc0a32823u,0x73dcb662u,0x18a4384fu,0xd6463100u,0xafc82772u};
    return NativeButtonGuid(*package_,hit,buttons);
}
bool NativeMenuNumbers::HandleMessage(MainMenuEvent event){
    if(!package_)return false;
    if(event.message==0xc98356bau||event.message==0x0c407210u){
        const auto guid=ButtonGuid(unsigned(event.first));
        if(const auto* object=package_->FindGuid(guid)){
            if(object->hash==Left||object->hash==Right){side_=object->hash==Right;Publish();return true;}
            if(event.message==0x0c407210u){
                if(object->hash==0xc0a32823u)event={0x911ab364u};
                else if(object->hash==0x18a4384fu)event={0xc519bfbfu};
                else if(object->hash==0xd6463100u)event={0xb5af2461u};
                else if(object->hash==0xafc82772u)event={0xc519bfc3u};
            }
        }
    }
    switch(event.message){
    case 0x9120409eu:case 0xb5971bf1u:
        side_=!side_;Publish();
        // Numbers.fng relays the direction and then the common navigation sound.
        events_.push_back({event.message==0x9120409eu?0x48122792u:0x4ac5e165u});return true;
    case 0x72619778u:Change(1);events_.push_back({0xb205316cu});return true;
    case 0x911c0a4bu:Change(-1);events_.push_back({0x480df13fu});return true;
    case 0x0c407210u:case 0x406415e3u:case 0x91dfdf84u:Stage(false);return true;
    case 0xc519bfc3u:Stage(true);return true;
    case 0xb5af2461u:transition_={"ShoppingCart.fng"};return true;
    case 0xc519bfbfu:transition_={"Showcase.fng"};return true;
    case 0x911ab364u:transition_={"CustomizeCategory.fng"};return true;
    default:return false;
    }
}
void NativeMenuNumbers::Update(float seconds){previewSeconds_+=std::max(seconds,0.f);}
const NativePlayerCar* NativeMenuNumbers::TakePreview(){
    if(!previewPending_||previewSeconds_<.3f)return nullptr;
    previewPending_=false;return &preview_;
}
}
