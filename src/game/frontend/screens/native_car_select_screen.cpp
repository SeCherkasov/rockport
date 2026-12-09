#include "game/frontend/screens/native_car_select_screen.h"
#include "game/frontend/screens/native_quit_dialog.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/render/resources/texture_archive.h"

#include <algorithm>
#include <bit>
#include <utility>

namespace nfs::frontend::native {
namespace {
void Visible(NativePackage& package,unsigned hash,bool visible) {
    package.SetTreeVisible(hash,visible);
}
void Language(NativePackage& package,unsigned hash,unsigned value) {
    const auto apply=[&](auto&& self,NativeObject& object)->void {
        if(object.kind==2) {
            object.text.clear();object.textHash=value;
            object.flags=(object.flags&~2u)|0x00400000u;
        }
        for(auto child:object.children) self(self,package.Objects()[child]);
    };
    for(auto& object:package.Objects()) if(object.hash==hash) apply(apply,object);
}
void Number(NativePackage& package,unsigned hash,unsigned value) {
    const auto text=std::to_string(value);
    const auto apply=[&](auto&& self,NativeObject& object)->void {
        if(object.kind==2) {
            object.text.assign(text.begin(),text.end());object.textHash=0xffffffffu;
            object.flags=(object.flags&~2u)|0x00400000u;
        }
        for(auto child:object.children) self(self,package.Objects()[child]);
    };
    for(auto& object:package.Objects()) if(object.hash==hash) apply(apply,object);
}
unsigned CategoryIndex(unsigned category) { return category==2?1:category==4?2:category==8?3:0; }
struct HeatPublication final : HeatLevelPublication {
    NativePackage& package;
    explicit HeatPublication(NativePackage& owner):package(owner){}
    void* Find(const char*,unsigned hash,unsigned kind) override {
        auto* object=package.FindHash(hash);
        return object && (!kind || object->kind==kind)?object:nullptr;
    }
    void Texture(void* image,unsigned key) override {
        if(auto* object=static_cast<NativeObject*>(image)) {
            object->resourceHash=key;object->flags|=0x00400000u;
        }
    }
    void Script(void* image,unsigned key) override {
        // FEObject::SelectScriptByHash(..., 1) retains an already active script.
        if(auto* object=static_cast<NativeObject*>(image);object && object->currentScriptHash!=key)
            object->SelectScript(key);
    }
};
}

bool NativeCarSelectScreen::BindPackage(NativePackage& package,const NativePlayerCarCatalog& catalog,
        race::native::NativeRaceLaunch& launch,std::uint32_t selectionFlags,
        const NativeTextResources& text,const render::TextureArchive& textures,std::string& error,unsigned stampKey) {
    if(package.Name()!="Car_Select.fng") {error="car selector requires Car_Select.fng";return false;}
    for(const auto hash:{0x3e01ad1du,0xb05dd708u,0xaa9834bcu,0x6f25a248u,0xb2037bdcu})
        if(!package.FindHash(hash)) {error="car selector is missing an original widget";return false;}
    if(catalog.Cars().empty()) {error="car selector catalogue is empty";return false;}
    package_=&package;catalog_=&catalog;launch_=&launch;text_=&text;textures_=&textures;
    stampKey_=stampKey;
    if(!stampKey_)if(const auto* image=package.FindHash(0xce18427du))stampKey_=image->resourceHash;
    for(auto hash:{0xce18427du,0x5b8f2a45u})if(auto* image=package.FindHash(hash)) {
        image->resourceHash=stampKey_;image->flags|=0x00400000u;
    }
    selectionFlags_=selectionFlags;pending_=0;inputLive_=true;transition_={};events_.clear();
    heat_.Initialize();heatBound_=false;
    // Re-enter on the selected record's real category, preserving the last
    // selection in each class instead of choosing a hardcoded model.
    const NativePlayerCar* initial=nullptr;
    // RefreshCarSelection (7B4E20) falls back to the head of the sorted
    // category when no saved race handle matches a row.
    for(const auto& car:catalog.Cars()) if(launch.playerCarKey &&
        ((launch.ride.recordKey && car.recordKey==launch.ride.recordKey) ||
         (!launch.ride.recordKey && car.physicsKey==launch.playerCarKey && !car.locked))) {initial=&car;break;}
    if(initial && !CareerGarage()) {
        const auto& car=*initial;
        for(unsigned category:{1u,2u,4u,8u}) if(car.flags&category) {
            category_=category;remembered_[CategoryIndex(category)]=car.recordKey;break;
        }
    }
    if(FirstCarLot() || (selectionFlags_ & 0x20u)) {
        // RefreshCarSelection 7B4E20 starts a new CarLot on its first
        // sorted stock row, independently of the previous race's ride.
        category_=1;if(!returningFromShowcase_)remembered_[0]=0;
        returningFromShowcase_=false;
    }
    if(CareerGarage()) {
        category_=2;
        if(!returningFromShowcase_)remembered_[1]=launch.ride.recordKey;
        returningFromShowcase_=false;
    }
    for(unsigned hash:{0x19398802u,0x1930b057u,0x20d113dcu,0x20c83c31u,0x0e9ed0a2u,0x18a4384fu})
        Visible(package,hash,FirstCarLot() && (hash==0x19398802u || hash==0x1930b057u || hash==0x20d113dcu || hash==0x20c83c31u));
    // Authored development labels and the career-only heat indicator.
    // GarageScreen 7ADF66 hides the latter outside career.
    Visible(package,0xd6d32016u,false);
    Visible(package,0xf2492598u,CareerGarage());
    Rebuild();
    events_.push_back({0x7e998e5eu});
    events_.push_back({0x7c4583dcu});
    // The four cash labels share an authored group initialized by Hide.
    // Its own SHOW response owns the fade; un-hiding the labels alone
    // cannot publish the career balance (GarageScreen::PublishCareerBalance).
    if(FirstCarLot())events_.push_back({catalog.CareerTier()>15?0x3a12d2f5u:0x5415e304u});
    else if(selectionFlags_&4u)events_.push_back({0xde511657u}); // Local single-player Quick Race.
    // GarageScreen::QueueModeScreen (7C2780): the career mode response
    // selects the authored bounty/fines and Sell Car groups' entry scripts.
    else if(CareerGarage())events_.push_back({0x5415c3f1u});
    error.clear();return true;
}

const NativePlayerCar* NativeCarSelectScreen::SelectedCar() const {
    return selected_<choices_.size()?choices_[selected_]:nullptr;
}

void NativeCarSelectScreen::ReloadCatalog(const NativePlayerCarCatalog& catalog,unsigned selectedRecord) {
    catalog_=&catalog;remembered_[CategoryIndex(category_)]=selectedRecord;
    Rebuild();
}

void NativeCarSelectScreen::Rebuild() {
    choices_.clear();selected_=0;
    for(const auto& car:catalog_->Cars()) {
        const auto both=car.flags&(0xf0000u|category_);
        if(!(both&0xffff0000u) || !(both&0xffffu)) continue;
        // BuildRewardRows preserves the resource-created reward records.
        // Black Edition's ten extra bonus cars are absent from retail lists.
        if(category_==8 && !catalog_->CollectorsEdition()) {
            switch(car.recordKey) {
            case 0x634d1bd2u:case 0xe1075862u:case 0x02d642b8u:case 0x03d3401au:case 0x03d8a6d1u:
            case 0x54653c71u:case 0xe115ead0u:case 0x54655133u:case 0x582f21d9u:case 0x363a1feau:continue;
            case 0x34498eb2u:if(car.locked) continue;break;
            default:break;
            }
        }
        choices_.push_back(&car);
    }
    if(category_==1 || category_==2 || category_==8 || category_==0x10){
        // SortPass 462830 swaps adjacent equal tiers; MergeSort 45D490
        // takes the right run on a tie, reversing its remaining equal keys.
        bool moved=false;
        for(std::size_t i=1;i<choices_.size();++i){
            if(choices_[i-1]->tier<=choices_[i]->tier){
                std::swap(choices_[i-1],choices_[i]);moved=true;
            }
        }
        if(moved)std::reverse(choices_.begin(),choices_.end());
        std::stable_sort(choices_.begin(),choices_.end(),[](const auto* left,const auto* right) {
            return left->tier>right->tier;
        });
    }
    const auto wanted=remembered_[CategoryIndex(category_)];
    for(std::size_t n=0;n<choices_.size();++n) if(choices_[n]->recordKey==wanted) {selected_=n;break;}
    Refresh();
}

void NativeCarSelectScreen::Refresh() {
    constexpr unsigned titles[]{0xd9d6b954u,0xee053562u,0x2414de28u,0xd8a058f7u};
    constexpr unsigned subtitles[]{0x3a541f7fu,0xf0bddecdu,0x9996ca1eu,0xbe5ad8a2u};
    Language(*package_,0xaa9834bcu,titles[CategoryIndex(category_)]);
    if(auto* image=package_->FindHash(0xe3b271b8u)) image->resourceHash=subtitles[CategoryIndex(category_)];
    Number(*package_,0x6f25a248u,choices_.empty()?0:static_cast<unsigned>(selected_+1));
    Number(*package_,0xb2037bdcu,static_cast<unsigned>(choices_.size()));
    const auto* car=SelectedCar();
    PublishPerformance();
    PublishCareerHeat();
    Visible(*package_,0x7379349bu,car && (FirstCarLot()?!car->careerAvailable:car->locked));
    if(!car) {
        Language(*package_,0x2d25b2c4u,0x58bbed2au);
        Language(*package_,0x36c1e04du,category_==4?0x0da87b01u:0x58bbed2au);
        events_.push_back({0xd9420cd5u});
    } else {
        if(CareerGarage()) {
            package_->SetTreeVisible(0xd42f677bu,catalog_->CareerTier()<=15);
            // PublishMeasuredCarCount / PublishMilestoneLine, 7ADFDD.
            const auto boxes=catalog_->ExtraStrikeMarkers();
            const auto releases=catalog_->ReleaseMarkers();
            Visible(*package_,0x39dc21f9u,boxes && !car->impoundState);
            Visible(*package_,0xe998fe99u,releases && car->impoundState && car->impoundState!=4);
            for(auto hash:{0x5b875870u,0xea8aecd9u})Number(*package_,hash,boxes);
            for(auto hash:{0xcc59b910u,0xb8f9938au})Number(*package_,hash,releases);
            // RefreshImpoundState 7A34F0 uses each car's strike limit and count.
            const auto select=[&](unsigned object,unsigned script){
                if(auto* node=package_->FindHash(object);node && node->currentScriptHash!=script)
                    node->SelectScript(script);
            };
            if(car->impoundState==0) {
                // RefreshImpoundState 7A3647 posts the ordinary caption and
                // selects the authored impound overlay's Hide script.
                Language(*package_,0xb94139f4u,0x2b65a216u);
                select(0x64f3a49cu,0x0016a259u);
                if(car->strikes<0)select(0x0bc7b91fu,0x0016a259u);
            } else {
                // 7A35EC..7A363E: the quote is rounded through binary32
                // before comparing against the signed career balance.
                const bool canPay=car->impoundState==4 &&
                    std::bit_cast<std::int32_t>(catalog_->Cash())>=std::int64_t(car->ImpoundReleaseQuote());
                Language(*package_,0xb94139f4u,canPay?0x281dee8au:releases?0xf9c73cc2u:0x2b65a216u);
                if(const auto* stamp=package_->FindHash(0xce18427du);
                   stamp && textures_->Find(stamp->resourceHash)) {
                    // 7A3527..7A35A2 publishes the retained stamp only once
                    // its texture is resident, then starts the overlay entry.
                    if(auto* second=package_->FindHash(0x5b8f2a45u))second->resourceHash=stamp->resourceHash;
                    select(0x0bc7b91fu,0x6ebbfb68u);
                    select(0x64f3a49cu,0x5079c8f8u);
                }
            }
            Visible(*package_,0x75721326u,car->strikes>=0);
            if(car->strikes>=0){
                constexpr unsigned hide=0x16a259u,show=0x1ca7c0u;
                select(0x5bc78037u,car->strikeBoxes==4 || car->strikeBoxes==5?show:hide);
                select(0x48095518u,car->strikeBoxes==5?show:hide);
                const auto pos=NativePackageRegistry::NameHash(car->strikeBoxes==4?"POS2":car->strikeBoxes==5?"POS3":"POS1");
                select(0xf9a5ce86u,pos);select(0xebf0016eu,pos);
                for(unsigned i=1;i<=car->strikeBoxes;++i)
                    select(NativePackageRegistry::NameHash("IMPOUND_STATE_"+std::to_string(i)),int(i)>car->strikes?hide:show);
            }
            // GarageScreen::PublishBountyLine/PublishMilestoneLine switches
            // the same two rows from bounty/fines to release cost/cash.
            Language(*package_,0x72e7ea88u,car->impoundState?0x9db4df7du:0x17574b0eu);
            Language(*package_,0x9d974df3u,car->impoundState?0x073b79e0u:0x915f4d26u);
            for(const auto [hash,amount]:{std::pair{0x322b18f9u,car->impoundState?car->ImpoundReleaseCost():car->bounty},
                                         std::pair{0x7044a5a4u,car->impoundState?catalog_->Cash():car->fines}}) {
                if(auto* label=package_->FindHash(hash)) {
                    const auto value=FormatNativeCareerAmount(amount);
                    label->text.assign(value.begin(),value.end());label->textHash=0;label->flags|=0x00400002u;
                }
            }
            if(car->impoundState && car->impoundState!=4)Language(*package_,0x322b18f9u,0xaefedad9u);
        }
        if(FirstCarLot()) {
            const auto price=FormatNativeCareerAmount(car->price);
            const auto balance=FormatNativeCareerAmount(catalog_->Cash());
            const auto write=[&](unsigned hash,const std::string& value) {
                if(auto* label=package_->FindHash(hash)) {
                    label->text.assign(value.begin(),value.end());label->textHash=0xffffffffu;
                    label->flags=(label->flags&~2u)|0x00400000u;
                }
            };
            write(0x1930b057u,balance);write(0x20c83c31u,price);
        }
        remembered_[CategoryIndex(category_)]=car->recordKey;
        const auto name=text_->Lookup(car->nameHash)?car->nameHash:0x9bb9ccc3u;
        Language(*package_,0x2d25b2c4u,name);
        Language(*package_,0x36c1e04du,name);
        const auto logo=[&](unsigned hash,unsigned key,const char* fallback) {
            if(auto* image=package_->FindHash(hash)) {
                image->resourceHash=textures_->Find(key)?key:NativePackageRegistry::NameHash(fallback);
                image->flags=(image->flags&~1u)|0x02400000u;
            }
        };
        logo(0x3e01ad1du,car->makerLogo,"GENERIC_LOGO_128");
        logo(0xb05dd708u,car->secondaryLogo,"GENERIC_LOGO_256");
        // The selected player record and its resolved ride outlive this FNG.
        launch_->ride=static_cast<const NativePlayerCarRide&>(*car);
        launch_->playerCarKey=car->physicsKey;
        events_.push_back({0x9c0a27ebu});
        events_.push_back({0x7c4583dcu});
    }
    previewPending_=car!=nullptr;
    selectionSeconds_=0;++previewRevision_;
}

void NativeCarSelectScreen::PreviewReady() {
    // GarageScreen::UpdateCarPreview (7C2195) publishes once after the
    // selected model is ready, including re-entry on the resident car.
    if(std::exchange(previewPending_,false))events_.push_back({0x913fa282u});
}

void NativeCarSelectScreen::StepCar(int direction) {
    if(choices_.size()<2) return;
    selected_=direction>0?(selected_+1)%choices_.size():(selected_+choices_.size()-1)%choices_.size();
    Refresh();
}
void NativeCarSelectScreen::StepCategory(int direction) {
    remembered_[CategoryIndex(category_)]=SelectedCar()?SelectedCar()->recordKey:0;
    category_=direction>0?(category_==8?1:category_<<1):(category_==1?8:category_>>1);
    Rebuild();
}
void NativeCarSelectScreen::Update(float seconds) {
    selectionSeconds_+=std::max(seconds,0.0f);
    if((selectionFlags_&0x24u) || CareerGarage())
        for(auto hash:{0x73dcb662u,0xc0a32823u,0x18a4384fu})package_->SetTreeVisible(hash,true);
    PublishPerformance();
}

void NativeCarSelectScreen::PublishPerformance() {
    if(!package_)return;
    const auto* car=SelectedCar();
    PublishNativeCarPerformance(*package_,*textures_,car);
}

void NativeCarSelectScreen::PublishCareerHeat() {
    const auto* car=SelectedCar();
    const bool visible=CareerGarage() && car && car->hasCareerHeat;
    Visible(*package_,0xf2492598u,visible);
    if(!visible)return;
    // PublishCarDetails (7ADFA5) uses the same current and target heat.
    // Keep the accepted 7A5AA0 numeric widget; publish its texture/LED
    // scripts to the live FNG rather than displaying its template values.
    static const float one=1.f,five=5.f,tenth=.1f,epsilon=.0005f;
    static const HeatLevelData data{&one,&five,&tenth,&epsilon,"HEAT_X%.0f","HEAT_BASE_LED_%d"};
    HeatPublication publication(*package_);
    heat_.publication=&publication;heat_.data=&data;
    if(!heatBound_) {
        heat_.Bind(package_->Name().data(),1.f,5.f,car->heat,car->heat);
        heatBound_=true;
    } else {
        heat_.SetValue(car->heat);heat_.SetTarget(car->heat);
    }
    heat_.Refresh();
    heat_.publication=nullptr;
}

void PublishNativeCarPerformance(NativePackage& package,const render::TextureArchive& textures,const NativePlayerCar* car) {
    constexpr const char* names[]{"TOPSPEED","HANDLING","ACCELERATION"};
    const auto store=[](NativeObject& object,unsigned at,float value) {
        if(object.slots.size()>at/4)object.slots[at/4]=std::bit_cast<unsigned>(value);
        object.flags|=0x00400000u;
    };
    // GarageCarSelectionScreen::BindPerformanceBars 7C1770 uses [0,1]
    // and a 160-unit extent. TwoStageSlider::UpdateGeometry 50DF.. places
    // both bars at the frame's top-left, with the current-value marker.
    for(unsigned component=0;component<3;++component) {
        const std::string name=names[component];
        auto* base=package.FindHash(NativePackageRegistry::NameHash("BASE_"+name));
        if(!base)continue;
        const bool valid=car && car->performanceValid;
        const float fraction=valid?std::clamp(car->performance[component],0.f,1.f):0;
        const float left=base->FloatAt(0x1c)-base->FloatAt(0x38)*.5f;
        const float top=base->FloatAt(0x20)-base->FloatAt(0x3c)*.5f;
        for(const char* prefix:{"FILLBAR_","PREVIEWBAR_"}) {
            const auto hash=NativePackageRegistry::NameHash(prefix+name);
            Visible(package,hash,valid);
            if(auto* bar=package.FindHash(hash)) {
                const float width=fraction*160.f;
                store(*bar,0x38,width);
                // WriteSurfaceScale515730 also changes the UV span by the
                // installed texture's signed pixel width. The authored
                // zero span samples an empty column even with a wide quad.
                if(const auto* texture=textures.Find(bar->resourceHash);texture&&texture->width)
                    store(*bar,0x4c,width/float(static_cast<std::int16_t>(texture->width)));
                store(*bar,0x1c,left+width*.5f);
                store(*bar,0x20,top+bar->FloatAt(0x3c)*.5f);
            }
        }
        const auto hash=NativePackageRegistry::NameHash("HANDLE_"+name);
        Visible(package,hash,valid);
        if(auto* marker=package.FindHash(hash)) {
            store(*marker,0x1c,left+fraction*160.f+marker->FloatAt(0x38)*.5f);
            store(*marker,0x20,top+marker->FloatAt(0x3c)*.5f);
        }
    }
}

bool NativeCarSelectScreen::HandleMessage(MainMenuEvent event) {
    if(!package_) return false;
    if(event.message==0xe1fde1d1u && pending_) {
        const bool back=pending_==0x911ab364u;
        const char* destination=(selectionFlags_ & 0x20u) ? (back?"MyCarsManager.fng":"CustomizeMain.fng") :
            (back?"Track_Options.fng":"PressStart.fng");
        transition_={CareerGarage()?"MainMenu_Sub.fng":destination,selectionFlags_,1,-1,
            CareerGarage() && !back?NativeCareerEntry::SelectGarageCar:NativeCareerEntry::None};
        pending_=0;return true;
    }
    if(!inputLive_) return false;
    if((selectionFlags_&0x24u) || CareerGarage()){
        constexpr unsigned buttons[]{0xc0a32823u,0x73dcb662u,0x18a4384fu,0xd6463100u};
        if(event.message==0x0c407210u && event.first) {
            if(auto* button=package_->FindGuid(NativeButtonGuid(*package_,event.first,buttons))){
                if(button->hash==buttons[0])event={0x911ab364u};
                else if(button->hash==buttons[2])event={0xc519bfbfu};
                else if(button->hash==buttons[3] && CareerGarage())event={0xc519bfc4u};
            }
        }
        if(event.message==0xc519bfbfu){
            // GarageScreen::CustomizeCar 7C204D checks the selected row,
            // mode bits 3/6 and the career record's impound status.
            const auto* car=SelectedCar();
            if(car && !car->locked && !(selectionFlags_&0x48u) && !(CareerGarage() && car->impoundState)) {
                returningFromShowcase_=true;transition_={"Showcase.fng",selectionFlags_,1};
            }
            return true;
        }
        if(CareerGarage() && event.message==0xc519bfc4u && SelectedCar() && catalog_->CareerTier()<=15) {
            transition_={"",selectionFlags_,1,-1,NativeCareerEntry::ConfirmSellCar};return true;
        }
    }
    switch(event.message) {
    case 0x9120409eu:StepCar(-1);return true;
    case 0xb5971bf1u:StepCar(1);return true;
    case 0x72619778u:if(!(selectionFlags_ & 0x21u))StepCategory(-1);return true;
    case 0x911c0a4bu:if(!(selectionFlags_ & 0x21u))StepCategory(1);return true;
    case 0x0c407210u:case 0x406415e3u:
        if(!SelectedCar() || (FirstCarLot()?!SelectedCar()->careerAvailable:CareerGarage()?false:SelectedCar()->locked) || selectionSeconds_<0.25f) return true;
        if(CareerGarage() && SelectedCar()->impoundState) {
            // GarageScreen::AcceptSelection 7C1B44 opens PostSlotMessage.
            transition_={"",selectionFlags_,1,-1,NativeCareerEntry::ReleaseImpoundedCar};return true;
        }
        if(FirstCarLot()) {
            transition_={"",selectionFlags_,1,-1,SelectedCar()->price>catalog_->Cash()?
                NativeCareerEntry::NotEnoughCash:NativeCareerEntry::ConfirmFirstCar};
            return true;
        }
        pending_=0x406415e3u;break;
    case 0x911ab364u:if(FirstCarLot())return true;pending_=event.message;break;
    case 0x7e998e5eu:case 0x35f8620bu:case 0x8defa48bu:return true;
    default:return false;
    }
    inputLive_=false;
    events_.push_back({0x2e76edfbu});
    return true;
}
NativeQuickRaceTransition NativeCarSelectScreen::TakeTransition() {return std::exchange(transition_,{});}
}
