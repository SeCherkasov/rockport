#include "game/race/session/native_career_final_pursuit.h"
#include "game/race/session/native_race_police_spawns.h"
#include "game/math/legacy/rawmath.h"
#include <utility>
#include "game/attrib/images/native_attribute_access.h"
#include "game/car/vehicles/native_driving_vehicle.h"
#include "game/file/archives/block_decompression.h"
#include "game/race/events/event_timer.h"
#include "game/hash/md5.h"
#include "game/car/physics/collision_geometry.h"
#include "game/math/precision_arithmetic.h"
#include "core/hash.h"
#include "platform/game_directory.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <optional>
#include <unordered_set>

namespace nfs::race::native {
namespace {
using Bytes=std::span<const unsigned char>;
using Collection=attrib::NativeAttributeImage::Collection;
unsigned Word(Bytes b,std::size_t p){unsigned v=0;if(p<=b.size()&&b.size()-p>=4)std::memcpy(&v,b.data()+p,4);return v;}
struct Constant {unsigned kind=0;float number=0;std::string text;};
struct Prototype {
    std::vector<Constant> constants;
    std::vector<unsigned> code;
    std::vector<Prototype> nested;
    bool Has(std::string_view text)const{return std::any_of(constants.begin(),constants.end(),[&](const auto& c){return c.kind==4&&c.text==text;});}
};
// BinaryPrototypeLoading reads these same Lua5.0 sections. This bounded
// reader borrows only authored constants/instructions for the assigned native
// handler; it neither executes arbitrary bytecode nor creates a second VM.
struct ChunkReader {
    Bytes bytes;std::size_t cursor=18;bool valid=true;
    unsigned Read(){if(!valid||cursor>bytes.size()||bytes.size()-cursor<4){valid=false;return 0;}const auto v=Word(bytes,cursor);cursor+=4;return v;}
    unsigned Byte(){if(cursor>=bytes.size()){valid=false;return 0;}return bytes[cursor++];}
    std::string Text(){const auto n=Read();if(!n)return {};if(n>bytes.size()-std::min(cursor,bytes.size())){valid=false;return {};}std::string s(reinterpret_cast<const char*>(bytes.data()+cursor),n-1);cursor+=n;return s;}
    bool Count(unsigned n) {return valid&&n<=bytes.size();}
    bool ReadPrototype(Prototype& p,unsigned depth=0){
        if(depth>8)return false;
        Text();Read();for(unsigned i=0;i<4;++i)Byte();
        auto n=Read();if(!Count(n)||n>(bytes.size()-std::min(cursor,bytes.size()))/4)return false;cursor+=n*4;
        n=Read();if(!Count(n))return false;for(unsigned i=0;i<n&&valid;++i){Text();Read();Read();}
        n=Read();if(!Count(n))return false;for(unsigned i=0;i<n&&valid;++i)Text();
        n=Read();if(!Count(n))return false;
        for(unsigned i=0;i<n&&valid;++i){Constant c;c.kind=Byte();if(c.kind==3)c.number=std::bit_cast<float>(Read());else if(c.kind==4)c.text=Text();else if(c.kind!=0)return false;p.constants.push_back(std::move(c));}
        n=Read();if(!Count(n))return false;
        for(unsigned i=0;i<n&&valid;++i){p.nested.emplace_back();if(!ReadPrototype(p.nested.back(),depth+1))return false;}
        n=Read();if(!Count(n)||n>(bytes.size()-std::min(cursor,bytes.size()))/4)return false;
        for(unsigned i=0;i<n;++i)p.code.push_back(Read());
        return valid;
    }
};
unsigned Op(unsigned w){return w&63;}unsigned A(unsigned w){return w>>24;}unsigned B(unsigned w){return (w>>15)&511;}unsigned C(unsigned w){return (w>>6)&511;}unsigned Bx(unsigned w){return (w>>6)&262143;}
const Constant* At(const Prototype&p,unsigned index){return index<p.constants.size()?&p.constants[index]:nullptr;}
std::optional<std::size_t> Method(const Prototype&p,std::string_view name){for(std::size_t i=0;i<p.code.size();++i){auto w=p.code[i];const auto*c=Op(w)==6&&C(w)>=250?At(p,C(w)-250):Op(w)==5?At(p,Bx(w)):nullptr;if(c&&c->kind==4&&c->text==name)return i;}return {};}
const Constant* Argument(const Prototype&p,std::size_t method,unsigned index){
    const unsigned reg=A(p.code[method]);const Constant* result=nullptr;
    for(std::size_t i=method+1;i<p.code.size();++i){const auto w=p.code[i];if(Op(w)==25&&A(w)==reg)return result;if(A(w)==reg+index&&Op(w)==1)result=At(p,Bx(w));}
    return nullptr;
}
unsigned ChildBefore(const Prototype&p,std::size_t at,const attrib::NativeAttributeAccess&a,const std::string&name){
    while(at){const auto w=p.code[--at];if(Op(w)!=6||B(w)!=0||C(w)<250)continue;const auto*c=At(p,C(w)-250);if(!c||c->kind!=4)continue;
        const unsigned key=HashString((name+"/"+c->text).c_str());if(a.image.Find(0x5cea9d46u,key))return key;}
    return 0;
}
bool ReadScript(const attrib::NativeAttributeAccess&a,const Collection&c,Prototype&out,std::string&error){
    const auto blob=a.Value(c,0x9a4a020au);if(!a.image.Range(blob,8))return false;
    const auto size=a.image.Word(blob);
    const auto data=a.image.Pointer(blob+4);
    if(!size)return false;
    if(!a.image.Range(data,size)){error="invalid scripted-exit Lua blob";return false;}
    Bytes bytes(a.image.bytes.data()+data,size);std::vector<unsigned char> decoded;
    if(size>=16&&Word(bytes,0)==0x46465548u){
        const auto plain=Word(bytes,8),stored=Word(bytes,12);
        if(bytes[4]!=1||bytes[5]!=16||plain>1024*1024||stored>size-16){error="invalid scripted-exit HUFF blob";return false;}
        decoded.resize(plain);
        if(file::HuffmanDecoder::DecodeBoundedWithSkip(bytes.data()+16,stored,decoded.data(),plain,0)<0){error="cannot decode scripted-exit Lua handler";return false;}
        bytes=decoded;
    }else if(size>=16&&Word(bytes,0)==0x5a4c444au){
        const auto plain=Word(bytes,8),stored=Word(bytes,12);
        if(bytes[4]!=2||bytes[5]!=16||plain>1024*1024||stored>size||stored<18){error="invalid scripted-exit JDLZ blob";return false;}
        decoded.resize(plain);
        if(file::JdlzDecoder::Decode(bytes.data(),decoded.data())<0){error="cannot decode scripted-exit JDLZ handler";return false;}
        bytes=decoded;
    }
    const unsigned char header[]{27,'L','u','a',0x50,1,4,4,4,6,8,9,9,4};
    if(bytes.size()<18||std::memcmp(bytes.data(),header,sizeof header)){error="unsupported scripted-exit Lua chunk";return false;}
    ChunkReader reader{bytes};return reader.ReadPrototype(out)&&reader.cursor==bytes.size();
}
}
bool NativeCareerFinalPursuit::Load(const NativeRaceRoute& route,const NativeQuickRaceEvent& event,std::string& error){
    const auto& a=route.Attributes();const auto* activity=a.image.Find(0x5cea9d46u,event.collectionKey);
    if(!activity||event.type!=8||!a.Flag(*activity,0x4393f69bu)||!a.Flag(*activity,0x2b1f54f6u)){
        error="final pursuit requires its authored epic activity";return false;
    }
    NativeCareerFinalPursuit next;
    if(!ReadNativeRacePoliceSpawns(a,*activity,next.cops_,error))return false;
    const auto name=a.Text(*activity,0x3e225ec1u);
    const auto placement=[&](std::string_view child,NativeRacePose& out){return route.ReadPlacement(HashString((name+"/"+std::string(child)).c_str()),out,error);};
    if(!placement("win_trigger",next.triggers_[0])||!placement("lose_trigger",next.triggers_[1])||
       !placement("barrier_area",next.triggers_[2])||!placement("win_nis_marker",next.endingMarker_))return false;
    next.heat_=float(std::bit_cast<int>(a.Number(*activity,0xe4211f4fu)));
    next.maximumHeat_=std::bit_cast<float>(a.Number(*activity,0xf5a03629u));
    std::unordered_set<std::size_t> loaded;
    bool tick=false,trigger=false,finish=false;
    for(const auto& c:a.image.collections){
        const auto blob=a.Value(c,0x9a4a020au);
        if(blob==attrib::NativeAttributeImage::Missing||!loaded.insert(blob).second)continue;
        Prototype root;std::string failure;
        if(!ReadScript(a,c,root,failure)){if(!failure.empty()){error=std::move(failure);return false;}continue;}
        if(root.nested.size()!=1)continue;
        const auto& p=root.nested.front();
        if(root.Has("stategraph_basicrace_prerace_handler_stateexit")){
            const auto camera=Method(p,"SetGenericCamera");
            const auto force=Method(p,"ForceAIControl");
            const auto* group=camera?Argument(p,*camera,1):nullptr;
            const auto* name=camera?Argument(p,*camera,2):nullptr;
            const auto* selector=force?Argument(p,*force,1):nullptr;
            if(!group||group->kind!=4||!name||name->kind!=4||
               !selector||selector->kind!=3||selector->number!=0){
                error="unsupported prerace camera/player control handler";return false;
            }
            next.startCameraGroup_=group->text;next.startCameraName_=name->text;
        }
        if(p.Has("DoneCrossCall")&&p.Has("DoneMiaCall")&&p.Has("NavigatePlayerTo")){
            // The constants belong to the executable notifysimtick_3 handler.
            // Retain its strict LT polarity: elapsed>delay AND distance>reach.
            if(p.constants.size()!=19||p.code.size()!=56){error="unsupported epic tick handler";return false;}
            for(unsigned index:{2u,5u,6u,12u,13u})if(p.constants[index].kind!=3){error="invalid epic tick constants";return false;}
            next.crossDelay_=p.constants[2].number;next.crossCall_=unsigned(p.constants[5].number);
            next.miaDelay_=p.constants[6].number;next.distance_=p.constants[12].number;next.miaCall_=unsigned(p.constants[13].number);
            next.door_=p.constants[15].text;tick=true;
        }
        if(p.Has("PlayerHasWon")&&p.Has("TotalRacer")&&p.Has("SimableAngle")){
            if(p.constants.size()!=31||p.code.size()!=95||p.constants[6].kind!=3||p.constants[11].kind!=3){error="unsupported epic trigger handler";return false;}
            next.speed_=p.constants[6].number;next.alignment_=p.constants[11].number;
            const auto play=Method(p,"Play");const auto* scene=play?Argument(p,*play,2):nullptr;
            if(!scene||scene->kind!=4){error="epic jump has no authored ending scene";return false;}
            next.ending_=scene->text;trigger=true;
        }
        if(p.Has("PlayerHasWon")&&p.Has("ChallengeComplete")&&p.Has("NotifyRaceFinished")&&!p.Has("PassedMilestone"))finish=true;
    }
    if(!tick||!trigger||!finish||next.ending_.empty()||next.door_.empty()||
       next.startCameraGroup_.empty()||next.startCameraName_.empty()||
       !(next.heat_>=1)||!(next.maximumHeat_>=next.heat_)||!(next.speed_>0)||!(next.distance_>0)){
        error="missing executable epic pursuit prerequisites";return false;
    }
    *this=std::move(next);error.clear();return true;
}
void NativeCareerFinalPursuit::Observe(float seconds,const float* position,const float* forward,float speedKmh,
        std::span<const bool,3> contacts){
    if(winning_||complete_||failed_)return;
    clock_=float(math::Calculation(clock_)+seconds);
    if(clock_>crossDelay_&&!crossDone_){crossDone_=true;events_.calls.push_back(crossCall_);}
    const auto& destination=triggers_[2].position;
    const float distance=math::WithPrecision([&]<class Real>{
        const auto z=Real(position[2])-destination[2],x=Real(position[0])-destination[0],y=Real(position[1])-destination[1];
        const float squared=math::StoreCalculation32(z*z+x*x+y*y);
        return math::StoreCalculation32(math::SquareRootRaw(squared));
    });
    if(clock_>miaDelay_&&!miaDone_&&distance>distance_){
        miaDone_=true;events_.calls.push_back(miaCall_);events_.openDoor=true;events_.showDestination=true;
    }
    // triggerenter_23 handles an actual sender contact, independently of
    // whether the destination icon has been revealed. Do not invent a timer
    // prerequisite for the win trigger.
    if(contacts[0]&&!touching_[0]){
        const auto& target=triggers_[0].forward;
        const float dot=math::WithPrecision([&]<class Real>{return math::StoreCalculation32(
            Real(target[2])*forward[2]+Real(target[0])*forward[0]+Real(forward[1])*target[1]);});
        if(speedKmh>=speed_&&dot>=alignment_){winning_=true;events_.playEnding=true;}
    }
    if(contacts[1]&&!touching_[1]&&!winning_){failed_=true;events_.totalled=true;}
    if(contacts[2]&&!touching_[2])events_.hideDestination=true;
    std::copy(contacts.begin(),contacts.end(),touching_.begin());
}
bool NativeCareerFinalPursuit::Step(float seconds,const car::NativeDrivingVehicle& player,std::string& error){
    if(!std::isfinite(seconds)||seconds<0){error="invalid epic pursuit step";return false;}
    std::array<bool,3> contacts{};
    for(unsigned i=0;i<contacts.size();++i)contacts[i]=NativeVehicleTouchesRaceTrigger(player,triggers_[i],seconds);
    const auto& state=player.State();
    const float speed=math::WithPrecision([&]<class Real>{return math::StoreCalculation32(Real(state.speed)*Real(3.6f));});
    Observe(seconds,state.body.data()+12,state.body.data()+8,speed,contacts);error.clear();return true;
}
void NativeCareerFinalPursuit::EndingComplete(){if(winning_&&!failed_)complete_=true;}
NativeFinalPursuitEvents NativeCareerFinalPursuit::TakeEvents(){return std::exchange(events_,{});}
}

