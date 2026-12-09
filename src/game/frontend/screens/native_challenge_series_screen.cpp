#include "game/frontend/screens/native_challenge_series_screen.h"
#include "game/frontend/text/native_text_resources.h"
#include "game/frontend/career/milestone_icons.h"
#include "game/frontend/screens/native_race_options.h"
#include "game/frontend/garage/native_initial_car_database.h"
#include "game/race/routes/native_race_route.h"
#include "game/race/session/native_pursuit_challenge.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "core/hash.h"
#include "platform/game_directory.h"
#include "game/memory/formatting/game_format.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/quaternions/quaternion_math.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <utility>
#include <unordered_map>
namespace nfs::frontend::native {
namespace {
using Attributes=attrib::NativeAttributeAccess;
constexpr unsigned Gameplay=0x5cea9d46u;
unsigned Hash(std::string_view s){return NativePackageRegistry::NameHash(s);}
void Visible(NativePackage& p,unsigned hash,bool shown){for(auto& root:p.Objects())if(root.hash==hash){const auto walk=[&](auto&& self,NativeObject& o)->void{o.flags=(o.flags&~1u)|0x02400000u|(shown?0u:1u);for(auto i:o.children)self(self,p.Objects()[i]);};walk(walk,root);}}
void Text(NativePackage& p,unsigned hash,std::string_view bytes,const NativeTextResources& text){const std::string value(bytes);std::vector<unsigned short> encoded(value.size()+1);text.Widen(value.c_str(),encoded);for(auto& root:p.Objects())if(root.hash==hash){const auto walk=[&](auto&& self,NativeObject& o)->void{if(o.kind==2){o.text.assign(encoded.begin(),std::find(encoded.begin(),encoded.end(),0));o.textHash=0;o.flags|=0x00400002u;}for(auto i:o.children)self(self,p.Objects()[i]);};walk(walk,root);}}
void Language(NativePackage& p,unsigned hash,unsigned key){for(auto& root:p.Objects())if(root.hash==hash){const auto walk=[&](auto&& self,NativeObject& o)->void{if(o.kind==2){o.text.clear();o.textHash=key;o.flags&=~2u;}for(auto i:o.children)self(self,p.Objects()[i]);};walk(walk,root);}}
std::string Format(const char* pattern,std::span<const memory::GameFormatArgument> values){if(!pattern)return{};char out[512]{};memory::GameFormatArguments args(values.data());memory::GameFormatSink sink{out,sizeof(out)-1,0,{},0};memory::FormatGameText(sink,pattern,args,memory::GameFormattingEnvironment([](const void* p){return p!=nullptr;}));return out;}
unsigned Word(std::span<const std::uint8_t> b,unsigned at){if(at+4>b.size())return 0;unsigned n;std::memcpy(&n,b.data()+at,4);return n;}
using Matrix=std::array<float,16>;
Matrix Identity(){return{1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1};}
Matrix Multiply(const Matrix& a,const Matrix& b){Matrix out;math::MultiplyMatrices(out.data(),b.data(),a.data());return out;}
Matrix Translation(float x,float y,float z){auto out=Identity();out[12]=x;out[13]=y;out[14]=z;return out;}
Matrix Local(const NativeObject& o){auto m=Identity();m[0]=o.FloatAt(0x38,1);m[5]=o.FloatAt(0x3c,1);m[10]=o.FloatAt(0x40,1);
    m=Multiply(m,Translation(-o.FloatAt(0x10),-o.FloatAt(0x14),-o.FloatAt(0x18)));
    float q[4]{o.FloatAt(0x28),o.FloatAt(0x2c),o.FloatAt(0x30),o.FloatAt(0x34,1)};Matrix rotation;math::QuaternionSelfToAffine(q,rotation.data());
    m=Multiply(m,rotation);m=Multiply(m,Translation(o.FloatAt(0x10),o.FloatAt(0x14),o.FloatAt(0x18)));
    return Multiply(m,Translation(o.FloatAt(0x1c),o.FloatAt(0x20),o.FloatAt(0x24)));}
Matrix World(const NativePackage& p,const NativeObject& o){auto m=Local(o);auto parent=o.parent;while(parent<p.Objects().size()){const auto& next=p.Objects()[parent];m=Multiply(m,Local(next));parent=next.parent;}return m;}
float Authored(const NativeObject& o,unsigned offset){float result=o.FloatAt(offset);for(const auto& r:o.records)if(r.tag==0x4153&&r.bytes.size()>=offset+4)result=std::bit_cast<float>(Word(r.bytes,offset));return result;}
}
bool PrepareNativeChallengeLaunch(const std::filesystem::path& root,
        const race::native::NativeQuickRaceEvent& event,race::native::NativeRaceLaunch& output,
        std::string& error) {
    const bool sprint=event.type==0 && event.awardsChallengeParts;
    if(event.group!=19 || (!sprint && event.type!=4 && event.type!=8) || event.locked) {
        error="Challenge Series launch requires an available authored event";return false;
    }
    race::native::NativeRaceRoute route;
    if(!route.LoadGeometry(root,event,error))return false;
    const auto& attributes=route.Attributes();
    const auto* collection=attributes.image.Find(Gameplay,event.collectionKey);
    if(!collection){error="Challenge Series event has no gameplay collection";return false;}
    // StartSelectedRace_7AE680 keeps the authored PlayerCarOverride. Build
    // that complete preset, including its parts and performance package,
    // rather than borrowing a stock/current garage record of the same model.
    const auto preset=attributes.Text(*collection,0xc0eeb909u);
    if(preset.empty()){error="Challenge Series event has no authored player car";return false;}
    race::native::NativeRaceLaunch launch;
    launch.mode=race::native::NativeDriveMode::ChallengeSeries;
    launch.event=event;
    if(!ReadNativePresetCarRide(root,preset,launch.ride,error))return false;
    if(!race::native::ApplyNativePlayerStartupRate(root,attributes.Number(*collection,0xfb42c0b9u),launch,error))return false;
    launch.laps=route.Laps();launch.opponents=unsigned(route.Opponents().size());
    if(event.type==8){
        race::native::NativePursuitChallenge challenge;
        if(!challenge.Load(route,event,error))return false;
        const auto& start=route.Points().front();auto& spawn=launch.spawn.emplace();
        spawn.transform[0]=spawn.transform[10]=start.forward[2];
        spawn.transform[2]=-start.forward[0];spawn.transform[8]=start.forward[0];
        std::copy(start.position.begin(),start.position.end(),spawn.transform.begin()+12);
        const float initialSpeed=std::bit_cast<float>(attributes.Number(*collection,0x3a0e4b19u));
        if(!std::isfinite(initialSpeed)||initialSpeed<0){error="invalid challenge start speed";return false;}
        launch.initialPlayerSpeed=initialSpeed;
        launch.opponents=0;
    }
    launch.catchUp=attributes.Flag(*collection,0x10db04e6u);
    launch.cops=attributes.Flag(*collection,0x3918e889u);
    const float timeOfDay=std::bit_cast<float>(attributes.Number(*collection,0x9dff3c3du));
    if(std::isfinite(timeOfDay)&&timeOfDay>=0)launch.timeOfDay=unsigned(timeOfDay);
    launch.optionsInitialized=true;
    output=std::move(launch);error.clear();return true;
}
bool NativeChallengeSeriesScreen::LoadRows(const std::filesystem::path& root,std::span<const std::uint8_t> profile,bool burgerKingUnlocked,std::string& error){
    Attributes a;if(!a.image.Load(root/"GLOBAL/gameplay.bin","gpcore",error))return false;
    std::vector<std::string> vaults;unsigned binKey=0;
    for(const auto& c:a.image.collections)if(c.owner==Gameplay){const unsigned bin=a.Number(c,0x6ce23062u);const auto name=a.Text(c,0x93fd9fdau);if(bin==19)binKey=c.key;if(bin>=1&&bin<=21&&!name.empty()&&name!="gpcore"&&std::find(vaults.begin(),vaults.end(),name)==vaults.end())vaults.push_back(name);}
    std::unordered_map<unsigned,std::string> sourceVault;
    for (const auto& name : vaults) {
        const auto first = a.image.collections.size();
        if (!a.image.AppendEntry(name,error)) return false;
        for (std::size_t i = first; i < a.image.collections.size(); ++i) {
            const auto& c = a.image.collections[i];
            if (c.owner == Gameplay) sourceVault.try_emplace(c.key,name);
        }
    }
    const auto* bin=a.image.Find(Gameplay,binKey);if(!bin){error="missing Challenge Series bin 19";return false;}
    std::vector<race::native::NativeRaceScore> scores;if(!profile.empty()&&!race::native::NativeQuickRaceCatalog::ReadProfileScores(profile,scores,error))return false;
    // Allowed_576A20's content list remains an external resource.
    std::ifstream manifest(platform::BundledAssetPath("manifests/quick-race-catalog.txt"));if(!manifest){error="missing event availability manifest";return false;}
    std::vector<unsigned> excluded,collectors;unsigned burger=0;std::string line;
    while(std::getline(manifest,line)){std::istringstream fields(line);std::string tag,value;if(!(fields>>tag>>value)||tag.front()=='#')continue;if(tag=="excluded")excluded.push_back(HashString(value.c_str()));else if(tag=="collectors")collectors.push_back(HashString(value.c_str()));else if(tag=="burgerking")burger=HashString(value.c_str());}
    const bool ce=std::filesystem::exists(root/"GLOBAL/INGAMEC.BUN");
    unsigned count=0;a.Value(*bin,0xa7ef40efu,0,&count);std::vector<Row> next;
    for(unsigned i=0;i<count;++i){const auto* c=a.image.Find(Gameplay,a.Number(*bin,0xa7ef40efu,i));if(!c){error="Challenge Series bin references an absent event";return false;}Row r;r.event.eventId=a.Text(*c,0xa78403ecu);r.event.eventHash=HashString(r.event.eventId.c_str());
        const auto contains=[&](const auto& list){return std::find(list.begin(),list.end(),r.event.eventHash)!=list.end();};
        if(contains(excluded)||(!ce&&contains(collectors))||(r.event.eventHash==burger&&(!burgerKingUnlocked||(Word(profile,0x401b)&0x2000u))))continue;
        r.event.awardsChallengeParts=(r.event.eventHash==burger);
        r.event.collectionKey=c->key;r.event.group=19;r.event.vault=a.Text(*c,0x93fd9fdau);r.event.binVault=sourceVault.contains(c->key)?sourceVault[c->key]:a.Text(*bin,0x93fd9fdau);
        const auto type=a.Text(*c,0x0f6bcde1u);r.event.type=type=="p2p"?0:type=="tollbooth"?4:type=="challenge"?8:-1;
        const auto name=a.Text(*c,0x704f72e8u);r.event.nameHash=name.empty()?0:HashString(name.c_str());r.event.laps=a.Number(*c,0x0ebdc165u);r.event.lengthMeters=std::bit_cast<float>(a.Number(*c,0x7c11c52eu));
        r.record=a.Number(*c,0xdb89ab5cu);r.goal=std::bit_cast<float>(a.Number(*c,0x4e90219du));r.cash=std::bit_cast<float>(a.Number(*c,0xd8baa07bu));
        const auto* score=race::native::FindNativeRaceScore(scores,r.event.eventHash);
        const unsigned flags=score?score->flags:0;
        r.event.locked=r.event.eventHash!=burger&&(flags&4u)==0;r.won=(flags&1u)!=0;r.event.scoreValue=0;
        r.icon=r.event.nameHash?frontend::MilestoneIconHash(r.event.nameHash,1):0x65818ee8u;next.push_back(std::move(r));
    }
    if(next.empty()){error="empty Challenge Series bin";return false;}rows_=std::move(next);return true;
}
bool NativeChallengeSeriesScreen::BindPackage(NativePackage& p,NativePackageRegistry& registry,NativeTextResources& text,const std::filesystem::path& root,std::span<const std::uint8_t> profile,std::string& error,bool burgerKingUnlocked){
    if(p.Hash()!=Hash("ChallengeSeries.fng")){error="Challenge Series requires its authored package";return false;}
    for(unsigned i=1;i<=12;++i)if(!p.FindHash(Hash("EVENT_ICON_"+std::to_string(i)))){error="Challenge Series is missing a 4x3 icon cell";return false;}
    if(!LoadRows(root,profile,burgerKingUnlocked,error))return false;package_=&p;registry_=&registry;text_=&text;events_.clear();transition_={};launch_.reset();launchManual_.reset();mapReady_=false;tutorialRequested_=false;leaving_=choosingTransmission_=false;error_.clear();selected_=first_=0;
    NativeRaceOptions options;if(!options.ReadProfileOptions(profile,0,error))return false;
    manualTransmission_=options.Settings().manualTransmission;
    for(std::size_t i=0;i<rows_.size();++i)if(rows_[i].event.eventHash==remembered_){selected_=i;break;}
    first_=(selected_/12)*12;Visible(p,0xc0a32823u,true);if(auto* back=p.FindHash(0xc0a32823u))back->SelectScript(0x001ca7c0u);
    Publish();error.clear();return true;
}
bool NativeChallengeSeriesScreen::BindMap(const NativeTrackMapFrame& frame,render::TextureArchive& textures,const std::filesystem::path& root,std::string& error){mapReady_=map_.Bind(*package_,frame,textures,root,error);return mapReady_&&map_.Select(&Selected()->event,error);}
void NativeChallengeSeriesScreen::Select(std::size_t index){if(index>=rows_.size()||index==selected_)return;selected_=index;if(index<first_)first_=(index/4)*4;else if(index>=first_+12)first_=(index/4-2)*4;Publish();}
void NativeChallengeSeriesScreen::Publish(){if(!package_||!Selected())return;auto& p=*package_;const auto& row=*Selected();remembered_=row.event.eventHash;
    for(unsigned i=0;i<12;++i){auto* icon=p.FindHash(Hash("EVENT_ICON_"+std::to_string(i+1)));const auto index=first_+i;Visible(p,icon->hash,index<rows_.size());if(index<rows_.size()){icon->resourceHash=rows_[index].icon;icon->SelectScript(index==selected_?0x249db7b7u:0x7ab5521au);}
        if(auto* mark=p.FindHash(Hash("CHECK_"+std::to_string(i+1)))){const bool used=index<rows_.size()&&(rows_[index].event.locked||rows_[index].won);Visible(p,mark->hash,used);if(used)mark->resourceHash=rows_[index].event.locked?0x0018ed48u:0x028feaddu;}}
    RefreshVisuals();
    char key[80];std::snprintf(key,sizeof key,"CHALLENGE_SERIES_DESC_%02u_HEADER",row.record);Language(p,0x0790ce49u,Hash(key));
    for(unsigned hash:{0x6f25a248u,0x5a856a34u})Text(p,hash,std::to_string(selected_+1),*text_);
    for(unsigned hash:{0xb2037bdcu,0x2d4d22c8u})Text(p,hash,std::to_string(rows_.size()),*text_);
    char goal[64];std::snprintf(goal,sizeof goal,"%.0f",row.goal*((row.event.nameHash==0x033fa23au||row.event.nameHash==0x5392e4fdu)?1.0/60.0:1.0));
    std::snprintf(key,sizeof key,"CHALLENGE_SERIES_DESC_%02u",row.record);const memory::GameFormatArgument goalArgs[]{memory::GameFormatArgument::Pointer(goal),memory::GameFormatArgument::Pointer(goal)};
    Text(p,0x7b230d64u,Format(text_->LookupExact(Hash(key)),goalArgs),*text_);
    Visible(p,0xbbf970cdu,false);if(auto* image=p.FindHash(0xa018de49u))image->resourceHash=row.icon;
    events_.push_back({row.event.nameHash?0x0f7b54c7u:0xb295482eu});events_.push_back({row.event.locked?0xc5dd9d68u:0x38091fa1u});
    if(row.event.locked){const unsigned count=selected_+1,group=count/5,place=count%5;unsigned first=0,second=0,caption=0xced8931eu;
        if(count>60)first=count-1;else if(place==1||place==2)first=group*5;else {caption=0xced8931du;first=place==3||place==4?group*5+1:group*5-2;second=first+1;}
        const memory::GameFormatArgument args[]{memory::GameFormatArgument::Word(first),memory::GameFormatArgument::Word(second)};Text(p,0x68215623u,Format(text_->LookupExact(caption),args),*text_);}
    const memory::GameFormatArgument cashArgs[]{memory::GameFormatArgument::Number(row.cash)};Text(p,0x0013c45eu,Format("%$0.0f",cashArgs),*text_);
    if(mapReady_&&!map_.Select(&row.event,error_))return;
}
void NativeChallengeSeriesScreen::RefreshVisuals(){if(!package_||!Selected())return;auto& p=*package_;
    for(unsigned i=0;i<12;++i)if(auto* mark=p.FindHash(Hash("CHECK_"+std::to_string(i+1)))) {
        const auto index=first_+i;const bool used=index<rows_.size()&&(rows_[index].event.locked||rows_[index].won);
        const unsigned script=used?0x5079c8f8u:0x0016a259u;
        if(mark->currentScriptHash!=script)mark->SelectScript(script);
        Visible(p,mark->hash,used);
    }
    // The installed PC package has its own Back/Tutorial controls; the
    // inherited generic Back plate has no key image and remains suppressed.
    const unsigned back=p.FindHash(0x4170d571u)?0x4170d571u:0xc0a32823u;
    if(back!=0xc0a32823u)Visible(p,0xc0a32823u,false);
    for(unsigned key:{back,0x12fd7d4au}) {
        const bool show=key==back||Selected()->event.nameHash==0;
        if(auto* control=p.FindHash(key)) {
            const unsigned script=show?0x001ca7c0u:0x0016a259u;
            if(control->currentScriptHash!=script)control->SelectScript(script);
            Visible(p,key,show);
        }
    }
    // SelectDatum_593250 attaches the chosen image through 515E90. Its
    // shared cursor keeps the authored first-cell offset in parent space.
    auto* cursor=p.FindHash(0x06745352u);const auto* first=p.FindHash(Hash("EVENT_ICON_1"));
    const auto* selected=p.FindHash(Hash("EVENT_ICON_"+std::to_string(selected_-first_+1)));
    if(cursor&&first&&selected&&cursor->slots.size()>0x20/4) {
        const auto a=World(p,*first),b=World(p,*selected);
        const auto parent=cursor->parent<p.Objects().size()?World(p,p.Objects()[cursor->parent]):Identity();
        const float determinant=parent[0]*parent[5]-parent[1]*parent[4];
        if(std::isfinite(determinant)&&std::fabs(determinant)>1e-10f) {
            const float dx=b[12]-a[12],dy=b[13]-a[13];
            cursor->slots[0x1c/4]=std::bit_cast<unsigned>(Authored(*cursor,0x1c)+(dx*parent[5]-dy*parent[4])/determinant);
            cursor->slots[0x20/4]=std::bit_cast<unsigned>(Authored(*cursor,0x20)+(dy*parent[0]-dx*parent[1])/determinant);
            cursor->flags|=0x00400000u;
        }
    }
}
unsigned NativeChallengeSeriesScreen::ButtonGuid(unsigned hit)const {if(!package_)return 0;const auto* o=package_->FindGuid(hit);while(o){if(o->hash==0xc0a32823u||o->hash==0x4170d571u||(o->hash==0x12fd7d4au&&Selected()->event.nameHash==0))return o->guid;for(unsigned i=1;i<=12;++i)if(o->hash==Hash("EVENT_ICON_"+std::to_string(i))&&first_+i-1<rows_.size())return o->guid;o=o->parent<package_->Objects().size()?&package_->Objects()[o->parent]:nullptr;}return 0;}
void NativeChallengeSeriesScreen::BeginLeave(){if(!leaving_){leaving_=true;events_.push_back({0xcb1aa27fu});}}
bool NativeChallengeSeriesScreen::HandleMessage(MainMenuEvent event){if(!package_)return false;if(leaving_){if(event.message==0xe1fde1d1u)transition_={"MainMenu.fng"};return true;}if(dialog_.Active()){dialog_.Input(event);return true;}const auto hit=ButtonGuid(event.first);if(hit){if(package_->FindGuid(hit)->hash==0xc0a32823u||package_->FindGuid(hit)->hash==0x4170d571u){if(event.message==0x0c407210u)BeginLeave();return true;}if(package_->FindGuid(hit)->hash==0x12fd7d4au){if(event.message==0x0c407210u)return HandleMessage({0xc519bfc3u});return true;}for(unsigned i=1;i<=12;++i)if(package_->FindHash(Hash("EVENT_ICON_"+std::to_string(i)))->guid==hit){Select(first_+i-1);break;}}
    switch(event.message){case 0x911ab364u:BeginLeave();return true;case 0xc98356bau:return true;case 0x9120409eu:if(selected_%4)Select(selected_-1);return true;case 0xb5971bf1u:if(selected_%4<3)Select(selected_+1);return true;case 0x911c0a4bu:if(selected_>=4)Select(selected_-4);return true;case 0x72619778u:Select(selected_+4);return true;
    case 0xc519bfc3u:
        // ChallengeSeriesScreen::Notify 7AE680 publishes the Tollbooth
        // request through SetPrompt 525D50 and restores this preview on EOF.
        if(Selected()->event.nameHash==0){
            if(auto* preview=package_->FindHash(0x99344537u))preview->SelectScript(0x0016a259u);
            tutorialRequested_=true;
        }
        return true;
    case 0xc3960eb9u:TutorialFinished();return true;
    case 0x0c407210u:if(!Selected()->event.locked)return dialog_.OpenConfirmation(*registry_,*text_,0x77cf03c5u,error_);return true;default:return false;}}
void NativeChallengeSeriesScreen::Update(float seconds){
    dialog_.AdvanceSeconds(seconds);
    if(const auto action=dialog_.TakeAction();action&&choosingTransmission_){
        choosingTransmission_=false;
        if(*action==0x5f5e3886u||*action==0x1a2826e1u){
            manualTransmission_=*action==0x5f5e3886u;
            launchManual_=manualTransmission_;launch_=Selected()->event;
        }
    }
    if(const auto answer=dialog_.TakeAnswer();answer&&*answer){
        choosingTransmission_=dialog_.OpenTransmission(*registry_,*text_,manualTransmission_,error_);
    }
    if(mapReady_)map_.Update(seconds);RefreshVisuals();
}
MainMenuTransition NativeChallengeSeriesScreen::TakeTransition(){return std::exchange(transition_,{});}
std::optional<race::native::NativeQuickRaceEvent> NativeChallengeSeriesScreen::TakeLaunchRequest(){return std::exchange(launch_,{});}
bool NativeChallengeSeriesScreen::TakeTutorialRequest(){return std::exchange(tutorialRequested_,false);}
void NativeChallengeSeriesScreen::TutorialFinished(){if(package_)if(auto* preview=package_->FindHash(0x99344537u))preview->SelectScript(0x001744b3u);}
}
