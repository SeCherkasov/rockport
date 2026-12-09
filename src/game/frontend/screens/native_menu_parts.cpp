#include "game/frontend/screens/native_menu_parts.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/screens/native_quit_dialog.h"
#include "game/frontend/garage/native_part_availability.h"
#include "game/frontend/garage/native_gauge_art.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/render/resources/texture_archive.h"
#include "core/log.h"
#include <algorithm>
#include <cstdio>
#include <limits>
#include <cstring>

namespace nfs::frontend::native {
namespace {
unsigned Hash(std::string_view name){return NativePackageRegistry::NameHash(name);}
struct PartCategory {unsigned id,slot,title,icon;const char* caption;};
// CustomizeSub::BuildCategory801/803 and CustomizeHudParts::FillOptions.
constexpr PartCategory categories[]{
    {0x101,23,0x6134c218,0x028c24f6,"PARTS_BODYKITS"},
    {0x102,44,0x94e73021,0xbb034ea6,"PARTS_SPOILERS"},
    {0x702,66,0xf868eb0b,0x0294d2a3,nullptr},{0x703,66,0xf868eb0b,0x0294d2a3,nullptr},
    {0x704,66,0xf868eb0b,0x0294d2a3,nullptr},{0x705,66,0xf868eb0b,0x0294d2a3,nullptr},
    {0x706,66,0xf868eb0b,0x0294d2a3,nullptr},{0x707,66,0xf868eb0b,0x0294d2a3,nullptr},
    {0x708,66,0xf868eb0b,0x0294d2a3,nullptr},{0x709,66,0xf868eb0b,0x0294d2a3,nullptr},
    {0x70a,66,0xf868eb0b,0x0294d2a3,nullptr},{0x70b,66,0xf868eb0b,0x0294d2a3,nullptr},
    {0x104,63,0x04d4a88d,0x028f7092,"PARTS_HOODS"},
    {0x105,62,0x61e8f83c,0x79165861,"PARTS_ROOFSCOOPS"},
    {0x304,131,0xd32729a6,0x3f23165c,"VISUAL_WINDOWTINT"},
    {0x307,132,0x78980a6b,0x028f88bc,"VISUAL_HUDS"},
    {0x401,77,0x04010401,0x21f3d114,nullptr},
    {0x402,77,0xd9228fc6,0xf8148554,"VISUAL_VINYLS"},
    {0x403,77,0x1e8d885f,0x192d84da,"VISUAL_VINYLS"},
    {0x404,77,0x1c619fd8,0xf7352706,"VISUAL_VINYLS"},
    {0x405,77,0x9c1b8935,0x1223cc89,"VISUAL_VINYLS"},
    {0x406,77,0x7956f7b0,0xbc44bbcb,"VISUAL_VINYLS"},
    {0x407,77,0x2d5bff0f,0x694ca0ca,"VISUAL_VINYLS"},
    {0x408,77,0x209a9158,0x1b3a8dd3,"VISUAL_VINYLS"},
    {0x409,77,0xcd057d21,0x1ba508fc,"VISUAL_VINYLS"},
};
const PartCategory* FindCategory(unsigned id){for(const auto& value:categories)if(value.id==id)return &value;return nullptr;}
void Label(NativePackage& package,unsigned hash,unsigned language,std::u16string_view value={}) {
    auto* root=package.FindHash(hash);if(!root)return;
    const auto walk=[&](auto&& self,NativeObject& object)->void {
        if(object.kind==2){object.textHash=language;object.text=value;object.flags=(object.flags&~2u)|0x00400000u;}
        for(auto child:object.children)self(self,package.Objects()[child]);
    };walk(walk,*root);
}
}
bool NativeMenuParts::Supports(unsigned category){return FindCategory(category)!=nullptr;}
std::string_view NativeMenuParts::Destination(unsigned category) {
    if(!Supports(category))return {};
    if(category==0x102)return "Spoilers.fng";
    if(category>=0x702 && category<=0x70b)return "Rims.fng";
    if(category==0x307)return "CustomHUD.fng";
    return "CustomizeParts.fng";
}
unsigned NativeMenuParts::RimBrand(unsigned category) {
    // RimSelectionScreen::CategoryFilter7A6E50, independent of installed art.
    constexpr unsigned brands[]{0x352d08d1u,0x9136u,0x9536u,0x02b77febu,0x0324ac97u,
        0x48e25793u,0xdd544a02u,0x648u,0x1e6a3bu,0x1c386bu};
    return category>=0x702 && category<=0x70b?brands[category-0x702]:0;
}
unsigned NativeMenuParts::SlotTitle(unsigned slot) {
    if(slot==67)return 0xf868eb0b;
    if(slot==77)return 0xbfa52c55;
    for(const auto& category:categories)if(category.slot==slot)return category.title;
    return 0;
}
bool NativeMenuParts::BindPackage(NativePackage& package,const NativeTextResources& text,
        const std::filesystem::path& root,const NativePlayerCar& car,unsigned category,std::string& error) {
    const auto* spec=FindCategory(category);
    if(!spec){error="unsupported native parts category";return false;}
    return BindSlot(package,text,root,car,category,spec->slot,spec->title,spec->icon,error);
}
bool NativeMenuParts::BindSlot(NativePackage& package,const NativeTextResources& text,
        const std::filesystem::path& root,const NativePlayerCar& car,unsigned category,unsigned slot,
        unsigned title,unsigned icon,std::string& error,std::span<const int> candidates) {
    if(slot>=car.parts.size()){error="native parts slot is outside RideInfo";return false;}
    if(root_!=root){if(!resolver_.Load(root,error))return false;root_=root;}
    package_=&package;text_=&text;original_=preview_=car;category_=category;slot_=slot;title_=title;icon_=icon;
    const auto showcasePart=std::exchange(showcasePart_,std::nullopt);
    rimsActive_=category>=0x702 && category<=0x70b;
    spoilersActive_=category==0x102u;
    parts_=resolver_.Available(car.modelName,slot);
    if(rimsActive_) {
        const auto bounds=resolver_.WheelDiameterRange(car.modelName);
        rimMinimum_=bounds.first;rimMaximum_=bounds.second;
        if(rimMinimum_<=0 || rimMaximum_<rimMinimum_){error="car has invalid authored rim diameter bounds";return false;}
        rimDiameter_=static_cast<std::int8_t>(resolver_.TaggedValue(showcasePart.value_or(car.parts[66]),0xeb0101e2u));
        if(!rimDiameter_)rimDiameter_=rimMinimum_;
        variantParts_=parts_;
        std::erase_if(variantParts_,[&](int part){return resolver_.TaggedValue(part,0xebb03e66u)!=RimBrand(category);});
        std::erase_if(parts_,[&](int part){return resolver_.TaggedValue(part,0xebb03e66u)!=RimBrand(category) ||
            static_cast<std::int8_t>(resolver_.TaggedValue(part,0xeb0101e2u))!=rimDiameter_;});
    }
    if(spoilersActive_) {
        spoilerStyle_=resolver_.Category(showcasePart.value_or(car.parts[44]));
        if(spoilerStyle_>=4)spoilerStyle_=0;
        variantParts_=parts_;
        std::erase_if(parts_,[&](int part){const auto style=resolver_.Category(part);return style!=4&&style!=spoilerStyle_;});
    }
    if(!candidates.empty()) {
        std::erase_if(parts_,[&](int part){return std::find(candidates.begin(),candidates.end(),part)==candidates.end();});
        if(std::find(candidates.begin(),candidates.end(),-1)!=candidates.end())parts_.insert(parts_.begin(),-1);
    }
    if(category>=0x402 && category<=0x409)
        std::erase_if(parts_,[&](int part){return resolver_.Category(part)!=category-0x402;});
    if(category==0x401)parts_={-1};
    if(category==0x307) {
        gaugeReady_=false;
        attrib::NativeDrivingAttributes attributes;
        if(!attributes.Load(root,car.physicsKey,error))return false;
        if(car.hasUpgradePackage && !attributes.ApplyUpgradeLevels(car.upgrades,error))return false;
        const auto& engine=attributes.Record(attrib::ReferenceKey::Engine).bytes;
        if(engine.size()<0x5c){error="custom gauges require the actual engine redline";return false;}
        float redline=0;std::memcpy(&redline,engine.data()+0x58,4);
        rpmCeiling_=redline>9500?10000:redline>8500?9000:redline>7500?8000:7000;
    }
    if(parts_.empty() && !rimsActive_ && !spoilersActive_){error="selected car has no authored parts in this category";return false;}
    if(std::any_of(parts_.begin(),parts_.end(),[](int part){return part>std::numeric_limits<std::int16_t>::max();})) {
        error="part catalog index exceeds the serialized signed word";return false;
    }
    const auto installed=std::find(parts_.begin(),parts_.end(),showcasePart.value_or(car.parts[slot]));
    selected_=installed==parts_.end()?0:unsigned(installed-parts_.begin());
    unsigned templates=0;
    while(package.FindHash(Hash("option_"+std::to_string(templates+1))))++templates;
    if(templates<5 || !package.FindHash(Hash("OPTION_MASTER"))) {
        error="parts package is missing its authored scroller window";return false;
    }
    capacity_=templates-4;first_=selected_>capacity_/2?selected_-capacity_/2:0;
    previewSeconds_=0;previewPending_=true;stageRequested_=false;transition_={};events_={{0x1a7240f3u}};
    if(!BindWindow(error))return false;
    Publish();return true;
}
bool NativeMenuParts::RebuildPartVariants(std::string& error) {
    const unsigned position=selected_;
    parts_=variantParts_;
    if(rimsActive_)std::erase_if(parts_,[&](int part){return static_cast<std::int8_t>(resolver_.TaggedValue(part,0xeb0101e2u))!=rimDiameter_;});
    if(spoilersActive_)std::erase_if(parts_,[&](int part){const auto style=resolver_.Category(part);return style!=4&&style!=spoilerStyle_;});
    selected_=parts_.empty()?0:std::min(position,unsigned(parts_.size()-1));
    first_=selected_>capacity_/2?selected_-capacity_/2:0;
    preview_=original_;previewSeconds_=0;previewPending_=!parts_.empty();
    if(!BindWindow(error))return false;
    Publish();return true;
}
void NativeMenuParts::StepRimDiameter(int direction) {
    int next=rimDiameter_+direction;
    if(next<rimMinimum_)next=rimMaximum_;
    else if(next>rimMaximum_)next=rimMinimum_;
    if(next==rimDiameter_)return;
    rimDiameter_=next;
    std::string error;if(!RebuildPartVariants(error))LogError("Native rims rebuild failed: %s",error.c_str());
}
void NativeMenuParts::StepSpoilerStyle(int direction) {
    // PartStyleSelectionScreen::StepStyle wraps the four authored styles.
    spoilerStyle_=(spoilerStyle_+unsigned(direction<0?3:1))%4;
    std::string error;if(!RebuildPartVariants(error))LogError("Native spoilers rebuild failed: %s",error.c_str());
}
bool NativeMenuParts::PrepareResources(render::TextureArchive& textures,void* device,std::string& error) {
    if(category_!=0x307 || !package_ || parts_.empty())return true;
    const unsigned hud=resolver_.TaggedValue(parts_[selected_],Hash("HUDINDEX"));
    NativeGaugeArt art;
    if(!PrepareNativeGaugeArt(root_,hud,rpmCeiling_,textures,device,art,error))return false;
    package_->SetTreeVisible(0xdee8632bu,true);
    if(auto* group=package_->FindHash(0xdee8632bu);group&&group->currentScriptHash!=0x5079c8f8u)group->SelectScript(0x5079c8f8u);
    for(const auto binding:{std::pair{0xc0721eb9u,art.lines},std::pair{0x05d19f25u,art.fill},std::pair{0xd312f0cbu,art.needle}})
        if(auto* object=package_->FindHash(binding.first))object->resourceHash=binding.second;
    // The static preview uses the original normal gauge. The optional
    // boost gauge waits for the matching induction-specific preview owner.
    package_->SetTreeVisible(0xc5d551b7u,false);
    if(!gaugeReady_){events_.push_back({0x8cb81f09u});gaugeReady_=true;}
    return true;
}
bool NativeMenuParts::BindWindow(std::string& error) {
    if(parts_.empty()) {
        menu_.ClearEvents();
        package_->SetTreeVisible(Hash("OPTION_MASTER"),false);
        for(unsigned i=1;auto* image=package_->FindHash(Hash("option_"+std::to_string(i)));++i)image->flags|=0x02400001u;
        return rimsActive_||spoilersActive_;
    }
    first_=std::min(first_,unsigned(parts_.size())>capacity_?unsigned(parts_.size())-capacity_:0);
    const unsigned count=std::min(capacity_,unsigned(parts_.size())-first_);
    std::vector<MainMenuOption> choices;
    for(unsigned i=0;i<count;++i) {
        const int part=parts_[first_+i];
        const unsigned icon=part<0?0x21f3d114u:spoilersActive_&&resolver_.TaggedValue(part,Hash("CARBONFIBRE"))?
            0x4d1c18bau:icon_?icon_:resolver_.TaggedValue(part,Hash("NAME"));
        choices.push_back({icon,title_,first_+i,0,false,!NativeCustomPartAvailable(profile_,resolver_,slot_,part)});
    }
    return menu_.BindCatalogue(*package_,choices,title_,error,selected_-first_);
}
void NativeMenuParts::Select(unsigned index) {
    if(index>=parts_.size() || index==selected_)return;
    selected_=index;previewSeconds_=0;previewPending_=true;
    if(selected_<first_ || selected_>=first_+capacity_) {
        first_=selected_<first_?selected_:selected_+1-capacity_;
        std::string error;
        if(!BindWindow(error))LogError("Native parts scroll failed: %s",error.c_str());
    } else if(selected_-first_<menu_.Options().size())
        menu_.HandleMessage({0xc98356bau,menu_.Options()[selected_-first_].objectGuid});
    Publish();
}
void NativeMenuParts::Publish() {
    if(!package_)return;
    Label(*package_,0xb71b576du,title_);
    // HeatMeterPanel::PublishRecordState7A6A40 publishes the logical position
    // and total after scrolling, replacing the FNG author's placeholder 20/20.
    for(const auto entry:{std::pair{0x6f25a248u,parts_.empty()?0u:selected_+1},
                          std::pair{0xb2037bdcu,unsigned(parts_.size())}}) {
        const auto number=std::to_string(entry.second);
        Label(*package_,entry.first,~0u,std::u16string(number.begin(),number.end()));
    }
    if(rimsActive_) {
        const auto value=std::to_string(rimDiameter_)+"\"";
        Label(*package_,0xe6782841u,~0u,std::u16string(value.begin(),value.end()));
        for(unsigned key:{0x091c4a50u,0x2d145be3u})package_->SetTreeVisible(key,true);
    }
    if(spoilersActive_) {
        constexpr unsigned labels[]{0x01f0e2b2u,0x0205b328u,0x09912746u,0x0e7416fcu};
        Label(*package_,0x78008599u,labels[spoilerStyle_]);
        for(unsigned key:{0x091c4a50u,0x2d145be3u})package_->SetTreeVisible(key,true);
    }
    if(parts_.empty()) {
        for(unsigned key:{0x5e7b09c9u,0x8d1559a4u,0xf2492598u,0x73dcb662u})package_->SetTreeVisible(key,false);
        package_->SetTreeVisible(0xc0a32823u,true);return;
    }
    package_->SetTreeVisible(0x5e7b09c9u,true);
    // Part captions use the original category/level localization schema.
    const auto* spec=FindCategory(category_);
    const int part=parts_[selected_];const unsigned level=resolver_.AttachmentLevel(part);
    if(category_>=0x402u && category_<=0x409u)
        Label(*package_,0xb94139f4u,resolver_.TaggedValue(part,0x6212682bu)?0x8098a54cu:0x649f4a65u);
    unsigned caption=resolver_.TaggedValue(part,Hash("LANGUAGEHASH"));
    if(!caption && spec && spec->caption && level) {
        char key[96];std::snprintf(key,sizeof(key),"CUSTOMIZATION_%s_%u",spec->caption,level);
        const unsigned hash=Hash(key);if(text_->LookupExact(hash))caption=hash;
    }
    if(!caption)caption=part<0?0x04010401u:title_;
    Label(*package_,0x5e7b09c9u,caption);
    if(rimsActive_ || (spoilersActive_&&!resolver_.HasTaggedValue(part,Hash("LANGUAGEHASH")))) {
        auto name=std::string(resolver_.PartName(part));
        // PublishPartLabels7B26E0 strips the seven-byte size suffix.
        if(rimsActive_&&name.size()>=7)name.resize(name.size()-7);
        std::vector<unsigned short> wide(name.size()*2+1);text_->Widen(name.c_str(),wide);
        Label(*package_,0x5e7b09c9u,~0u,{reinterpret_cast<const char16_t*>(wide.data()),std::size_t(std::find(wide.begin(),wide.end(),0)-wide.begin())});
    }
    if(slot_==66 && !rimsActive_) {
        const int diameter=static_cast<signed char>(resolver_.TaggedValue(part,0xeb0101e2u));
        if(diameter){const auto value=std::to_string(diameter);Label(*package_,0xe6782841u,~0u,std::u16string(value.begin(),value.end()));}
    }
    // MyCars uses the existing browser without career prices or heat costs.
    for(unsigned hash:{0x8d1559a4u,0xcffb7033u,0xf2492598u,0x24c6bfadu,0xea903012u})package_->SetTreeVisible(hash,false);
    for(unsigned hash:{0xc0a32823u,0x73dcb662u,0xd6463100u,0x4170d8cbu,0x01bcf3e9u}) {
        package_->SetTreeVisible(hash,true);
        if(auto* button=package_->FindHash(hash);button&&button->currentScriptHash!=0x5079c8f8u)button->SelectScript(0x5079c8f8u);
    }
    if(category_!=0x307 && package_->FindHash(0x18a4384fu))
        package_->SetTreeVisible(0x18a4384fu,true);
    if(auto* icon=package_->FindHash(0xd0582febu)) {
        icon->resourceHash=0x696ae039u;
        package_->SetTreeVisible(icon->hash,part==original_.parts[slot_]);
    }
}
void NativeMenuParts::Update(float seconds) {
    previewSeconds_+=std::max(0.f,seconds);if(!parts_.empty())menu_.Update(seconds);
    for(const auto& event:menu_.PendingEvents())events_.push_back(event);
    menu_.ClearEvents();Publish();
}
const NativePlayerCar* NativeMenuParts::TakePreview() {
    if(!previewPending_ || previewSeconds_<.3f || parts_.empty())return nullptr;
    previewPending_=false;preview_=original_;preview_.parts[slot_]=std::int16_t(parts_[selected_]);
    if(slot_==66)preview_.parts[67]=preview_.parts[66];
    if(category_==0x401)for(unsigned slot=79;slot<=82;++slot)preview_.parts[slot]=-1;
    return &preview_;
}
std::uint32_t NativeMenuParts::ButtonGuid(std::uint32_t hit)const {
    if(!package_)return 0;
    std::vector<unsigned> hashes{0xc0a32823u,0x73dcb662u,0xd6463100u,0x18a4384fu,0x4170d8cbu,0x01bcf3e9u};
    if(rimsActive_||spoilersActive_){hashes.push_back(0x091c4a50u);hashes.push_back(0x2d145be3u);}
    for(const auto& option:menu_.Options())if(const auto* object=package_->FindGuid(option.objectGuid))hashes.push_back(object->hash);
    return NativeButtonGuid(*package_,hit,hashes);
}
bool NativeMenuParts::HandleMessage(MainMenuEvent event) {
    if(!package_)return false;
    if(event.message==0x0c407210u && event.first) {
        if(const auto* button=package_->FindGuid(ButtonGuid(unsigned(event.first)))) {
            if(button->hash==0xc0a32823u || button->hash==0x4170d8cbu)event.message=0x911ab364u;
            else if(button->hash==0x18a4384fu)event.message=0xc519bfbfu;
            else if(button->hash==0xd6463100u || button->hash==0x01bcf3e9u)event.message=0xb5af2461u;
            else if((rimsActive_||spoilersActive_) && button->hash==0x091c4a50u)event.message=0x5073ef13u;
            else if((rimsActive_||spoilersActive_) && button->hash==0x2d145be3u)event.message=0xd9feec59u;
            else if(button->hash!=0x73dcb662u) {
                for(unsigned i=0;i<menu_.Options().size();++i)
                    if(menu_.Options()[i].objectGuid==button->guid){Select(first_+i);break;}
            }
        }
    }
    if(rimsActive_ && (event.message==0x5073ef13u||event.message==0xd9feec59u)){StepRimDiameter(event.message==0x5073ef13u?-1:1);return true;}
    if(spoilersActive_ && (event.message==0x5073ef13u||event.message==0xd9feec59u)){StepSpoilerStyle(event.message==0x5073ef13u?-1:1);return true;}
    if(event.message==0x911ab364u){transition_={(category_>=0x401 && category_<=0x409)||rimsActive_?"CustomizeGenericTop.fng":"CustomizeCategory.fng"};return true;}
    if(event.message==0xc519bfbfu && category_!=0x307 && !parts_.empty()){
        // CustomizationPartsScreen 7B7080 retains the highlighted item across Showcase.
        showcasePart_=parts_[selected_];previewSeconds_=.3f;previewPending_=true;
        transition_={"Showcase.fng"};return true;
    }
    if(event.message==0xb5af2461u){transition_={"ShoppingCart.fng"};return true;}
    if(event.message==0x0c407210u || event.message==0x406415e3u) {
        if(parts_.empty())return true;
        if(!NativeCustomPartAvailable(profile_,resolver_,slot_,parts_[selected_]))return true;
        previewSeconds_=.3f;previewPending_=true;TakePreview();previewPending_=true;
        if(category_==0x307){transition_={"CustomHUDColor.fng"};return true;}
        // HandleShowcaseList7B7380 opens Paint only for editable vinyls.
        // The palette owns their later cart publication.
        if(category_>=0x402u && category_<=0x409u && resolver_.TaggedValue(parts_[selected_],0x6212682bu)) {
            transition_={"Paint.fng"};return true;
        }
        stageRequested_=true;Publish();return true;
    }
    if(parts_.empty())return false;
    if(event.message==0x9120409eu){if(selected_)Select(selected_-1);return true;}
    if(event.message==0xb5971bf1u){if(selected_+1<parts_.size())Select(selected_+1);return true;}
    const auto old=menu_.SelectedIndex();const bool handled=menu_.HandleMessage(event);
    if(old!=menu_.SelectedIndex())Select(first_+unsigned(menu_.SelectedIndex()));
    return handled;
}
}
