#include "game/frontend/screens/native_quick_race_briefing.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/math/scalar/random.h"
#include <algorithm>
#include <cstdio>
#include <utility>

namespace nfs::frontend::native {
namespace {
void Text(NativePackage& p,unsigned hash,std::u16string_view text,unsigned language=0xffffffffu) {
    auto* root=p.FindHash(hash);if(!root)return;
    const auto apply=[&](auto&& self,NativeObject& o)->void {
        if(o.kind==2){o.text=text;o.textHash=language;o.flags=(o.flags&~2u)|0x00400000u;}
        for(auto child:o.children)self(self,p.Objects()[child]);
    };apply(apply,*root);
}
std::u16string Ascii(std::string_view text) {return {text.begin(),text.end()};}
void Number(NativePackage& p,unsigned hash,unsigned number) {Text(p,hash,Ascii(std::to_string(number)));}
void Logo(NativePackage& p,unsigned hash,unsigned texture) {
    auto* root=p.FindHash(hash);if(!root)return;
    const auto apply=[&](auto&& self,NativeObject& o)->void {
        if(o.kind==1){o.resourceHash=texture;o.flags|=0x02400000u;}
        for(auto child:o.children)self(self,p.Objects()[child]);
    };apply(apply,*root);
}
}
bool NativeQuickRaceBriefing::BindPackage(NativePackage& package,
        const race::native::NativeQuickRaceCatalog& catalog,std::span<const NativePlayerCar> rivals,
        NativeTextResources& text,const race::native::NativeQuickRaceFilter& profile,
        std::span<const race::native::NativeRaceScore> scores,std::string& error) {
    if(NativePackageRegistry::NameHash(package.Name())!=NativePackageRegistry::NameHash("Quick_Race_Brief.fng")) {
        error="incorrect Quick Play briefing package";return false;
    }
    races_.clear();rivals_.assign(rivals.begin(),rivals.end());
    // AppendAvailableRaces_7BA1A0 uses career availability and excludes
    // tollbooth/online/invalid race kinds. Catalog owns special-event rules.
    for(int type:{0,1,2,3,5}) {
        auto filter=profile;filter.type=type;filter.region=3;filter.unlockMask=1;
        auto choices=catalog.Select(filter,scores);
        for(auto& event:choices)if(!event.locked)races_.push_back(std::move(event));
    }
    if(races_.empty()||rivals_.empty()) {error="Quick Play has no available races or eligible profile rivals";return false;}
    if(!package.FindHash(0xb5154999u)||!package.FindHash(0x47ff4e7cu)) {
        error="Quick Play briefing is missing its authored fields";return false;
    }
    package_=&package;text_=&text;events_.clear();launch_.reset();transition_={};selected_={};leaving_=back_=false;
    // The constructor posts BeginRoll only after both rings are populated.
    events_.push_back({NativePackageRegistry::NameHash("INITIALIZE_SCREEN")});
    BeginRoll();return true;
}
void NativeQuickRaceBriefing::BeginRoll() {
    rivalIndex_=math::RandomBelow(unsigned(rivals_.size()));
    raceIndex_=math::RandomBelow(unsigned(races_.size()));
    remaining_=30;leaving_=back_=false;
    if(auto* rolling=package_->FindHash(0xfe8fdbf7u))rolling->SelectScript(0x0016a259u);
}
void NativeQuickRaceBriefing::AdvanceRoll() {
    if(!remaining_)return;
    rivalIndex_=(rivalIndex_+1)%rivals_.size();raceIndex_=(raceIndex_+1)%races_.size();
    selected_.event=races_[raceIndex_];
    // RollOpponent_56DCB0: preserve RNG calls/order, including RandomBelow(1).
    selected_.timeOfDay=math::RandomBelow(4);
    selected_.difficulty=1;
    selected_.opponents=math::RandomBelow(3)+1;
    selected_.laps=selected_.event.type==1?math::RandomBelow(5)+1:
                   selected_.event.type==3?selected_.opponents:1;
    selected_.traffic=math::RandomBelow(4);
    selected_.reverse=math::RandomBelow(1)!=0;
    const auto& car=rivals_[rivalIndex_];
    selected_.playerCarKey=car.physicsKey;
    selected_.ride=static_cast<const NativePlayerCarRide&>(car);
    Publish();--remaining_;
    if(!remaining_) {
        if(auto* rolling=package_->FindHash(0xfe8fdbf7u))rolling->SelectScript(0x001ca7c0u);
        events_.push_back({0xa05a328eu});
    }
}
void NativeQuickRaceBriefing::Publish() {
    const auto& event=selected_.event;const auto& car=rivals_[rivalIndex_];
    constexpr unsigned kinds[]{0xb94fd70eu,0x034fa2c1u,0x6f547e4cu,0x4930f5fcu,0xa15e4505u,0xee1edc76u};
    if(event.type>=0 && event.type<6)Text(*package_,0xb5154998u,{},kinds[event.type]);
    std::string name="TRACKNAME_"+event.eventId;
    std::replace(name.begin(),name.end(),'.','_');
    const auto nameHash=NativePackageRegistry::NameHash(name);
    if(text_->LookupExact(nameHash))Text(*package_,0xb5154999u,{},nameHash);
    else if(event.nameHash && text_->LookupExact(event.nameHash))Text(*package_,0xb5154999u,{},event.nameHash);
    else Text(*package_,0xb5154999u,Ascii(event.eventId));
    char length[32];std::snprintf(length,sizeof length,"%.1f",double(event.lengthMeters)*.001);
    Text(*package_,0xb515499au,Ascii(length));
    if(event.type==1||event.type==3)Number(*package_,0xb515499bu,selected_.laps);
    else Text(*package_,0xb515499bu,u"-");
    Number(*package_,0xb515499cu,selected_.opponents);
    constexpr unsigned traffic[]{0x8cdc3937u,0x73c615a3u,0xa2cca838u,0x61d1c5a5u};
    Text(*package_,0xb515499du,{},event.type==0||event.type==2?0x7f2f7ad6u:traffic[selected_.traffic]);
    Text(*package_,0xb515499eu,{},0x3747f6d0u);
    if(car.nameHash && text_->LookupExact(car.nameHash))Text(*package_,0x47ff4e7cu,{},car.nameHash);
    else Text(*package_,0x47ff4e7cu,Ascii(car.modelName));
    Logo(*package_,0x3e01ad1du,car.makerLogo);Logo(*package_,0xb05dd708u,car.secondaryLogo);
}
bool NativeQuickRaceBriefing::HandleMessage(MainMenuEvent event) {
    if(!package_)return false;
    switch(event.message) {
    case 0xc519bfc4u: if(!leaving_)BeginRoll();return true;
    case 0xc98356bau: AdvanceRoll();return true;
    case 0x0c407210u:
        if(!InputLive())return false;
        leaving_=true;back_=false;
        if(auto* caption=package_->FindHash(0x47ff4e7cu))caption->SelectScript(0xde6eff34u);
        return true;
    case 0x911ab364u:
        if(leaving_)return false;
        leaving_=true;back_=true;
        if(auto* caption=package_->FindHash(0x47ff4e7cu))caption->SelectScript(0xde6eff34u);
        return true;
    case 0xe1fde1d1u:
        if(!leaving_)return false;
        if(back_)transition_={"MainMenu_Sub.fng",4,1};
        else if(!remaining_)launch_=selected_;
        leaving_=false;return true;
    default:return false;
    }
}
void NativeQuickRaceBriefing::Update(float) {if(package_&&!leaving_)AdvanceRoll();}
std::optional<race::native::NativeRaceLaunch> NativeQuickRaceBriefing::TakeLaunch() {return std::exchange(launch_,{});}
NativeQuickRaceTransition NativeQuickRaceBriefing::TakeTransition() {return std::exchange(transition_,{});}
}
