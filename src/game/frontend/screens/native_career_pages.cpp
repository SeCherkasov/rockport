#include "game/race/routes/native_race_route.h"
#include "game/race/parameters/packed_race_number.h"
#include "game/frontend/career/milestone_icons.h"
#include "game/frontend/career/rival_reward_catalog.h"
#include "game/frontend/animation/elapsed_time.h"
#include "game/frontend/screens/native_career_pages.h"
#include "game/frontend/screens/native_quit_dialog.h"
#include "game/frontend/packages/native_package_registry.h"
#include "game/frontend/screens/native_race_options.h"
#include "game/frontend/garage/native_player_car_catalog.h"
#include "game/memory/formatting/game_format.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/integer_conversion.h"
#include <algorithm>
#include <bit>
#include <cstdio>
#include <cstring>
#include <utility>

namespace nfs::frontend::native {
namespace {
constexpr unsigned Gameplay=0x5cea9d46u;
constexpr unsigned Modes[]{0xb94fd70eu,0x034fa2c1u,0x6f547e4cu,0x4930f5fcu,0xa15e4505u,0xee1edc76u};
constexpr unsigned Icons[]{0x2521e5ebu,0xe9638d3eu,0xaaab31e9u,0x3a015595u,0x1a091045u,0x66c9a7b6u};
unsigned Hash(std::string_view text){return NativePackageRegistry::NameHash(text);}
unsigned Word(std::span<const std::uint8_t> bytes,unsigned offset){unsigned value;std::memcpy(&value,bytes.data()+offset,4);return value;}
void Visible(NativePackage& p,unsigned hash,bool show){
    for(auto& root:p.Objects())if(root.hash==hash){
        const auto visit=[&](auto&& self,NativeObject& o)->void{
            o.flags=(o.flags&~1u)|(show?0u:1u)|0x02400000u;
            for(auto child:o.children)self(self,p.Objects()[child]);
        };visit(visit,root);
    }
}
std::string FormatName(const char* format,unsigned index){char name[96];std::snprintf(name,sizeof name,format,index);return name;}
void Image(NativePackage& p,unsigned hash,unsigned texture){if(auto* o=p.FindHash(hash)){o->resourceHash=texture;o->flags|=0x02400000u;Visible(p,hash,true);}}
}
void NativeCareerPages::Label(NativePackage& p,unsigned hash,unsigned language,std::string_view value) const{
    std::u16string wide;
    if(!value.empty()){
        std::vector<unsigned short> encoded(value.size()+1);
        text_->Widen(std::string(value).c_str(),encoded);
        wide.assign(encoded.begin(),std::find(encoded.begin(),encoded.end(),0));
    }
    for(auto& root:p.Objects())if(root.hash==hash){
        const auto visit=[&](auto&& self,NativeObject& o)->void{
            if(o.kind==2){o.textHash=language;o.text=wide;o.flags=(o.flags&~2u)|0x00400000u;}
            for(auto child:o.children)self(self,p.Objects()[child]);
        };visit(visit,root);
    }
}
void NativeCareerPages::Number(NativePackage& p,unsigned hash,unsigned value) const{Label(p,hash,0xffffffffu,std::to_string(value));}
bool NativeCareerPages::Matches(std::string_view name){return Hash(name)==Hash("SafeHouseBounty.fng")||Hash(name)==Hash("SafeHouseReputationOverview.fng")||Hash(name)==Hash("SafeHouseRaceSheet.fng")||Hash(name)==Hash("SafeHouseRivalBio.fng")||Hash(name)==Hash("SafeHouseRivalChallenge.fng")||Hash(name)==Hash("SafeHouseMarkers.fng")||Hash(name)==Hash("SafeHouseRegionUnlock.fng")||Hash(name)==Hash("SafeHouseMilestones.fng");}
bool NativeCareerPages::LoadBin(){
    attributes_={};bin_=nullptr;
    if(!attributes_.image.Load(root_/"GLOBAL/gameplay.bin","gpcore",error_))return false;
    const auto found=std::find_if(catalog_->Events().begin(),catalog_->Events().end(),[&](const auto& e){return e.group==int(rival_)&&e.careerEvent;});
    if(found==catalog_->Events().end()){error_="selected blacklist bin has no career events";return false;}
    std::vector<std::string> vaults;
    for(const auto& event:catalog_->Events())if(event.group==int(rival_)&&(event.careerEvent||challenge_))
        for(const auto& name:{event.binVault,event.vault})
            if(!name.empty()&&name!="gpcore"&&std::find(vaults.begin(),vaults.end(),name)==vaults.end())vaults.push_back(name);
    for(const auto& name:vaults){
        attrib::NativeAttributeImage image;
        if(!image.Load(root_/"GLOBAL/gameplay.bin",name,error_))return false;
        attributes_.Append(std::move(image));
    }
    for(const auto& c:attributes_.image.collections)if(c.owner==Gameplay&&attributes_.Number(c,0x6ce23062u)==rival_){bin_=&c;break;}
    if(!bin_){error_="selected blacklist bin metadata is missing";return false;}
    races_.clear();
    for(auto event:catalog_->Events())if(event.careerEvent&&event.group==int(rival_)){
        // AddRace51F120 admits all six ordinary types, as SelectCareer does.
        event.locked=event.type<0||event.type>5;
        if(const auto* score=race::native::FindNativeRaceScore(scores_,event.eventHash)){event.scoreValue=score->value;event.baselineScoreFlags=score->flags;}
        races_.push_back(std::move(event));
    }
    if(!race::native::ReadNativeRivalChallenge(root_,profile_,*catalog_,rival_,rivalChallenge_,error_))return false;
    return true;
}
bool NativeCareerPages::Bind(NativePackage& p,const race::native::NativeQuickRaceCatalog& catalog,
        std::span<const race::native::NativeRaceScore> scores,std::span<const std::uint8_t> profile,
        race::native::NativeRaceLaunch& launch,const NativeTextResources& text,
        const render::TextureArchive& textures,const std::filesystem::path& root,std::string& error){
    if(!Matches(p.Name())||profile.size()<0x401f){error="career page requires an installed FNG and loaded career";return false;}
    browsingBio_=p.Hash()==Hash("SafeHouseRivalBio.fng") && package_ && lastOverview_;
    lastOverview_=p.Hash()==Hash("SafeHouseReputationOverview.fng");
    bountyPage_=p.Hash()==Hash("SafeHouseBounty.fng");
    tipsRequested_=tipsActive_=tipsClosing_=false;tipsEvents_.Clear();
    package_=&p;catalog_=&catalog;text_=&text;textures_=&textures;launch_=&launch;root_=root;
    profile_.assign(profile.begin(),profile.end());rewards_=nullptr;
    milestonePage_=p.Hash()==Hash("SafeHouseMilestones.fng");
    challenge_=p.Hash()==Hash("SafeHouseRivalChallenge.fng");
    markers_=p.Hash()==Hash("SafeHouseMarkers.fng");
    bio_=p.Hash()==Hash("SafeHouseRivalBio.fng");
    regionUnlock_=p.Hash()==Hash("SafeHouseRegionUnlock.fng");
    if(markers_){selected_=0;transition_={};sheet_=false;bio_=false;error_.clear();return true;}
    if(regionUnlock_) {
        // SafehouseRegionUnlock::Rebind5484B0 reads current bin+1 after EEnterBin.
        transition_={};sheet_=false;bio_=false;browsingBio_=false;error_.clear();
        rival_=unsigned(profile[0x4014])+1;
        if(rival_!=13 && rival_!=9){error="region unlock requires a defeated regional rival";return false;}
        Label(p,0xd6c0e097u,rival_==13?0x29e4b193u:0x2b0bca2du);
        for(const auto& [widget,format]:{std::pair{0xc1f62308u,"RIVAL_%02d"},
                std::pair{0xf5a2a087u,"RIVAL_%02d_GRAF"},std::pair{0x2cbe1dd0u,"RIVAL_%02d_BG"}}) {
            if(!p.FindHash(widget))continue;
            const auto texture=Hash(FormatName(format,rival_));
            if(!textures.Find(texture)){error="missing installed region unlock rival texture";return false;}
            Image(p,widget,texture);
        }
        return true;
    }
    if(bio_) {
        transition_={};sheet_=false;error_.clear();if(!browsingBio_)rival_=profile[0x4014];
        if(rival_==0 || rival_>15){error="rival biography requires a blacklist rank";return false;}
        // Register_52FA50 publishes the selected rival, including past ranks.
        PublishRank(p);
        for(const auto& [widget,suffix]:{
                std::pair{0x7ac3d0c9u,"NAME"},std::pair{0xb1f2748du,"AKA"},
                std::pair{0x27e1d6d8u,"BIO"},std::pair{0xcb5bf41au,"CAR"},
                std::pair{0xa6f07bf3u,"STRENGTH"}})
            Label(p,widget,Hash(FormatName("BLACKLIST_RIVAL_%02d",rival_)+"_"+suffix));
        for(const auto& [widget,format]:{std::pair{0xc1f62308u,"RIVAL_%02d"},
                std::pair{0xf5a2a087u,"RIVAL_%02d_GRAF"},std::pair{0x2cbe1dd0u,"RIVAL_%02d_BG"}}) {
            if(!p.FindHash(widget))continue;
            const auto texture=Hash(FormatName(format,rival_));
            if(!textures.Find(texture)){error="missing installed rival biography texture";return false;}
            Image(p,widget,texture);
        }
        return true;
    }
    for(auto& o:p.Objects())if(o.kind==2&&!text.LookupExact(o.textHash)){
        // The FNG also contains literal strings with their own name hash,
        // e.g. the event ordinals and the separator in the bounty counter.
        unsigned literal=0xffffffffu;
        for(auto ch:o.text)literal=literal*33u+(ch>=u'a'&&ch<=u'z'?ch-32:ch);
        if(!o.text.empty()&&literal==o.textHash)continue;
        o.textHash=0xffffffffu;o.text.clear();o.flags=(o.flags&~2u)|0x00400000u;

    }
    if(!race::native::ReadNativeCareerBinProgress(profile,binProgress_,error))return false;
    if(!ReadNativeCareerBounty(profile,bounty_,error))return false;
    scores_.assign(scores.begin(),scores.end());tier_=std::clamp(unsigned(profile[0x4014]),1u,15u);cash_=Word(profile,0x4015);
    if(!rival_)rival_=tier_;
    rival_=std::clamp(rival_,tier_,15u);
    sheet_=p.Hash()==Hash("SafeHouseRaceSheet.fng");transition_={};mapReady_=false;error_.clear();
    NativeRaceOptions options;if(!options.ReadProfileOptions(profile,0,error))return false;metric_=options.Settings().metric;
    if(!LoadBin()){error=error_;return false;}
    if(bountyPage_) {
        // 571500 orders bounty spawn points by their localization ordinal.
        bountySpawns_.assign(tier_>12?4u:tier_>8?8u:12u,0);
        for(const auto& c:attributes_.image.collections){
            if(c.owner!=Gameplay)continue;
            const auto slot=attributes_.Number(c,0xdb89ab5cu);
            if(!slot || slot>bountySpawns_.size())continue;
            for(auto* parent=&c;parent;parent=attributes_.image.Find(Gameplay,parent->parent)){
                if(parent->parent==0xa7bccf63u){bountySpawns_[slot-1]=c.key;break;}
            }
        }
        std::erase(bountySpawns_,0u);
        if(bountySpawns_.empty()){error="no authored bounty spawn points for this career rank";return false;}
        selected_=first_=0;
    }else if(milestonePage_) {

        if(!race::native::ReadNativeCareerMilestones(root_,profile,rival_,milestones_,error))return false;
        if(milestones_.empty()){error="selected bin has no authored milestones";return false;}
        selected_=first_=0;
    }else if(challenge_) {
        selected_=0;
    }else if(!sheet_){
        constexpr MainMenuOption choices[]{ {0xefc9662eu,0x84e4a54cu,0u},{0xd807e9b3u,0x216f1b81u,1u},{0x021a4b0cu,0xe451941eu,2u},{0xe97e4e83u,0x2d159737u,4u} };
        if(!menu_.BindCatalogue(p,choices,0,error))return false;
    }else{
        for(unsigned i=1;i<=9;++i)if(auto* icon=p.FindHash(Hash("EVENT_ICON_"+std::to_string(i)));!icon||icon->kind!=1){error="SafeHouseRaceSheet is missing an authored event cell";return false;}
        selected_=0;for(std::size_t i=0;i<races_.size();++i)if(races_[i].eventHash==launch.event.eventHash)selected_=i;
        first_=(selected_/3>1?selected_/3-1:0)*3;
    }
    Publish();error=error_;return error.empty();
}
bool NativeCareerPages::BindMap(const NativeTrackMapFrame& frame,render::TextureArchive& textures,
        const std::filesystem::path& root,std::string& error){
    if((!sheet_&&!bountyPage_&&!milestonePage_)||!map_.Bind(*package_,frame,textures,root,error))return false;
    if(bountyPage_||milestonePage_){
        if(!SelectPlacementMap(error))return false;
    }else if(!map_.Select(races_.empty()?nullptr:&races_[selected_],error))return false;

    mapReady_=true;return true;
}
void NativeCareerPages::PublishRank(NativePackage& p) const {
    char identity[32]{};
    const auto rank=memory::GameFormatArgument::Word(rival_);
    memory::GameFormatArguments args(&rank);
    memory::GameFormatSink sink{identity,sizeof identity-1,0,{},0};
    memory::FormatGameText(sink,text_->Lookup(0x3a64de21u),args,
        memory::GameFormattingEnvironment([](const void* p){return p!=nullptr;}));
    Label(p,0x242657ceu,0xffffffffu,identity);
}
bool NativeCareerPages::ChallengeLocked() const {
    return std::bit_cast<int>(rival_)>int(tier_) || (Word(profile_,0x401b)&0x4000u);
}
std::uint32_t NativeCareerPages::ChallengeStateEvent() const {
    if(ChallengeLocked())return 0xb4c144b1u;
    return Hash(ChallengeAvailable()?"RIVAL_CHALLENGE_ACTIVATED":"RIVAL_CHALLENGE_DEACTIVATED");
}
void NativeCareerPages::PublishOverview(){
    auto& p=*package_;
    // RapSheetMainScreen::PublishIdentity (52F0D4), safehouse format.
    PublishRank(p);
    Label(p,0x7ac3d0c9u,Hash(FormatName("BLACKLIST_RIVAL_%02d_AKA",rival_)));
    Label(p,0x79cf0442u,Hash(FormatName("BLACKLIST_RIVAL_%02d_CHALLENGE",rival_)));
    for(const auto& pair:{std::pair{0xc1f62308u,"RIVAL_%02d"},std::pair{0xf5a2a087u,"RIVAL_%02d_GRAF"}}){
        const auto key=Hash(FormatName(pair.second,rival_));
        if(textures_->Find(key))Image(p,pair.first,key);else Visible(p,pair.first,false);
    }
    const bool canChallenge=!ChallengeLocked() && ChallengeAvailable();
    Visible(p,0x34d4433bu,ChallengeLocked());Visible(p,0x55f6aa1au,canChallenge);
    // Prepare_551070 / Choose_511570 load the localized defeated stamp;
    // TextureReady_547650 expands it regardless of challenge availability.
    // The FNG's DEFEATED event controls when its animation becomes visible.
    auto language=SelectInstalledLanguage().file.stem().string();
    if(language.empty())language="English";
    Image(p,0x7fe4020fu,Hash("DEFEATED_"+language.substr(0,3)));
    Number(p,0xde7ad199u,attributes_.Number(*bin_,0xd617fedcu));
    Number(p,0x7242962eu,attributes_.Number(*bin_,0x6dd4b98bu));
    Label(p,0x055c6e5fu,0xffffffffu,FormatNativeCareerAmount(attributes_.Number(*bin_,0xd3657d92u)));
    const auto& progress=binProgress_[rival_];
    Number(p,0x15d80973u,progress.wins);
    Number(p,0xd802fba8u,progress.milestones);
    // RefreshRival_52EE50 compares signed words, including an unsaved bin's
    // initial zero counters, and selects each check script at time zero.
    const auto check=[&](unsigned id,unsigned actual,unsigned target){
        if(auto* widget=p.FindHash(id)){
            const unsigned script=std::bit_cast<int>(actual)>=std::bit_cast<int>(target)?0xe6361f46u:0x0016a259u;
            if(widget->currentScriptHash!=script)widget->SelectScript(script);
        }
    };
    check(0x4c3b1536u,progress.wins,attributes_.Number(*bin_,0xd617fedcu));
    check(0x4c3b1537u,progress.milestones,attributes_.Number(*bin_,0x6dd4b98bu));
    Label(p,0x322b18f9u,0xffffffffu,FormatNativeCareerAmount(bounty_));
    check(0x4c3b1538u,bounty_,attributes_.Number(*bin_,0xd3657d92u));
    for(unsigned hash:{0x47b22fcau,0x72ad598cu})Visible(p,hash,tier_<15);
}
void NativeCareerPages::PublishSheet(){
    auto& p=*package_;if(races_.empty())return;const auto& race=races_[selected_];
    Visible(p,0x8b5833c3u,races_.size()>9);
    Number(p,0x5a856a34u,unsigned(selected_+1));Number(p,0x2d4d22c8u,unsigned(races_.size()));
    Label(p,0x78008599u,0xc948ef80u);Label(p,0x9ba78ba2u,Modes[std::clamp(race.type,0,5)]);
    auto name="TRACKNAME_"+race.eventId;std::replace(name.begin(),name.end(),'.','_');Label(p,0x0f2cd475u,Hash(name));
    Label(p,0x00009b21u,0x73c615a3u);
    const auto* parameters=attributes_.image.Find(Gameplay,race.collectionKey);
    if(parameters){
        Label(p,0x763f4b5bu,0xffffffffu,FormatNativeCareerAmount(unsigned(std::bit_cast<float>(attributes_.Number(*parameters,0xd8baa07bu)))));
        Label(p,0x00009b21u,attributes_.Flag(*parameters,0x3918e889u)?0x61d1c5a5u:0x73c615a3u);
    }
    Number(p,0x0018b36fu,race.laps);
    Image(p,0xf97ec5d5u,Icons[std::clamp(race.type,0,5)]);
    char value[80];const char* units=text_->Lookup(metric_?0x8569a26au:0x867dcfd9u);
    std::snprintf(value,sizeof value,"%.1f %s",race.lengthMeters*(metric_?.001f:.0006213712f),units);Label(p,0x080c9daau,0xffffffffu,value);
    if(race.scoreValue!=0 && race.type>=0 && race.type<=4){
        // SafehouseRaceSheet::PublishRaceStatistics (5479B6) uses the
        // shared timer formatter, which omits empty minute/hour fields.
        int ticks=math::IntegerConversion::ToInt32(math::Calculation(race.scoreValue)*4000+.5);
        FormatElapsedTimeText(ticks,value,0);
        Label(p,0x8fd41bb4u,0xffffffffu,value);
    }
    else Label(p,0x8fd41bb4u,0x472aa00au);
    const auto score=std::find_if(scores_.begin(),scores_.end(),[&](const auto& entry){
        return entry.eventHash==race.eventHash;
    });
    const auto speedUnits=text_->Lookup(metric_?0x8569a25fu:0x8569ab44u);
    const float speedFactor=metric_?3.6f:2.23699f;
    const auto publishSpeed=[&](unsigned widget,std::uint16_t packed){
        const auto scale=race::PackedRaceNumber::RatioScale();
        const float displayed=math::WithPrecision([&]<class Real>(){
            const auto speed=math::RoundCalculation<Real>(math::Calculation(packed)/scale);
            return float(math::RoundCalculation<Real>(speed*speedFactor));
        });
        std::snprintf(value,sizeof value,"%.2f %s",double(displayed),speedUnits);
        Label(p,widget,0xffffffffu,value);
    };
    // PublishRaceStatistics (0x00547A99) reads +0xE for the top-speed widget
    // and +0xC for the average-speed widget. Keep the saved counter order.
    publishSpeed(0xebd7f926u,score==scores_.end()?0:score->packedAverageSpeed);
    publishSpeed(0xde9145fbu,score==scores_.end()?0:score->packedTopSpeed);
    for(unsigned hash:{0x1c8fc866u,0x7af67920u,0xbbf970cdu})Visible(p,hash,false);
    // Only activities outside the six ordinary race types retain a launch gate.
    Label(p,0x5e7b09c9u,0xffffffffu,race.locked?"This race mode is unavailable":"");
    for(unsigned i=0;i<9;++i){const auto index=first_+i;const auto iconHash=Hash("EVENT_ICON_"+std::to_string(i+1));
        auto* icon=p.FindHash(iconHash);Visible(p,iconHash,index<races_.size());
        if(index<races_.size()){
            Image(p,iconHash,Icons[std::clamp(races_[index].type,0,5)]);
            const unsigned script=index==selected_?0x249db7b7u:0x7ab5521au;
            if(icon->currentScriptHash!=script)icon->SelectScript(script);
            if(races_[index].locked&&icon->slots.size()>=4)icon->slots[3]=96;
        }
        const auto medal=Hash("MEDAL_THUMB_"+std::to_string(i+1));
        if(index<races_.size()&&(races_[index].baselineScoreFlags&2u))Image(p,medal,0x028feaddu);
        else Visible(p,medal,false);
    }
}
void NativeCareerPages::PublishSelectionCursor(){
    // ArrayScroller's shared outline uses the installed POS1..POS9 scripts;
    // highlighting an EVENT_ICON only changes that image's colour/scale.
    if(auto* cursor=package_->FindHash(0x06745352u)){
        const auto script=Hash(FormatName("POS%d",unsigned(selected_-first_+1)));
        if(cursor->currentScriptHash!=script)cursor->SelectScript(script);
        Visible(*package_,cursor->hash,true);
    }
}
void NativeCareerPages::PublishMilestones(){
    if(milestones_.empty())return;
    auto& p=*package_;const auto& row=milestones_[selected_];
    Visible(p,0x8b5833c3u,milestones_.size()>9);
    Number(p,0x5a856a34u,unsigned(selected_+1));Number(p,0x2d4d22c8u,unsigned(milestones_.size()));
    // BuildRows (51F3C0) appends speed traps after the pursuit milestones.
    const auto iconFor=[](const race::native::NativeCareerMilestone& item) {
        return item.speedTrap?0x66c9a7b6u:MilestoneIconHash(item.nameHash,1);
    };
    Visible(p,0x12fd7d4au,true);
    Image(p,0xf97ec5d5u,iconFor(row));
    char amount[64]{};
    unsigned description;
    if(row.speedTrap) {
        Label(p,0xb5117fdeu,0xf3b3d8dcu);
        const auto speed=math::IntegerConversion::ToInt32(math::Calculation(row.threshold)*(metric_?3.6f:2.23699f));
        std::snprintf(amount,sizeof amount,"%d %s",speed,text_->Lookup(metric_?0x8569a25fu:0x8569ab44u));
        description=0xb14018bdu;
    } else {
        Label(p,0xb5117fdeu,Hash(FormatName("BLACKLIST_PURSUIT_MILESTONES_%02d_SHORT",row.localization)));
        const bool time=row.nameHash==0x033fa23au||row.nameHash==0x5392e4fdu;
        std::snprintf(amount,sizeof amount,"%.0f",time?row.threshold/60.f:row.threshold);
        description=Hash(FormatName("BLACKLIST_PURSUIT_MILESTONES_%02d",row.localization));
    }
    char value[256]{};
    const memory::GameFormatArgument parameters[]{memory::GameFormatArgument::Pointer(amount),memory::GameFormatArgument::Pointer(amount)};
    memory::GameFormatArguments args(parameters);memory::GameFormatSink sink{value,sizeof value-1,0,{},0};
    memory::FormatGameText(sink,text_->Lookup(description),args,
        memory::GameFormattingEnvironment([](const void* v){return v!=nullptr;}));
    Label(p,0x028049d6u,0xffffffffu,value);Label(p,0xb21d69bdu,0xffffffffu,FormatNativeCareerAmount(row.bounty));
    for(unsigned i=0;i<9;++i){const auto at=first_+i;const auto icon=Hash("EVENT_ICON_"+std::to_string(i+1));
        Visible(p,icon,at<milestones_.size());const auto medal=Hash("MEDAL_THUMB_"+std::to_string(i+1));
        if(at<milestones_.size()){
            Image(p,icon,iconFor(milestones_[at]));
            if(auto* o=p.FindHash(icon)){const unsigned script=at==selected_?0x249db7b7u:0x7ab5521au;if(o->currentScriptHash!=script)o->SelectScript(script);}
            if(milestones_[at].phase==4)Image(p,medal,0x028feaddu);
            else if(milestones_[at].phase==1)Image(p,medal,0x0018ed48u);else Visible(p,medal,false);
        }else Visible(p,medal,false);
    }
}
bool NativeCareerPages::ApplyBountySpawn(race::native::NativeRaceLaunch& launch,std::string& error) const {
    if(!bountyPage_||selected_>=bountySpawns_.size()){error="no selected bounty placement";return false;}
    race::native::NativeRacePose pose;
    if(!race::native::ReadNativeRacePlacement(attributes_,bountySpawns_[selected_],pose,error))return false;
    auto& m=launch.spawn.emplace().transform;
    std::copy(pose.position.begin(),pose.position.end(),m.begin()+12);
    m[0]=m[10]=pose.forward[2];m[2]=-pose.forward[0];m[8]=pose.forward[0];
    // RapSheetRaceEventsScreen::StartSelection sets the pursuit-on-load
    // byte independently of the selected placement (GameplayManager+11C).
    launch.engagePursuit=true;
    return true;
}
bool NativeCareerPages::SelectPlacementMap(std::string& error){
    race::native::NativeRacePose pose;
    const auto key=bountyPage_?bountySpawns_[selected_]:milestones_[selected_].placement;
    return race::native::ReadNativeRacePlacement(attributes_,key,pose,error)
        && map_.SelectPlacement(pose,error);
}
void NativeCareerPages::PublishBounty(){

    auto& p=*package_;
    const unsigned ordinal=attributes_.Number(*attributes_.image.Find(Gameplay,bountySpawns_[selected_]),0xdb89ab5cu);
    const auto icon=[](unsigned slot){return slot<5?0x8a21b882u:slot<9?0x895ec0aeu:0x9129e7fbu;};
    Label(p,0xbde82fccu,0xe451941eu);Number(p,0x5a856a34u,selected_+1);Number(p,0x2d4d22c8u,bountySpawns_.size());
    Image(p,0xf97ec5d5u,icon(ordinal));
    Label(p,0x028049d6u,Hash(FormatName("BLACKLIST_BOUNTY_SPAWN_POINT_%02d_DESC",ordinal)));
    Label(p,0xb5117fdeu,Hash(FormatName("BLACKLIST_BOUNTY_SPAWN_POINT_%02d",ordinal)));
    Visible(p,0x8b5833c3u,bountySpawns_.size()>9);
    Visible(p,0x12fd7d4au,true);
    for(unsigned i=0;i<9;++i){
        Visible(p,Hash(FormatName("CHECK_%d",i+1)),false);
        auto hash=Hash(FormatName("EVENT_ICON_%d",i+1));
        if(first_+i>=bountySpawns_.size()){Visible(p,hash,false);continue;}
        Image(p,hash,icon(first_+i+1));
        if(auto* object=p.FindHash(hash)){
            const auto script=first_+i==selected_?0x249db7b7u:0x7ab5521au;
            if(object->currentScriptHash!=script)object->SelectScript(script);
        }
    }
}
std::vector<std::uint32_t> NativeCareerPages::ChallengeRowEvents() const {
    // Publish_548020 selects the authored row layout once and then crosses
    // out each race whose profile score has the won bit.
    constexpr unsigned layouts[]{0x0028c0beu,0x4d22fd7fu,0x9a1d3a40u,0xe7177701u};
    const auto count=rivalChallenge_.races.size();
    std::vector<std::uint32_t> messages{layouts[std::clamp<std::size_t>(count,2,5)-2]};
    for(std::size_t i=0;i<count;++i){
        const auto hash=rivalChallenge_.races[i].eventHash;
        const auto* score=race::native::FindNativeRaceScore(scores_,hash);
        if(score && (score->flags&2u))messages.push_back(Hash(FormatName("CROSSOUT_%d",i+1)));
    }
    return messages;
}

void NativeCareerPages::PublishChallenge(){
    auto& p=*package_;
    Visible(p,0x73dcb662u,!rivalChallenge_.completed);
    for(const auto& [widget,format]:{std::pair{0xc1f62308u,"RIVAL_%02d"},std::pair{0xf5a2a087u,"RIVAL_%02d_GRAF"},std::pair{0x2cbe1dd0u,"RIVAL_%02d_BG"}})
        if(textures_->Find(Hash(FormatName(format,rival_))))Image(p,widget,Hash(FormatName(format,rival_)));
    for(unsigned i=0;i<rivalChallenge_.races.size();++i){
        const auto& race=rivalChallenge_.races[i];const unsigned n=i+1;
        Image(p,Hash(FormatName("EVENT_ICON_%d",n)),Icons[std::clamp(race.type,0,5)]);
        Label(p,Hash(FormatName("EVENT NAME_%d",n)),Modes[std::clamp(race.type,0,5)]);
        auto name="TRACKNAME_"+race.eventId;std::replace(name.begin(),name.end(),'.','_');
        Label(p,Hash(FormatName("DATA_%d",n)),Hash(name));
        if(const auto* event=attributes_.image.Find(Gameplay,race.collectionKey)){
            // PublishEventRow_52F910 reads the rival's authored time in seconds.
            const float seconds=std::bit_cast<float>(attributes_.Number(*event,0xf9120d73u));
            int ticks=math::IntegerConversion::ToInt32(math::Calculation(seconds)*4000+.5);
            char rendered[64];
            FormatElapsedTimeText(ticks,rendered,0);
            Label(p,Hash(FormatName("RIVAL_BEST_DATA_%d",n)),0xffffffffu,rendered);
        }
    }
}
bool NativeCareerPages::BindRivalRewards(std::vector<race::native::NativeRivalReward>& rewards,std::string& error){
    if(!markers_||rewards.size()!=6){error="rival markers require the original six reward cards";return false;}
    rewards_=&rewards;
    for(unsigned i=0;i<6;++i)if(!package_->FindHash(0xcda0a66bu+i)||!RivalRewardCatalog::Find(rewards[i].kind)){
        error="rival markers are missing an authored card or reward kind";return false;
    }
    for(const auto& [widget,format]:{std::pair{0xc1f62308u,"RIVAL_%02d"},std::pair{0xf5a2a087u,"RIVAL_%02d_GRAF"},std::pair{0x2cbe1dd0u,"RIVAL_%02d_BG"}})
        if(textures_->Find(Hash(FormatName(format,rival_))))Image(*package_,widget,Hash(FormatName(format,rival_)));
    PublishRewards();error.clear();return true;
}
void NativeCareerPages::PublishRewards(){
    if(!rewards_)return;
    auto& p=*package_;unsigned count=0;
    for(unsigned i=0;i<rewards_->size();++i){
        const auto& pick=(*rewards_)[i];const auto* record=RivalRewardCatalog::Find(pick.kind);
        if(!record)continue;
        Image(p,0xcda0a66bu+i,pick.selected?record->selectedIcon:record->rivalAndUnselectedIcon);
        if(auto* button=p.FindHash(0xcda0a66bu+i)){
            const unsigned script=i==selected_?(pick.selected?0x6b718fa1u:0x249db7b7u):(pick.selected?0xc5decc84u:0x7ab5521au);
            if(button->currentScriptHash!=0x0015970au&&button->currentScriptHash!=script)button->SelectScript(script);
        }
        count+=pick.selected;
    }
    const auto& pick=(*rewards_)[selected_];const auto* record=RivalRewardCatalog::Find(pick.kind);
    Label(p,0x4960f369u,pick.selected?record->selectedCaption:record->unselectedCaption);
    const auto body=pick.selected?record->selectedBody:record->unselectedBody;
    if(pick.selected&&pick.kind==19){
        char value[256]{};const auto argument=memory::GameFormatArgument::Word(pick.amount);
        memory::GameFormatArguments args(&argument);memory::GameFormatSink sink{value,sizeof value-1,0,{},0};
        memory::FormatGameText(sink,text_->Lookup(body),args,memory::GameFormattingEnvironment([](const void* v){return v!=nullptr;}));
        Label(p,0xeb0a8abdu,0xffffffffu,value);
    }else Label(p,0xeb0a8abdu,body);
    Label(p,0xbdb541b3u,count>=2?0x8098a54cu:0x9a375734u);
    Label(p,0x7603f3d5u,count>=2?0x8098a54cu:0x9a375734u);
    char value[256]{};const auto argument=memory::GameFormatArgument::Word(2-count);
    memory::GameFormatArguments args(&argument);memory::GameFormatSink sink{value,sizeof value-1,0,{},0};
    memory::FormatGameText(sink,text_->Lookup(0x5bb3a130u),args,memory::GameFormattingEnvironment([](const void* v){return v!=nullptr;}));
Label(p,0x38deac6bu,0xffffffffu,value);
const memory::GameFormatArgument remaining[]{memory::GameFormatArgument::Word(2-count),
    memory::GameFormatArgument::Pointer(text_->Lookup(Hash(FormatName("BLACKLIST_RIVAL_%02d_AKA",rival_))))};
memory::GameFormatArguments remainingArgs(remaining);sink={value,sizeof value-1,0,{},0};
memory::FormatGameText(sink,text_->Lookup(0xae5bc899u),remainingArgs,memory::GameFormattingEnvironment([](const void* v){return v!=nullptr;}));
Label(p,0xd6c0e097u,0xffffffffu,value);

}
void NativeCareerPages::Publish(){
    if(markers_){PublishRewards();return;}
    if(bountyPage_)PublishBounty();else if(milestonePage_)PublishMilestones();else if(challenge_)PublishChallenge();else if(sheet_)PublishSheet();else PublishOverview();
    if(sheet_||milestonePage_||bountyPage_)PublishSelectionCursor();
    Label(*package_,0xf91a59f6u,0xffffffffu,std::string(text_->Lookup(0x073b79e0u))+" "+FormatNativeCareerAmount(cash_));
    Label(*package_,0xb514e2d8u,0xffffffffu,std::string(text_->Lookup(0xce6b99b1u))+" "+FormatNativeCareerAmount(bounty_));
    for(unsigned hash:{0xc0a32823u,0xd6463100u})Visible(*package_,hash,hash==0xc0a32823u);
    // The PC footer is separate from the suppressed console Tips control.
    Visible(*package_,0xc0a6849bu,sheet_||bountyPage_||milestonePage_);
}
void NativeCareerPages::Select(std::size_t index){if(index>=races_.size())return;selected_=index;if(selected_<first_)first_=(selected_/3)*3;else if(selected_>=first_+9)first_=(selected_/3-2)*3;if(mapReady_)map_.Select(&races_[selected_],error_);Publish();}
std::uint32_t NativeCareerPages::ButtonGuid(std::uint32_t hit) const{
    if(tipsActive_){constexpr unsigned back[]{0xc0a32823u};return NativeButtonGuid(tipsPackage_,hit,back);}
    constexpr unsigned buttons[]{0xc0a32823u,0xc0a6849bu,0x47b22fcau,0x72ad598cu,0x7fe4020fu,0x55f6aa1au,0x73dcb662u,0x12fd7d4au};
    if(auto guid=NativeButtonGuid(*package_,hit,buttons))return guid;
    if(markers_){for(unsigned i=0;i<6;++i)if(auto* button=package_->FindHash(0xcda0a66bu+i);button&&button->guid==hit)return hit;return 0;}
    if(bio_||regionUnlock_||challenge_)return 0;
    if(milestonePage_||bountyPage_){for(unsigned i=1;i<=9;++i)if(auto* o=package_->FindHash(Hash("EVENT_ICON_"+std::to_string(i)));o&&o->guid==hit&&first_+i-1<(bountyPage_?bountySpawns_.size():milestones_.size()))return hit;return 0;}
    if(!sheet_){for(const auto& o:menu_.Options())if(o.objectGuid==hit)return hit;return 0;}
    for(unsigned i=1;i<=9;++i)if(auto* o=package_->FindHash(Hash("EVENT_ICON_"+std::to_string(i)));o&&o->guid==hit&&first_+i-1<races_.size())return hit;
    return 0;
}
bool NativeCareerPages::HandleMessage(MainMenuEvent event){
    if(!package_)return false;
    if(tipsActive_){TipsInput(event);return true;}
    if(event.message==0x0c407210u && event.first){
        const auto* hit=package_->FindGuid(unsigned(event.first));
        if(hit && hit->hash==0xc0a32823u)event.message=0x911ab364u;
        constexpr unsigned tips[]{0xc0a6849bu};
        if((sheet_||bountyPage_||milestonePage_)&&NativeButtonGuid(*package_,unsigned(event.first),tips))event.message=0xc519bfc4u;
        if((bountyPage_||milestonePage_) && hit && hit->hash==0x12fd7d4au)event.message=0xc519bfc3u;
    }
    if(regionUnlock_) {
        // Notify548490 advances RivalCareerFlow5302C0 only on Start.
        if(event.message==0x406415e3u)
            transition_={"",1u,1,-1,NativeCareerEntry::FinishRivalRewards};
        return true;
    }
    if(bio_) {
        if(browsingBio_ && event.message==0x911ab364u)transition_={"SafeHouseReputationOverview.fng",1u,1};
        else if(browsingBio_ ? event.message==0xc519bfc3u : event.message==0x406415e3u)
            transition_={"",1u,1,-1,NativeCareerEntry::PlayFirstRivalMovie};
        return true;
    }
    if(markers_){
        if(!rewards_)return true;
        if(event.first)if(auto* button=package_->FindGuid(unsigned(event.first));button&&button->hash-0xcda0a66bu<rewards_->size())selected_=button->hash-0xcda0a66bu;
        const auto previous=selected_;
        const unsigned picked=unsigned(std::count_if(rewards_->begin(),rewards_->end(),[](const auto& r){return r.selected;}));
        if(event.message==0x9120409eu||event.message==0x911c0a4bu){if(selected_)--selected_;}
        else if(event.message==0xb5971bf1u||event.message==0x72619778u){if(selected_+1<rewards_->size())++selected_;}
        else if(event.message==0xe1fde1d1u){if(picked>=2)transition_={"",1u,1,-1,NativeCareerEntry::FinishRivalRewards};}
        else if(event.message==0x0c407210u){
            if(picked>=2)transition_={"",1u,1,-1,NativeCareerEntry::FinishRivalRewards};
            else if(!(*rewards_)[selected_].selected){
                if(auto* button=package_->FindHash(0xcda0a66bu+unsigned(selected_)))button->SelectScript(0x0015970au);
                transition_={"",1u,1,-1,NativeCareerEntry::PickRivalReward};
            }
        }
        if(previous!=selected_ && (event.message==0x9120409eu || event.message==0xb5971bf1u)) {
            // CareerRivalSelectionScreen leaves directions to the attached
            // reward's FNG response. Relay only its common sound notification:
            // broadcasting the direction would move/focus multiple cards.
            // No sender GUID: this notification must not restore the old pick.
            if(auto* button=package_->FindHash(0xcda0a66bu+unsigned(previous)))
                button->pendingEvents.push_back({0,0,
                    event.message==0x9120409eu?0x48122792u:0x4ac5e165u,0xffffffffu});
        }
        PublishRewards();return true;
    }
    if(milestonePage_||bountyPage_){
        if(event.message==0xc519bfc4u){tipsRequested_=true;return true;}
        const auto previous=selected_;
        const auto count=bountyPage_?bountySpawns_.size():milestones_.size();
        if(event.first){
            const auto* button=package_->FindGuid(unsigned(event.first));
            if(button)for(unsigned i=0;i<9 && first_+i<count;++i)
                if(button->hash==Hash(FormatName("EVENT_ICON_%d",i+1)))selected_=first_+i;
        }
        switch(event.message){
        case 0x911ab364u: transition_={"SafeHouseReputationOverview.fng",1u,1};return true;
        case 0x9120409eu: if(selected_%3)--selected_;break;
        case 0xb5971bf1u: if(selected_%3<2 && selected_+1<count)++selected_;break;
        case 0x911c0a4bu: if(selected_>=3)selected_-=3;break;
        case 0x72619778u: if(selected_+3<count)selected_+=3;break;
        case 0xc519bfc3u:
            transition_={"",1u,1,-1,bountyPage_?NativeCareerEntry::BountyTutorial:NativeCareerEntry::PursuitTutorial};
            break;
        case 0x0c407210u:
            if(bountyPage_)transition_={"",1u,1,-1,NativeCareerEntry::ConfirmBounty};
            else if(milestones_[selected_].phase==2 || milestones_[selected_].phase==3)transition_={"",1u,1,-1,NativeCareerEntry::ConfirmMilestone};
            break;
        }
        if(mapReady_&&previous!=selected_)SelectPlacementMap(error_);
        first_=selected_/3>1?(selected_/3-2)*3:0;
        Publish();return true;
    }
    if(challenge_){
        if(event.message==0x911ab364u){if(!rivalChallenge_.completed)transition_={"SafeHouseReputationOverview.fng",1u,1};}
        else if(event.message==0x406415e3u||event.message==0x0c407210u){
            if(rivalChallenge_.completed)transition_={"",1u,1,-1,NativeCareerEntry::AdvanceRivalRank};
            else if(rivalChallenge_.available)transition_={"",1u,1,-1,NativeCareerEntry::StartRivalChallenge};
        }
        return true;
    }
    const auto guid=ButtonGuid(unsigned(event.first));

    const auto* button=guid?package_->FindGuid(guid):nullptr;
    if(button&&event.message==0x0c407210u){
        if(button->hash==0x7fe4020fu||button->hash==0x55f6aa1au)event.message=0xc519bfc3u;
        else if(button->hash==0xc0a32823u)event.message=0x911ab364u;
        else if(button->hash==0x47b22fcau)event.message=0x911c0a4bu;
        else if(button->hash==0x72ad598cu)event.message=0x72619778u;
    }
    if(!sheet_){
        if(event.message==0xc519bfc3u){if(!ChallengeLocked()&&ChallengeAvailable())transition_={"SafeHouseRivalChallenge.fng",1u,1};return true;}
        if(event.message==0x911ab364u){menu_.HandleMessage(event);menu_.QueuePackageEvent(0x587c018bu);return true;}
        if(event.message==0x911c0a4bu||event.message==0x72619778u){
            if(tier_<15){
                rival_=event.message==0x911c0a4bu?(rival_==tier_?15:rival_-1):(rival_==15?tier_:rival_+1);
                if(LoadBin()){
                    Publish();
                    // ScrollRival_551420 and CompleteTextures_51F520 refresh
                    // the existing package, including its challenge footer.
                    if(auto* portrait=package_->FindHash(0xc1f62308u))
                        portrait->SelectScript(event.message==0x911c0a4bu?0xaf9d73f2u:0x9e5e6b5fu);
                    menu_.QueuePackageEvent(ChallengeStateEvent());
                    menu_.QueuePackageEvent(0xc0942e85u);
                    menu_.QueuePackageEvent(0x8c9d4547u);
                }
            }return true;
        }
        menu_.HandleMessage(event);const auto completed=menu_.TakeCompletedAction();
        if(completed.message==0x911ab364u)transition_={"MainMenu_Sub.fng",1u,1};
        else if(completed.message==0x0c407210u){
            for(const auto& option:menu_.Options())if(option.objectGuid==completed.first){
                switch(option.selectionBits){
                    case 0: transition_={"SafeHouseRaceSheet.fng",1u,1};break;
                    case 1: transition_={"SafeHouseMilestones.fng",1u,1};break;
                    case 2: transition_={"SafeHouseBounty.fng",1u,1};break;
                    case 4: transition_={"SafeHouseRivalBio.fng",1u,1};break;
                }
                break;
            }
        }
        return true;
    }
    if(event.message==0xc519bfc4u){tipsRequested_=true;return true;}
    if(event.message==0x911ab364u){transition_={"SafeHouseReputationOverview.fng",1u,1};return true;}
    if(button&&(event.message==0xc98356bau||event.message==0x0c407210u))for(unsigned i=1;i<=9;++i)
        if(button->hash==Hash("EVENT_ICON_"+std::to_string(i))){Select(first_+i-1);break;}
    switch(event.message){
    case 0x9120409eu:if(selected_%3)Select(selected_-1);return true;
    case 0xb5971bf1u:if(selected_%3<2)Select(selected_+1);return true;
    case 0x911c0a4bu:if(selected_>=3)Select(selected_-3);return true;
    case 0x72619778u:Select(selected_+3);return true;
    case 0x0c407210u:if(!races_.empty()&&!races_[selected_].locked){launch_->event=races_[selected_];transition_={"",1u,1,-1,NativeCareerEntry::ConfirmRace};}return true;
    default:return false;
    }
}
bool NativeCareerPages::TakeTipsRequest(){return std::exchange(tipsRequested_,false);}
bool NativeCareerPages::OpenTips(NativePackageRegistry& registry,std::string& error){
    if(!package_||(!sheet_&&!bountyPage_&&!milestonePage_)){error="Tips requires a race, bounty or milestone page";return false;}
    // The original FNGs bind key1/C519BFC4 to opcode201 and their own
    // localized *_HELP.fng. Follow that resource request, retaining the owner.
    FrontendEvents authored;
    authored.Dispatch(*package_,{0xc519bfc4u});
    for(const auto& request:authored.TakePackageRequests())if(request.kind==0x201u){
        const auto* source=registry.Materialize(request.package,error);
        if(!source)return false;
        tipsPackage_=*source;tipsEvents_.Clear();tipsClosing_=false;tipsActive_=true;
        Visible(*package_,0xc0a6849bu,false);
        Visible(*package_,0x12fd7d4au,false);
        error.clear();return true;
    }
    error="career FNG has no authored Tips package request";return false;
}
void NativeCareerPages::DrainTips(){
    for(unsigned pass=0;tipsActive_&&pass<8;++pass){
        const auto notifications=tipsEvents_.TakeNotifications();
        const auto requests=tipsEvents_.TakePackageRequests();
        if(notifications.empty()&&requests.empty())break;
        for(const auto& event:notifications)if(event.message==0xe3fb93beu&&!tipsClosing_){
            // The HELP package's Back/key1 responses ask the FE owner to
            // close it. Its close message publishes opcode203 (pop itself).
            tipsClosing_=true;tipsEvents_.Dispatch(tipsPackage_,{0x88c80b48u});
        }
        for(const auto& request:requests)if(request.kind==0x203u){
            tipsActive_=tipsClosing_=false;tipsEvents_.Clear();return;
        }
    }
}
void NativeCareerPages::TipsInput(MainMenuEvent event){
    if(tipsClosing_||!tipsEvents_.InputEnabled())return;
    if(event.message==0x0c407210u&&ButtonGuid(unsigned(event.first)))event.message=0x911ab364u;
    if(event.message==0x911ab364u||event.message==0xc519bfc4u){
        tipsEvents_.Dispatch(tipsPackage_,event);DrainTips();
    }
}
void NativeCareerPages::Update(float seconds){
    if(!package_||bio_||regionUnlock_)return;
    if(tipsActive_){
        tipsEvents_.AdvanceSeconds(tipsPackage_,seconds);DrainTips();
        if(tipsActive_)Visible(tipsPackage_,0xc0a32823u,true);
        return;
    }
    if(!sheet_&&!challenge_&&!markers_&&!milestonePage_&&!bountyPage_)menu_.Update(seconds);
    else if(mapReady_)map_.Update(seconds);
    Publish();
}
std::span<const MainMenuEvent> NativeCareerPages::PendingEvents() const{return (sheet_||bio_||regionUnlock_||challenge_||markers_||milestonePage_||bountyPage_)?std::span<const MainMenuEvent>{}:menu_.PendingEvents();}
void NativeCareerPages::ClearEvents(){if(!sheet_&&!bio_&&!regionUnlock_&&!challenge_&&!markers_&&!milestonePage_&&!bountyPage_)menu_.ClearEvents();}
NativeQuickRaceTransition NativeCareerPages::TakeTransition(){return std::exchange(transition_,{});}
}