#include "game/frontend/garage/native_initial_car_database.h"
#include "game/frontend/garage/native_car_performance.h"
#include "game/frontend/engine/native_frontend_storage_flow.h"
#include "game/race/session/native_career_rival.h"
namespace nfs::race::native {
bool NativeFinalPursuitPending(std::span<const std::uint8_t> profile,bool& output,std::string& error){
    if(profile.size()!=frontend::native::NativeProfileImage::SerializedBytes){error="career resume requires a complete profile";return false;}
    bool pending=false;
    // ResumeCareer57F570 checks the saved 1.2.3 claim only while4000 is
    // clear. Bin16 retains its independent prologue resume branch.
    if(profile[0x4014]!=16&&!(Word(profile,0x401b)&0x4000u)){
        std::vector<NativeRaceScore> scores;
        if(!NativeQuickRaceCatalog::ReadProfileScores(profile,scores,error))return false;
        const unsigned prior=HashString("1.2.3");
        const auto* score=FindNativeRaceScore(scores,prior);
        pending=score && (score->flags&2u);
    }
    output=pending;error.clear();return true;
}
bool PrepareNativeFinalPursuitLaunch(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
        NativeRaceLaunch& launch,std::vector<std::uint8_t>& output,std::string& error){
    if(profile.size()!=frontend::native::NativeProfileImage::SerializedBytes||profile[0x4014]!=1||
       launch.mode!=NativeDriveMode::CareerRace||launch.event.eventId!="1.8.1"){
        error="epic setup requires the actual final blacklist activity";return false;
    }
    NativeRaceRoute route;if(!route.LoadGeometry(root,launch.event,error))return false;
    NativeCareerFinalPursuit owner;if(!owner.Load(route,launch.event,error))return false;
    const auto& a=route.Attributes();const auto* event=a.image.Find(0x5cea9d46u,launch.event.collectionKey);
    NativeRaceLaunch next=launch;
    if(!frontend::native::ReadNativePresetCarRide(root,a.Text(*event,0xc0eeb909u),next.ride,error))return false;
    if(!ApplyNativePlayerStartupRate(root,a.Number(*event,0xfb42c0b9u),next,error))return false;
    auto changed=std::vector<std::uint8_t>(profile.begin(),profile.end());
    unsigned flags=Word(profile,0x401b),selected=Word(profile,0x4010);
    if(!(flags&0x100000u)){
        frontend::native::NativePlayerCarRide award;
        if(!frontend::native::ReadNativePresetCarRide(root,0x03a94520u,award,error)||
           !ApplyNativeCareerPresetAward(profile,award,selected,changed,error))return false;
        flags|=0x100000u;
        std::memcpy(changed.data()+0x4010,&selected,4);std::memcpy(changed.data()+0x401b,&flags,4);
        if(!frontend::native::NativeProfileImage::Sign(changed)){error="cannot sign final pursuit setup";return false;}
    }
    next.hudCarRecordKey=selected;next.playerCarKey=next.ride.physicsKey;
    next.ride.hasCareerHeat=true;next.ride.heat=owner.Heat();next.opponents=0;next.cops=true;
    const auto& start=route.Points().front();auto& spawn=next.spawn.emplace();
    spawn.transform[0]=spawn.transform[10]=start.forward[2];
    spawn.transform[2]=-start.forward[0];spawn.transform[8]=start.forward[0];
    std::copy(start.position.begin(),start.position.end(),spawn.transform.begin()+12);
    const float speed=std::bit_cast<float>(a.Number(*event,0x3a0e4b19u));
    if(!std::isfinite(speed)||speed<0){error="invalid epic pursuit initial speed";return false;}
    next.initialPlayerSpeed=speed;
    launch=std::move(next);output=std::move(changed);error.clear();return true;
}
bool ApplyNativeFinalPursuitEnd(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
        const NativeQuickRaceCatalog& catalog,std::vector<std::uint8_t>& output,std::string& error){
    NativeRivalChallenge challenge;
    if(!ReadNativeRivalChallenge(root,profile,catalog,1,challenge,error)||!challenge.completed||
       challenge.races.empty()||challenge.races.back().eventId!="1.8.1"){
        error="career ending requires all authored Razor activities including the physical epic escape";return false;
    }
    auto changed=std::vector<std::uint8_t>(profile.begin(),profile.end());
    const unsigned flags=Word(profile,0x401b)|0x4000u;
    std::memcpy(changed.data()+0x401b,&flags,4);
    if(!frontend::native::NativeProfileImage::Sign(changed)){error="cannot sign final career claim";return false;}
    output=std::move(changed);error.clear();return true;
}
}
