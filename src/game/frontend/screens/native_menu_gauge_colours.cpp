#include "game/frontend/screens/native_menu_gauge_colours.h"
#include "game/frontend/garage/native_gauge_art.h"
#include "game/frontend/garage/native_part_availability.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/screens/native_quit_dialog.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/attrib/images/native_driving_attributes.h"
#include <algorithm>
#include <bit>
#include <cstring>

namespace nfs::frontend::native {
namespace {
unsigned Hash(std::string_view value){return NativePackageRegistry::NameHash(value);}
// HudColourSelectionScreen::Setup7BDA00 orders needle, numbers, fill.
constexpr unsigned slots[]{134,135,133};
constexpr unsigned icons[]{0x70f56628,0xbf6682c9,0xcc9e1ce4};
constexpr unsigned captions[]{0xe18ddce1,0xe18ddce0,0xe18ddcdf};
void Packed(NativeObject& object,unsigned colour) {
    if(object.slots.size()<4)return;
    object.slots[0]=colour&255;object.slots[1]=(colour>>8)&255;
    object.slots[2]=(colour>>16)&255;object.slots[3]=colour>>24;
    object.flags|=0x02400000u;
}
void Label(NativePackage& package,unsigned hash,unsigned language) {
    auto* root=package.FindHash(hash);if(!root)return;
    const auto walk=[&](auto&& self,NativeObject& object)->void {
        if(object.kind==2){object.text.clear();object.textHash=language;object.flags=(object.flags&~2u)|0x00400000u;}
        for(auto child:object.children)self(self,package.Objects()[child]);
    };walk(walk,*root);
}
}
bool NativeMenuGaugeColours::BindPackage(NativePackage& package,const NativeTextResources& text,
        const std::filesystem::path& root,const NativePlayerCar& selected,const NativePlayerCar& installed,std::string& error) {
    if(package.Name()!="CustomHUDColor.fng"){error="gauge colours require CustomHUDColor.fng";return false;}
    if(root_!=root){if(!resolver_.Load(root,error))return false;root_=root;}
    package_=&package;text_=&text;selected_=preview_=selected;
    if(selected.parts[132]!=installed.parts[132])for(unsigned slot=133;slot<=135;++slot)preview_.parts[slot]=-1;
    colourCells_=0;
    while(package.FindHash(Hash("COLOR_"+std::to_string(colourCells_+1))))++colourCells_;
    if(!colourCells_ || !package.FindHash(0xb893252au)){error="gauge colour palette is missing its original widgets";return false;}
    for(unsigned channel=0;channel<3;++channel) {
        palettes_[channel]=resolver_.Available(selected.modelName,slots[channel]);
        if(palettes_[channel].empty() || palettes_[channel].size()>colourCells_) {
            error="gauge colour catalog exceeds its authored palette";return false;
        }
        const auto found=std::find(palettes_[channel].begin(),palettes_[channel].end(),int(preview_.parts[slots[channel]]));
        selections_[channel]=found==palettes_[channel].end()?0:unsigned(found-palettes_[channel].begin());
    }
    attrib::NativeDrivingAttributes attributes;
    if(!attributes.Load(root,selected.physicsKey,error) ||
       (selected.hasUpgradePackage && !attributes.ApplyUpgradeLevels(selected.upgrades,error)))return false;
    const auto& engine=attributes.Record(attrib::ReferenceKey::Engine).bytes;
    if(engine.size()<0x5c){error="gauge colour preview requires the engine redline";return false;}
    float redline=0;std::memcpy(&redline,engine.data()+0x58,4);
    rpmCeiling_=redline>9500?10000:redline>8500?9000:redline>7500?8000:7000;
    std::array<MainMenuOption,3> choices;
    for(unsigned i=0;i<3;++i)choices[i]={icons[i],captions[i],slots[i]};
    if(!menu_.BindCatalogue(package,choices,0xb1b0e8afu,error))return false;
    channel_=0;previewPending_=true;stageRequested_=false;transition_={};events_={{0x1a7240f3u}};
    Publish();return true;
}
unsigned NativeMenuGaugeColours::Colour(int part,unsigned fallback)const {
    if(part<0)return fallback;
    const unsigned red=resolver_.TaggedValue(part,Hash("RED"))&255;
    const unsigned green=resolver_.TaggedValue(part,Hash("GREEN"))&255;
    const unsigned blue=resolver_.TaggedValue(part,Hash("BLUE"))&255;
    return 0xff000000u|(red<<16)|(green<<8)|blue;
}
void NativeMenuGaugeColours::Publish() {
    if(!package_)return;
    Label(*package_,0xb71b576du,0xb1b0e8afu);
    const auto& palette=palettes_[channel_];
    for(unsigned i=0;i<colourCells_;++i) {
        auto* cell=package_->FindHash(Hash("COLOR_"+std::to_string(i+1)));
        package_->SetTreeVisible(cell->hash,i<palette.size());
        if(i>=palette.size())continue;
        const unsigned script=i==selections_[channel_]?0x249db7b7u:0x7ab5521au;
        if(cell->currentScriptHash!=script)cell->SelectScript(script);
        Packed(*cell,Colour(palette[i],0xffffffffu));
    }
    if(auto* cell=package_->FindHash(Hash("COLOR_"+std::to_string(selections_[channel_]+1))))
        if(auto* marker=package_->FindHash(0xb893252au);marker&&marker->slots.size()>=9) {
            // PlaceSelectionMarker adds the authored (+69,+56).
            marker->slots[7]=std::bit_cast<unsigned>(cell->FloatAt(0x1c)+69.f);
            marker->slots[8]=std::bit_cast<unsigned>(cell->FloatAt(0x20)+56.f);
            package_->SetTreeVisible(marker->hash,true);
        }
    unsigned colours[]{Colour(preview_.parts[133],0xffffc373u),Colour(preview_.parts[134],0xffffae40u),Colour(preview_.parts[135],0xffffffffu)};
    colours[slots[channel_]-133]=Colour(palette[selections_[channel_]],colours[slots[channel_]-133]);
    for(const auto binding:{std::pair{0x05d19f25u,0u},std::pair{0xd312f0cbu,1u},std::pair{0x8fe2a217u,1u},
                           std::pair{0xc0721eb9u,2u},std::pair{0xc62ad685u,2u},std::pair{0xb8f1f802u,2u}})
        if(auto* object=package_->FindHash(binding.first))Packed(*object,colours[binding.second]);
    for(unsigned hash:{0x4170d8ecu,0xafc826acu,0x01bcf42bu}) {
        package_->SetTreeVisible(hash,true);
        if(auto* button=package_->FindHash(hash);button&&button->currentScriptHash!=0x5079c8f8u)button->SelectScript(0x5079c8f8u);
    }
    for(unsigned hash:{0x8d1559a4u,0xcffb7033u,0xf2492598u,0x24c6bfadu,0xea903012u})package_->SetTreeVisible(hash,false);
}
bool NativeMenuGaugeColours::PrepareResources(render::TextureArchive& textures,void* device,std::string& error) {
    if(!package_)return true;
    const unsigned style=resolver_.TaggedValue(preview_.parts[132],Hash("HUDINDEX"));NativeGaugeArt art;
    if(!PrepareNativeGaugeArt(root_,style,rpmCeiling_,textures,device,art,error))return false;
    package_->SetTreeVisible(0xdee8632bu,true);
    if(auto* group=package_->FindHash(0xdee8632bu);group&&group->currentScriptHash!=0x5079c8f8u)group->SelectScript(0x5079c8f8u);
    for(const auto binding:{std::pair{0xc0721eb9u,art.lines},std::pair{0x05d19f25u,art.fill},std::pair{0xd312f0cbu,art.needle}})
        if(auto* object=package_->FindHash(binding.first))object->resourceHash=binding.second;
    package_->SetTreeVisible(0xc5d551b7u,false);Publish();return true;
}
void NativeMenuGaugeColours::SelectColour(unsigned index) {
    if(index>=palettes_[channel_].size())return;
    selections_[channel_]=index;preview_.parts[slots[channel_]]=std::int16_t(palettes_[channel_][index]);
    previewPending_=true;Publish();
}
void NativeMenuGaugeColours::Update(float seconds) {
    menu_.Update(seconds);
    for(const auto& event:menu_.PendingEvents())events_.push_back(event);
    menu_.ClearEvents();Publish();
}
std::uint32_t NativeMenuGaugeColours::ButtonGuid(std::uint32_t hit)const {
    if(!package_)return 0;
    std::vector<unsigned> hashes{0x4170d8ecu,0xafc826acu,0x01bcf42bu};
    for(unsigned i=0;i<colourCells_;++i)hashes.push_back(Hash("COLOR_"+std::to_string(i+1)));
    for(const auto& option:menu_.Options())if(const auto* object=package_->FindGuid(option.objectGuid))hashes.push_back(object->hash);
    return NativeButtonGuid(*package_,hit,hashes);
}
bool NativeMenuGaugeColours::HandleMessage(MainMenuEvent event) {
    if(!package_)return false;
    if((event.message==0xc98356bau || event.message==0x0c407210u) && event.first) {
        const auto guid=ButtonGuid(unsigned(event.first));
        if(const auto* button=package_->FindGuid(guid)) {
            // Clicking an IconScrollerMenu image selects its channel. It is
            // separate from accepting the current colour with the OK button.
            for(const auto& option:menu_.Options())if(option.objectGuid==guid) {
                const auto old=menu_.SelectedIndex();
                menu_.HandleMessage({0xc98356bau,guid});
                if(old!=menu_.SelectedIndex()) {
                    preview_.parts[slots[channel_]]=std::int16_t(palettes_[channel_][selections_[channel_]]);
                    channel_=unsigned(menu_.SelectedIndex());Publish();
                }
                return true;
            }
            if(event.message==0x0c407210u && button->hash==0x4170d8ecu)event.message=0x911ab364u;
            else if(event.message==0x0c407210u && button->hash==0x01bcf42bu)event.message=0xb5af2461u;
            else for(unsigned i=0;i<palettes_[channel_].size();++i)
                if(button->hash==Hash("COLOR_"+std::to_string(i+1))){SelectColour(i);return true;}
        }
    }
    if(event.message==0x911ab364u){transition_={"CustomHUD.fng"};return true;}
    if(event.message==0xb5af2461u){transition_={"ShoppingCart.fng"};return true;}
    if(event.message==0x0c407210u || event.message==0x406415e3u) {
        SelectColour(selections_[channel_]);
        for(unsigned slot=132;slot<=135;++slot)
            if(!NativeCustomPartAvailable(profile_,resolver_,slot,preview_.parts[slot]))return true;
        stageRequested_=true;transition_={"CustomHUD.fng"};return true;
    }
    if(event.message==0x911c0a4bu || event.message==0x72619778u) {
        const auto count=unsigned(palettes_[channel_].size());
        const auto before=selections_[channel_];
        SelectColour((before+(event.message==0x911c0a4bu?1:count-1))%count);
        if(before!=selections_[channel_])events_.push_back({event.message==0x911c0a4bu?0x480df13fu:0xb205316cu});
        return true;
    }
    const auto old=menu_.SelectedIndex();const bool handled=menu_.HandleMessage(event);
    if(old!=menu_.SelectedIndex()) {
        preview_.parts[slots[channel_]]=std::int16_t(palettes_[channel_][selections_[channel_]]);
        channel_=unsigned(menu_.SelectedIndex());Publish();
        // CustomHUDColor.fng emits one common sound after a valid direction.
        if(event.message==0x9120409eu || event.message==0xb5971bf1u)
            events_.push_back({event.message==0x9120409eu?0x48122792u:0x4ac5e165u});
    }
    return handled;
}
}
