#include "game/frontend/screens/native_menu_paint.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/garage/native_part_availability.h"
#include "game/frontend/screens/native_visual_decal_catalog.h"
#include <algorithm>
#include <bit>
#include <cstring>
#include <utility>
namespace nfs::frontend::native {
namespace {
constexpr unsigned Brands[]{0x02daab07u,0x03437a52u,0x03797533u};
constexpr unsigned Titles[]{0xb6763cdeu,0x452b5481u,0xb715070au};
// PerformanceUpgradeScreen::SelectUpgradeKind, called by Setup 7B8F10.
constexpr unsigned UpgradeKinds[]{4,3,2,6,0,1,5};
constexpr unsigned UpgradeTitles[]{0x05aa9137u,0x91997ee8u,0x6e101aa7u,0x29aa74bau,0x9853d9a6u,0xbb6812bbu,0x4ce19aa4u};
unsigned Hash(std::string_view value){return NativePackageRegistry::NameHash(value);}
unsigned CoupledPartGroup(unsigned slot) {
    if(slot==66||slot==67)return 1;
    if(slot==105||slot==106||slot==113||slot==114)return 2;
    if(slot==77||(slot>=79&&slot<=82))return 3;
    return 0;
}
void Visible(NativeObject& o,bool show){o.flags=(o.flags&~1u)|(show?0u:1u)|0x02400000u;}
void Number(NativePackage& p,unsigned hash,unsigned value){const auto string=std::to_string(value);if(auto* root=p.FindHash(hash)){const auto walk=[&](auto&& self,NativeObject& o)->void{if(o.kind==2){o.textHash=0xffffffffu;o.text.assign(string.begin(),string.end());o.flags=(o.flags&~2u)|0x00400000u;}for(auto child:o.children)self(self,p.Objects()[child]);};walk(walk,*root);}}
}
std::string_view NativeMenuPaint::Destination(std::string_view package,unsigned category,unsigned action){
    // BuildCategory803 7BC210 -> CustomizeMainOption::React 7AA020.
    if(package=="CustomizeMain.fng")return "CustomizeCategory.fng";
    if(package=="CustomizeCategory.fng" && category==0x802u && action>=0x201u && action<=0x207u)return "CustomizePerformance.fng";
    return package=="CustomizeCategory.fng" && category==0x803u && (action==0x301u||action==0x303u)?"Paint.fng":std::string_view{};
}
bool NativeMenuPaint::BindPackage(NativePackage& package,const NativeTextResources& text,
        const std::filesystem::path& root,const NativePlayerCar& car,std::string& error,unsigned language){
    if(package.Name()=="CustomizePerformance.fng")return BindPerformance(package,text,root,car,error);
    if(package.Hash()!=Hash("Paint.fng")){error="body paint requires Paint.fng";return false;}
    for(unsigned i=1;i<=80;++i)if(!package.FindHash(Hash("COLOR_"+std::to_string(i)))){error="Paint.fng is missing a palette cell";return false;}
    if(root_!=root){root_=root;performanceLoaded_=paintPartsLoaded_=false;}
    if(!paintPartsLoaded_){if(!parts_.Load(root,error))return false;paintPartsLoaded_=true;}
    layerCount_=0;
    if(VinylPalette()) {
        if(!vinylCar_ || vinylCar_->recordKey!=car.recordKey){error="vinyl palette requires the selected vinyl";return false;}
        layerCount_=parts_.TaggedValue(vinylCar_->parts[77],0x6212682bu);
        // RebuildLayerEntries7BDE00 owns exactly three children, slots4F..51.
        if(!layerCount_ || layerCount_>3){error="vinyl has an invalid authored paint layer count";return false;}
    }
    for(auto& palette:palettes_)palette.clear();
    if(VinylPalette()) {
        for(unsigned layer=0;layer<layerCount_;++layer)
            for(int part:parts_.Available(car.modelName,79+layer))
                if(parts_.TaggedValue(part,0xebb03e66u)==0x03e871f1u)palettes_[layer].push_back(part);
    } else for(int part:parts_.Available(car.modelName,paintSlot_)){
        const unsigned brand=parts_.TaggedValue(part,0xebb03e66u);
        // CustomizePaint::BrandHash / SetupRimPaint: the rim palette has
        // one authored brand 0xDA27 and never switches paint finishes.
        if(paintSlot_==78){if(brand==0xda27u)palettes_[0].push_back(part);continue;}
        for(unsigned i=0;i<3;++i)if(brand==Brands[i])palettes_[i].push_back(part);
    }
    const unsigned paletteCount=VinylPalette()?layerCount_:paintSlot_==78?1:3;
    if(std::any_of(palettes_.begin(),palettes_.begin()+paletteCount,[](const auto& p){return p.empty()||p.size()>80;})){
        error="body paint has an invalid authored palette size";return false;
    }
    BeginCar(car);
    package_=&package;text_=&text;cartActive_=performanceActive_=false;original_=car;preview_=PendingCar();brand_=0;selected_={};
    if(VinylPalette())preview_=*vinylCar_;
    for(unsigned i=0;i<paletteCount;++i){const auto found=std::find(palettes_[i].begin(),palettes_[i].end(),int(preview_.parts[VinylPalette()?79+i:paintSlot_]));
        if(found!=palettes_[i].end()){if(!VinylPalette())brand_=i;selected_[i]=unsigned(found-palettes_[i].begin());}}
    if(VinylPalette())paintSlot_=79;
    transition_={};events_={{0x1a7240f3u}};previewPending_=VinylPalette();previewSeconds_=0;
    if(showcasePalette_){
        brand_=showcasePalette_->first;selected_=showcasePalette_->second;showcasePalette_.reset();
        if(VinylPalette())paintSlot_=79+brand_;
        previewPending_=true;
    }
    // HeatMeterPanel::RefreshLabel lowercases this heading except the original
    // language 2/13 cases. The palette's localized title is distinct from its menu label.
    std::string title=text.Lookup(VinylPalette()?0xd8ee1a80u:paintSlot_==78?0xe126ff53u:0x055da70cu);
    if(language!=2u&&language!=0xdu)for(auto& ch:title)if(ch>='A'&&ch<='Z')ch=char(ch|0x20);
    std::vector<unsigned short> wide(title.size()*2+1);text.Widen(title.c_str(),wide);
    Text(0xb71b576du,{reinterpret_cast<const char16_t*>(wide.data()),std::size_t(std::find(wide.begin(),wide.end(),0)-wide.begin())});
    Publish();return true;
}
bool NativeMenuPaint::HasPerformanceChanges()const {
    return std::any_of(pendingUpgrades_.begin(),pendingUpgrades_.end(),[](const auto& level){return level.has_value();}) ||
        std::any_of(pendingJunkman_.begin(),pendingJunkman_.end(),[](bool installed){return installed;});
}
bool NativeMenuPaint::StageMaximumPerformance(const std::filesystem::path& root,
        const NativePlayerCar& car,std::string& error) {
    BeginCar(car);
    attrib::NativeDrivingAttributes attributes;
    if(!attributes.Load(root,car.physicsKey,error))return false;
    const auto maximum=attributes.MaximumUpgradeLevels();
    auto selected=pendingUpgrades_;auto junkman=pendingJunkman_;
    constexpr unsigned base[]{3,4,3,4,4,3,3};
    // RefreshUpgradeSelections7B5BB0 chooses the highest available ordinary
    // level in each group. No available level leaves that group untouched.
    for(unsigned kind=0;kind<7;++kind) {
        unsigned chosen=0;
        for(unsigned level=1;level<=maximum[kind];++level) {
            const int ordinal=int(base[kind])+int(level)-int(maximum[kind]);
            if(allUpgradesAvailable_ || ordinal<=unlockedOrdinals_[kind])chosen=level;
        }
        if(!chosen)continue;
        selected[kind]=chosen;
        // FindPartBySlot's upgrade key is the group, including pending
        // Junkman selections. Installed Junkman bits remain in the car.
        junkman[kind]=false;
    }
    auto candidate=car;
    for(unsigned kind=0;kind<7;++kind) {
        if(selected[kind])candidate.upgrades[kind]=*selected[kind];
        if(junkman[kind])candidate.upgrades[7]|=1u<<kind;
    }
    if(!attributes.ApplyUpgradeLevels(candidate.upgrades,error))return false;
    maximumUpgrades_=maximum;pendingUpgrades_=selected;pendingJunkman_=junkman;
    error.clear();return true;
}
void NativeMenuPaint::SetProfile(std::span<const std::uint8_t> profile) {
    profile_.assign(profile.begin(),profile.end());
    allUpgradesAvailable_=junkmanUnlocked_=false;unlockedOrdinals_.fill(-1);
    constexpr unsigned unlocks=0x4289+0x12c4;
    constexpr unsigned afterCars=0x10+0x59f9+4+0x20+0xf0+0x84+0x8cc8;
    if(profile.size()<=afterCars || profile.size()<unlocks+11*8)return;
    unsigned flags=0;std::memcpy(&flags,profile.data()+0x401b,4);
    // OfferMode=1 in MyCars: CheckGivenLevel58A080 reads signed row+4,
    // unlock-all bit14 and the serialized UserProfile+90DC override byte.
    allUpgradesAvailable_=(flags&(1u<<14)) || profile[afterCars]!=0;
    junkmanUnlocked_=(flags&(1u<<13)) || profile[afterCars]!=0;
    for(unsigned kind=0;kind<7;++kind)unlockedOrdinals_[kind]=static_cast<std::int8_t>(profile[unlocks+(kind+4)*8+4]);
}
unsigned NativeMenuPaint::SelectedPerformanceLevel()const {
    return performanceMenu_.Options()[performanceMenu_.SelectedIndex()].selectionBits;
}
bool NativeMenuPaint::PerformanceLevelAvailable(unsigned level)const {
    if(level==7)return junkmanAvailable_;
    constexpr unsigned base[]{3,4,3,4,4,3,3};
    const int ordinal=int(base[performanceKind_])+int(level)-int(maximumUpgrades_[performanceKind_]);
    return allUpgradesAvailable_ || ordinal<=unlockedOrdinals_[performanceKind_];
}
bool NativeMenuPaint::HasPartChanges()const {
    return std::any_of(pendingParts_.begin(),pendingParts_.end(),[](const auto& part){return part.has_value();});
}
bool NativeMenuPaint::HasPendingPaint()const{return pendingPaint_.has_value()||HasPerformanceChanges()||HasPartChanges();}
void NativeMenuPaint::BeginCar(const NativePlayerCar& car) {
    if(!originalBound_ || original_.recordKey!=car.recordKey){DiscardPaint();original_=car;originalBound_=true;}
}
void NativeMenuPaint::AdoptPendingParts(const NativePlayerCar& car,unsigned title) {
    BeginCar(car);const auto previous=PendingCar();
    for(unsigned slot=0;slot<car.parts.size();++slot)if(car.parts[slot]!=previous.parts[slot]) {
        if(car.parts[slot]==original_.parts[slot])pendingParts_[slot].reset();
        else {pendingParts_[slot]=car.parts[slot];pendingPartTitles_[slot]=title;}
    }
}
NativePlayerCar NativeMenuPaint::PendingCar()const {
    auto car=original_;
    for(unsigned i=0;i<car.parts.size();++i)if(pendingParts_[i])car.parts[i]=*pendingParts_[i];
    if(pendingPaint_)car.parts[76]=*pendingPaint_;
    for(unsigned i=0;i<7;++i)if(pendingUpgrades_[i]){car.upgrades[i]=*pendingUpgrades_[i];car.hasUpgradePackage=true;}
    for(unsigned i=0;i<7;++i)if(pendingJunkman_[i]){car.upgrades[7]|=1u<<i;car.hasUpgradePackage=true;}
    return car;
}
bool NativeMenuPaint::BindPerformance(NativePackage& package,const NativeTextResources& text,
        const std::filesystem::path& root,const NativePlayerCar& car,std::string& error) {
    if(performanceCategory_<0x201u||performanceCategory_>0x207u){error="invalid performance category";return false;}
    attrib::NativeDrivingAttributes attributes;
    if(!attributes.Load(root,car.physicsKey,error))return false;
    maximumUpgrades_=attributes.MaximumUpgradeLevels();performanceKind_=UpgradeKinds[performanceCategory_-0x201u];
    const unsigned maximum=maximumUpgrades_[performanceKind_];
    if(!maximum || maximum>6){error="performance category has no authored ordinary upgrade levels";return false;}
    auto levels=attributes.UpgradeLevels();
    if(maximumUpgrades_[5]) {
        levels[5]=1;if(!attributes.ApplyUpgradeLevels(levels,error))return false;
    }
    const auto& induction=attributes.Record(attrib::ReferenceKey::Induction).bytes;
    const auto number=[&](unsigned at){float value=0;if(at+4<=induction.size())std::memcpy(&value,induction.data()+at,4);return value;};
    inductionTitle_=(number(0x18)>0||number(0)>0)&&number(0xc)>0?0x05b1255cu:0xbb6812bbu;
    if(root_!=root){performanceLoaded_=paintPartsLoaded_=false;root_=root;}
    if(!performanceLoaded_){if(!performance_.Load(root,error))return false;performanceLoaded_=true;}
    BeginCar(car);
    original_=car;package_=&package;text_=&text;cartActive_=false;performanceActive_=true;
    const auto pending=PendingCar();
    // BuildUpgradeRows (7AF8D0) offers ordinary levels 1..ReadMaxLevel.
    // The Junkman bit remains untouched by this ordinary-parts controller.
    std::vector<MainMenuOption> choices;
    for(unsigned level=1;level<=maximum;++level)
        choices.push_back({0xb8c8c0d4u,Hash("PN_LEVEL_"+std::to_string(level+6-maximum)),level,0,false,!PerformanceLevelAvailable(level)});
    auto junkman=pending.upgrades;junkman[7]|=1u<<performanceKind_;
    junkmanAvailable_=junkmanUnlocked_ && car.modelIndex!=0x29u && attributes.ApplyUpgradeLevels(junkman,error);
    if(junkmanAvailable_)choices.push_back({0xb8c8c0d4u,0xedd14807u,7u});
    error.clear();
    performanceSelected_=pending.upgrades[performanceKind_]?std::min(pending.upgrades[performanceKind_],maximum)-1:0;
    if(!performanceMenu_.BindCatalogue(package,choices,performanceKind_==5?inductionTitle_:UpgradeTitles[performanceKind_],error,performanceSelected_))return false;
    transition_={};events_={{0x1a7240f3u}};previewPending_=false;previewSeconds_=0;
    RefreshPerformancePreview();PublishPerformance();return true;
}
void NativeMenuPaint::RefreshPerformancePreview() {
    if(!performanceActive_)return;
    preview_=PendingCar();const auto level=SelectedPerformanceLevel();
    if(level==7)preview_.upgrades[7]|=1u<<performanceKind_;
    else preview_.upgrades[performanceKind_]=level;
    preview_.hasUpgradePackage=true;
    std::string error;preview_.performanceValid=performance_.Read(preview_,preview_.performance,error);
    previewPending_=true;previewSeconds_=0;
}
void NativeMenuPaint::PublishPerformance() {
    if(!performanceActive_)return;
    Number(*package_,0x6f25a248u,unsigned(performanceMenu_.SelectedIndex())+1);
    Number(*package_,0xb2037bdcu,unsigned(performanceMenu_.Options().size()));
    Label(0xb71b576du,performanceKind_==5?inductionTitle_:UpgradeTitles[performanceKind_]);
    const auto level=SelectedPerformanceLevel();
    Label(0x5e7b09c9u,level==7?0xedd14807u:Hash("PN_LEVEL_"+std::to_string(level+6-maximumUpgrades_[performanceKind_])));
    for(auto key:{0x8d1559a4u,0xcffb7033u,0xf2492598u,0x1e616ff5u})package_->SetTreeVisible(key,false);
    for(unsigned i=1;i<=3;++i){
        package_->SetTreeVisible(Hash("DETAIL_TEXT_LINE"+std::to_string(i)),false);
        package_->SetTreeVisible(Hash("PERFORMANCE_DETAILS_ICON"+std::to_string(i)),false);
    }
    // TwoStageSlider's actual authored gauge and numeric-value roots.
    package_->SetTreeVisible(0x1e616ff5u,true);
    constexpr unsigned bars[]{0x82a7829eu,0x3426555fu,0xb1486ba4u};
    constexpr unsigned numbers[]{0x97f09eeeu,0xbc4da0cfu,0x246005c0u};
    for(unsigned i=0;i<3;++i) {
        const float fraction=std::clamp(preview_.performance[i],0.f,1.f);
        if(auto* bar=package_->FindHash(bars[i])){
            bar->slots[7]=std::bit_cast<unsigned>(-60.f+fraction*80.f);
            bar->slots[14]=std::bit_cast<unsigned>(fraction*160.f);bar->flags|=0x02400000u;
        }
        Text(numbers[i],std::u16string{});
    }
    for(unsigned key:{0xc0a32823u,0x73dcb662u,0xd6463100u}){
        package_->SetTreeVisible(key,true);
        if(auto* object=package_->FindHash(key);object&&object->currentScriptHash!=0x5079c8f8u)object->SelectScript(0x5079c8f8u);
    }
    const bool staged=level==7?pendingJunkman_[performanceKind_]:pendingUpgrades_[performanceKind_] && *pendingUpgrades_[performanceKind_]==level;
    const bool installed=level==7?(original_.upgrades[7]&(1u<<performanceKind_))!=0:original_.upgrades[performanceKind_]==level;
    if(auto* accept=package_->FindHash(0x73dcb662u))accept->SelectScript(PerformanceLevelAvailable(level)?0x5079c8f8u:0x00163c76u);
    if(auto* icon=package_->FindHash(0xd0582febu)){
        icon->resourceHash=staged?0x1a777e25u:0x696ae039u;
        package_->SetTreeVisible(icon->hash,staged||installed);
    }
}
void NativeMenuPaint::Label(unsigned hash,unsigned language){if(auto* root=package_->FindHash(hash)){const auto walk=[&](auto&& self,NativeObject& o)->void{if(o.kind==2){o.textHash=language;o.text.clear();o.flags=(o.flags&~2u)|0x00400000u;}for(auto child:o.children)self(self,package_->Objects()[child]);};walk(walk,*root);}}
void NativeMenuPaint::Text(unsigned hash,std::u16string_view value){if(auto* root=package_->FindHash(hash)){const auto walk=[&](auto&& self,NativeObject& o)->void{if(o.kind==2){o.textHash=0xffffffffu;o.text=value;o.flags=(o.flags&~2u)|0x00400000u;}for(auto child:o.children)self(self,package_->Objects()[child]);};walk(walk,*root);}}
bool NativeMenuPaint::BindShoppingCart(NativePackage& package,const NativeTextResources& text,std::string& error){
    if(package.Name()!="ShoppingCart.fng"||!HasPendingPaint()){error="paint checkout requires its pending cart item";return false;}
    const auto* anchor=package.FindHash(0xa753c46cu);
    for(auto prefix:{"PART_NAME_","CHECK_ICON_","OPTION_BACKING_"})
        if(!package.FindHash(Hash(std::string(prefix)+"1"))){error="ShoppingCart.fng is missing its authored row";return false;}
    if(!anchor){error="ShoppingCart.fng is missing its name anchor";return false;}
    cartX_=anchor->FloatAt(0x1c)-anchor->FloatAt(0x38)*.5f;
    cartY_=anchor->FloatAt(0x20)-anchor->FloatAt(0x3c)*.5f;
    const auto* backing=package.FindHash(Hash("OPTION_BACKING_1"));cartBackingLeft_=0;
    for(auto child:backing->children){const auto& image=package.Objects()[child];if(image.kind==1)cartBackingLeft_=std::min(cartBackingLeft_,image.FloatAt(0x1c)-std::abs(image.FloatAt(0x38))*.5f);}
    cartMarkHeight_=std::abs(package.FindHash(Hash("CHECK_ICON_1"))->FloatAt(0x3c));
    package_=&package;text_=&text;cartActive_=true;performanceActive_=false;cartRetain_.fill(true);cartSelected_=cartFirst_=0;checkoutRequested_=false;
    transition_={};events_={{0x1a7240f3u}};previewPending_=false;PublishCart();return true;
}
std::vector<unsigned> NativeMenuPaint::CartKinds()const {
    std::vector<unsigned> kinds;
    for(unsigned i=0;i<7;++i)if(pendingUpgrades_[i]||pendingJunkman_[i])kinds.push_back(i);
    if(pendingPaint_)kinds.push_back(7);
    for(unsigned slot=0;slot<pendingParts_.size();++slot)if(pendingParts_[slot]) {
        const unsigned kind=PartCartKind(slot);
        if(std::find(kinds.begin(),kinds.end(),kind)==kinds.end())kinds.push_back(kind);
    }
    return kinds;
}
unsigned NativeMenuPaint::PartCartKind(unsigned slot)const {
    const unsigned title=pendingPartTitles_[slot],group=CoupledPartGroup(slot);
    if(title && group)for(unsigned i=0;i<slot;++i)
        if(pendingParts_[i]&&CoupledPartGroup(i)==group&&pendingPartTitles_[i]==title)return 8+i;
    return 8+slot;
}
void NativeMenuPaint::DiscardUnchecked() {
    for(unsigned i=0;i<7;++i)if(!cartRetain_[i]){pendingUpgrades_[i].reset();pendingJunkman_[i]=false;}
    if(!cartRetain_[7])pendingPaint_.reset();
    const auto parts=pendingParts_;
    for(unsigned slot=0;slot<parts.size();++slot)if(parts[slot]) {
        unsigned kind=8+slot;
        const unsigned group=CoupledPartGroup(slot);
        if(pendingPartTitles_[slot] && group)for(unsigned i=0;i<slot;++i)
            if(parts[i]&&CoupledPartGroup(i)==group&&pendingPartTitles_[i]==pendingPartTitles_[slot]){kind=8+i;break;}
        if(!cartRetain_[kind])pendingParts_[slot].reset();
    }
}
void NativeMenuPaint::PublishCart(){
    const auto kinds=CartKinds();
    if(cartSelected_<cartFirst_)cartFirst_=cartSelected_;
    else if(cartSelected_>=cartFirst_+7)cartFirst_=cartSelected_-6;
    const unsigned selectedKind=kinds.empty()?7:kinds[std::min(cartSelected_,unsigned(kinds.size()-1))];
    // 7B6B50/7B63BA: MyCars displays pending parts, without the career price,
    // trade-in, cash or heat panels. 7A5C80 places name at row origin +36.
    for(auto key:{0xa808e057u,0x9ea22e0bu,0xf2492598u,0x84bcf2b5u,0x8d1559a4u})package_->SetTreeVisible(key,false);
    for(auto& object:package_->Objects())if(object.hash==0x9ce0f7ceu||object.hash==0x4388ecbau)Visible(object,false);
    for(auto key:{0xc0a32823u,0x73dcb662u,0x9ee0b6c3u,0x3f908c31u})if(auto* object=package_->FindHash(key)){
        Visible(*object,true);if(object->currentScriptHash!=0x5079c8f8u)object->SelectScript(0x5079c8f8u);
    }
    Label(0x9ee0b6c3u,cartRetain_[selectedKind]?0x5dabcbc0u:0x028feaddu);
    // Packages contain more templates than the visible cart window. Hide
    // every unused authored row, including the tail beyond the first twenty.
    for(unsigned row=1;row<=package_->Objects().size();++row){bool found=false;
      for(auto prefix:{"PART_NAME_","CHECK_ICON_","OPTION_BACKING_","PRICE_","TRADE_IN_"})
        if(auto* object=package_->FindHash(Hash(std::string(prefix)+std::to_string(row)))) {
            found=true;
            const unsigned index=cartFirst_+row-1;
            const bool show=row<=7 && index<kinds.size()&&prefix!=std::string_view("PRICE_")&&prefix!=std::string_view("TRADE_IN_");
            Visible(*object,show);if(!show)continue;
            const bool retain=cartRetain_[kinds[index]];
            const unsigned script=prefix==std::string_view("CHECK_ICON_")?(retain?0xe6361f46u:0x77cdc4e9u):
                index==cartSelected_?0x249db7b7u:0x7ab5521au;
            if(prefix==std::string_view("CHECK_ICON_"))
                object->resourceHash=retain?0x696ae039u:0xe719881cu; // FEShoppingCartItem::Refresh 7BB150.
            if(object->currentScriptHash!=script)object->SelectScript(script);
            const float lineY=cartY_+float(row-1)*(cartMarkHeight_+8);
            float x=cartX_+36,y=lineY;
            if(prefix==std::string_view("CHECK_ICON_")){x=cartX_+std::abs(object->FloatAt(0x38))*.5f;y=lineY-4+std::abs(object->FloatAt(0x3c))*.5f;}
            if(prefix==std::string_view("OPTION_BACKING_")){x=cartX_-cartBackingLeft_;y=lineY-4+cartMarkHeight_*.5f;}
            object->slots[7]=std::bit_cast<unsigned>(x);object->slots[8]=std::bit_cast<unsigned>(y);
        }
      if(!found)break;
    }
    for(unsigned row=0;row<7 && cartFirst_+row<kinds.size();++row) {
    const unsigned kind=kinds[cartFirst_+row];std::string label;
    if(kind==7) {
        unsigned brand=0;const auto part=*pendingPaint_;const auto tag=parts_.TaggedValue(part,0xebb03e66u);
        for(unsigned i=0;i<3;++i)if(Brands[i]==tag)brand=i;
        label=text_->Lookup(0x055da70cu);label+=": ";label+=text_->Lookup(Titles[brand]);label+=' ';
        label+=text_->Lookup(parts_.TaggedValue(part,Hash("SPEECHCOLOUR")));
    } else if(kind<7) {
        label=text_->Lookup(kind==5?inductionTitle_:UpgradeTitles[kind]);label+=": ";
        if(pendingUpgrades_[kind])label+=text_->Lookup(Hash("PN_LEVEL_"+std::to_string(*pendingUpgrades_[kind]+6-maximumUpgrades_[kind])));
        if(pendingJunkman_[kind]){if(pendingUpgrades_[kind])label+=" + ";label+=text_->Lookup(0xedd14807u);}
    } else {
        const unsigned slot=kind-8;
        label=pendingPartTitles_[slot]?text_->Lookup(pendingPartTitles_[slot]):"Selected part";
        if(pendingPartTitles_[slot]==0x955980bcu)for(const auto& region:NativeDecalRegions()) {
            if(region.category==0x503u||region.category==0x504u) {
                for(const auto& location:NativeDecalLocations(region.category))
                    if(NativeDecalSlot(region.category,location.category)==slot){
                        label+=": ";label+=text_->Lookup(region.title);label+=" / ";label+=text_->Lookup(location.title);
                    }
            } else if(NativeDecalSlot(region.category,region.category)==slot){label+=": ";label+=text_->Lookup(region.title);}
        }
    }
    std::vector<unsigned short> wide(label.size()*2+1);text_->Widen(label.c_str(),wide);
    const auto end=std::find(wide.begin(),wide.end(),0);Text(Hash("PART_NAME_"+std::to_string(row+1)),{reinterpret_cast<const char16_t*>(wide.data()),std::size_t(end-wide.begin())});
    if(auto* name=package_->FindHash(Hash("PART_NAME_"+std::to_string(row+1)))) {
        // FEShoppingCartItem::Layout places a text origin, rather than its
        // placement word. MyCars has no price columns and keeps this caption
        // on one line, as in the original PC cart.
        name->justification&=~0x10u;
        for(const auto& font:text_->Fonts())if(font.key==name->resourceHash) {
            std::vector<unsigned short> units{0};for(auto c:name->text)units.push_back(c);units.push_back(0);
            auto metrics=font.font;metrics.glyphResource=font.resource.data();
            const float height=FEngFont::MeasureBlock(&metrics,units.data()+1,std::bit_cast<int>(name->lineAdvance),0,0,0)*name->FloatAt(0x3c,1);
            const float aligned=(name->justification&4u)?-height*.5f:(name->justification&8u)?-height:0;
            name->slots[8]=std::bit_cast<unsigned>(cartY_+float(row)*(cartMarkHeight_+8)-aligned);break;
        }
    }
    }
}
void NativeMenuPaint::Publish(){
    if(cartActive_){PublishCart();return;}
    if(performanceActive_){PublishPerformance();return;}
    const auto& rows=palettes_[brand_];
    constexpr unsigned layerTitles[][3]{{0xd8ee1a80u,0,0},{0x5198ba16u,0x5198be57u,0},{0x5198ba17u,0x5198be58u,0x5198c299u}};
    Label(0x78008599u,VinylPalette()?layerTitles[layerCount_-1][brand_]:paintSlot_==78?0xb3100a3eu:Titles[brand_]);
    if(paintSlot_==78 || (VinylPalette()&&layerCount_==1))for(unsigned key:{0x2c3cc2d3u,0x53639a10u,0x2c526172u})package_->SetTreeVisible(key,false);
    for(unsigned i=0;i<80;++i){auto* o=package_->FindHash(Hash("COLOR_"+std::to_string(i+1)));Visible(*o,i<rows.size());if(i>=rows.size())continue;
        const unsigned script=i==selected_[brand_]?0x249db7b7u:0x7ab5521au;
        if(o->currentScriptHash!=script)o->SelectScript(script);
        // AppendPaletteRows 7B8040 publishes packed RED/GREEN/BLUE channels.
        const int part=rows[i];if(o->slots.size()<4)o->slots.resize(4);
        o->slots[0]=parts_.TaggedValue(part,Hash("BLUE"))&255u;
        o->slots[1]=parts_.TaggedValue(part,Hash("GREEN"))&255u;
        o->slots[2]=parts_.TaggedValue(part,Hash("RED"))&255u;o->slots[3]=255;
        o->flags|=0x00400000u;
    }
    // ArrayScroller's shared cursor is authored for the 20x4 color window.
    auto* cell=package_->FindHash(Hash("COLOR_"+std::to_string(selected_[brand_]+1)));
    for(auto& o:package_->Objects())if(std::any_of(o.scripts.begin(),o.scripts.end(),[](const auto& s){return s.hash==Hash("POS80");})){
        o.SelectScript(Hash("POS"+std::to_string(selected_[brand_]+1)));Visible(o,true);break;
    }
    if(cell&&cell->currentScriptHash!=0x249db7b7u)cell->SelectScript(0x249db7b7u);
    Number(*package_,0x6f25a248u,selected_[brand_]+1);Number(*package_,0xb2037bdcu,unsigned(rows.size()));
    for(unsigned h:{0xc0a32823u,0x73dcb662u,0xd6463100u,0x18a4384fu}) {
        package_->SetTreeVisible(h,true);
        if(auto* button=package_->FindHash(h);button&&button->currentScriptHash!=0x5079c8f8u)button->SelectScript(0x5079c8f8u);
    }
    // HeatMeterPanel::Update's MyCars arm has no career purchase/heat panel.
    for(unsigned h:{0x8d1559a4u,0xcffb7033u,0x24c6bfadu,0xea903012u,0xf2492598u})package_->SetTreeVisible(h,false);
    const auto selected=std::int16_t(rows[selected_[brand_]]);
    if(auto* accept=package_->FindHash(0x73dcb662u))
        accept->SelectScript(NativeCustomPartAvailable(profile_,parts_,paintSlot_,selected)?0x5079c8f8u:0x00163c76u);
    if(auto* icon=package_->FindHash(0xd0582febu)) {
        const bool staged=paintSlot_!=76?(pendingParts_[paintSlot_]&&selected==*pendingParts_[paintSlot_]):pendingPaint_&&selected==*pendingPaint_;
        const bool installed=selected==original_.parts[paintSlot_];
        icon->resourceHash=staged?0x1a777e25u:0x696ae039u;
        if(staged||installed)for(auto* object=icon;object;object=object->parent<package_->Objects().size()?&package_->Objects()[object->parent]:nullptr){Visible(*object,true);object->flags&=~0x40u;}
        else Visible(*icon,false);
    }
}
bool NativeMenuPaint::CanNavigate(std::uint32_t message)const {
    if(performanceActive_ || cartActive_ || palettes_[brand_].empty())return false;
    const auto index=selected_[brand_];
    const auto count=palettes_[brand_].size();
    switch(message) {
    case 0x9120409eu:return index%20!=0;
    case 0xb5971bf1u:return index%20<19 && index+1<count;
    case 0x911c0a4bu:return index>=20;
    case 0x72619778u:return index+20<count;
    default:return false;
    }
}
void NativeMenuPaint::Select(unsigned index){if(index>=palettes_[brand_].size()||index==selected_[brand_])return;selected_[brand_]=index;previewSeconds_=0;previewPending_=true;Publish();}
void NativeMenuPaint::Update(float seconds){
    previewSeconds_+=std::max(seconds,0.f);
    if(performanceActive_){
        performanceMenu_.Update(seconds);
        for(const auto event:performanceMenu_.PendingEvents())events_.push_back(event);
        performanceMenu_.ClearEvents();
    }
    Publish();
}
const NativePlayerCar* NativeMenuPaint::TakePreview(){
    if(!previewPending_||previewSeconds_<.3f)return nullptr;
    previewPending_=false;
    if(!performanceActive_){
        preview_=VinylPalette()?*vinylCar_:PendingCar();
        if(VinylPalette())for(unsigned layer=0;layer<layerCount_;++layer)preview_.parts[79+layer]=std::int16_t(palettes_[layer][selected_[layer]]);
        else preview_.parts[paintSlot_]=std::int16_t(palettes_[brand_][selected_[brand_]]);
    }
    return &preview_;
}
bool NativeMenuPaint::HandleMessage(MainMenuEvent e){
    if(!package_)return false;
    if(cartActive_) {
        const auto kinds=CartKinds();
        if(kinds.empty()){transition_={"CustomizeMain.fng"};return true;}
        cartSelected_=std::min(cartSelected_,unsigned(kinds.size()-1));
        if(e.message==0x0c407210u&&e.first) {
            if(const auto* button=package_->FindGuid(ButtonGuid(unsigned(e.first)))) {
                if(button->hash==0xc0a32823u)e.message=0x911ab364u;
                else if(button->hash==0x9ee0b6c3u)e.message=0xc519bfc3u;
                else if(button->hash==0x3f908c31u)e.message=0xc519bfc4u;
            }
        }
        if(e.message==0x911ab364u) {
            DiscardUnchecked();
            transition_={cartCaller_};return true;
        }
        if(e.message==0x911c0a4bu){if(cartSelected_)--cartSelected_;PublishCart();return true;}
        if(e.message==0x72619778u){if(cartSelected_+1<kinds.size())++cartSelected_;PublishCart();return true;}
        if(e.message==0xc519bfc3u){auto& retain=cartRetain_[kinds[cartSelected_]];retain=!retain;PublishCart();return true;}
        if(e.message==0xc519bfc4u){cartRetain_.fill(false);PublishCart();return true;}
        if(e.message==0x0c407210u||e.message==0x406415e3u){
            if(e.first) {
                const auto guid=ButtonGuid(unsigned(e.first));
                const auto* button=package_->FindGuid(guid);
                if(button && button->hash!=0x73dcb662u)for(unsigned i=0;i<7 && cartFirst_+i<kinds.size();++i)
                    for(auto stem:{"PART_NAME_","CHECK_ICON_","OPTION_BACKING_"})
                        if(button->hash==Hash(std::string(stem)+std::to_string(i+1))){cartSelected_=cartFirst_+i;auto& retain=cartRetain_[kinds[cartSelected_]];retain=!retain;PublishCart();return true;}
            }
            DiscardUnchecked();
            if(HasPendingPaint())checkoutRequested_=true;
            else transition_={"CustomizeMain.fng"};
            return true;
        }
        return false;
    }
    if(performanceActive_) {
        if(e.message==0x0c407210u && e.first){
            if(const auto* button=package_->FindGuid(ButtonGuid(unsigned(e.first)))) {
                if(button->hash==0xc0a32823u)e.message=0x911ab364u;
                else if(button->hash==0xd6463100u)e.message=0xb5af2461u;
            }
        }
        if(e.message==0x911ab364u){transition_={"CustomizeCategory.fng"};return true;}
        if(e.message==0xb5af2461u){if(HasPendingPaint()){cartCaller_="CustomizePerformance.fng";transition_={"ShoppingCart.fng"};}return true;}
        if(e.message==0x406415e3u || e.message==0x0c407210u) {
            if(e.first)performanceMenu_.HandleMessage({0xc98356bau,e.first});
            const unsigned level=SelectedPerformanceLevel();
            if(!PerformanceLevelAvailable(level))return true;
            if(level==7)pendingJunkman_[performanceKind_]=(original_.upgrades[7]&(1u<<performanceKind_))==0;
            else if(level==original_.upgrades[performanceKind_])pendingUpgrades_[performanceKind_].reset();
            else pendingUpgrades_[performanceKind_]=level;
            RefreshPerformancePreview();PublishPerformance();return true;
        }
        const auto previous=performanceMenu_.SelectedIndex();
        const bool handled=performanceMenu_.HandleMessage(e);
        if(previous!=performanceMenu_.SelectedIndex())RefreshPerformancePreview();
        for(const auto event:performanceMenu_.PendingEvents())events_.push_back(event);
        performanceMenu_.ClearEvents();PublishPerformance();return handled;
    }
    if(e.message==0x0c407210u && e.first){const auto* o=package_->FindGuid(ButtonGuid(unsigned(e.first)));if(o){if(o->hash==0xc0a32823u)e.message=0x911ab364u;else if(o->hash==0xd1cda594u||o->hash==0x6b364f8bu)e.message=0x5073ef13u;else if(o->hash==0x9345e4a7u||o->hash==0x79354351u)e.message=0xd9feec59u;else if(o->hash==0xd6463100u)e.message=0xb5af2461u;else if(o->hash==0x18a4384fu)e.message=0xc519bfbfu;}}
    switch(e.message){
    case 0xc519bfbfu:
        showcasePalette_=std::pair{brand_,selected_};previewSeconds_=.3f;previewPending_=true;
        transition_={"Showcase.fng"};return true;
    case 0xb5af2461u:if(HasPendingPaint()){cartCaller_="Paint.fng";transition_={"ShoppingCart.fng"};}return true;
    case 0x911ab364u:transition_={VinylPalette()?"CustomizeParts.fng":"CustomizeCategory.fng"};return true;
    case 0x9120409eu:if(selected_[brand_]%20)Select(selected_[brand_]-1);return true;
    case 0xb5971bf1u:if(selected_[brand_]%20<19)Select(selected_[brand_]+1);return true;
    case 0x911c0a4bu:if(selected_[brand_]>=20)Select(selected_[brand_]-20);return true;
    case 0x72619778u:Select(selected_[brand_]+20);return true;
    case 0x5073ef13u:case 0xd9feec59u:{
        if(paintSlot_==78)return true;
        const unsigned count=VinylPalette()?layerCount_:3;
        brand_=(brand_+(e.message==0x5073ef13u?count-1:1u))%count;
        if(VinylPalette())paintSlot_=79+brand_;
        previewPending_=true;previewSeconds_=0;Publish();return true;
    }
    case 0xc98356bau:case 0x0c407210u:case 0x406415e3u:
        for(unsigned i=0;i<palettes_[brand_].size();++i)if(const auto* o=package_->FindHash(Hash("COLOR_"+std::to_string(i+1)));o&&o->guid==e.first){Select(i);break;}
        if(e.message==0x0c407210u || e.message==0x406415e3u) {
            const auto part=std::int16_t(palettes_[brand_][selected_[brand_]]);
            if(!NativeCustomPartAvailable(profile_,parts_,paintSlot_,part))return true;
            if(VinylPalette()) {
                previewPending_=true;previewSeconds_=.3f;TakePreview();previewPending_=true;
                if(!NativeCustomPartAvailable(profile_,parts_,77,preview_.parts[77]))return true;
                for(unsigned layer=0;layer<layerCount_;++layer)
                    if(!NativeCustomPartAvailable(profile_,parts_,79+layer,preview_.parts[79+layer]))return true;
                AdoptPendingParts(preview_,0xbfa52c55u);transition_={"CustomizeParts.fng"};
            } else if(paintSlot_==78){auto car=PendingCar();car.parts[78]=part;AdoptPendingParts(car,0xe126ff53u);}
            else if(part==original_.parts[76])pendingPaint_.reset();else pendingPaint_=part;
        }
        return true;
    default:return false;
    }
}
std::uint32_t NativeMenuPaint::ButtonGuid(std::uint32_t hit)const{
    if(!package_)return 0;
    auto* object=package_->FindGuid(hit);
    while(object){
        if(cartActive_) {
            for(unsigned key:{0xc0a32823u,0x73dcb662u,0x9ee0b6c3u,0x3f908c31u})if(object->hash==key)return object->guid;
            for(unsigned row=1;row<=8;++row)for(auto stem:{"PART_NAME_","CHECK_ICON_","OPTION_BACKING_"})
                if(object->hash==Hash(std::string(stem)+std::to_string(row)))return object->guid;
        } else if(performanceActive_) {
            for(unsigned key:{0xc0a32823u,0x73dcb662u,0xd6463100u})if(object->hash==key)return object->guid;
            for(const auto& option:performanceMenu_.Options())if(object->guid==option.objectGuid)return object->guid;
        } else {
            for(unsigned key:{0xc0a32823u,0x73dcb662u,0xd6463100u,0x18a4384fu,0xd1cda594u,0x9345e4a7u,0x6b364f8bu,0x79354351u})if(object->hash==key)return object->guid;
            for(unsigned i=0;i<palettes_[brand_].size();++i)if(object->hash==Hash("COLOR_"+std::to_string(i+1)))return object->guid;
        }
        object=object->parent<package_->Objects().size()?&package_->Objects()[object->parent]:nullptr;
    }
    return 0;
}
MainMenuTransition NativeMenuPaint::TakeTransition(){return std::exchange(transition_,{});}
}
