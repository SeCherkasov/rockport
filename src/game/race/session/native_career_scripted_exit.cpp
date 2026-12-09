#include "game/race/session/native_career_scripted_exit.h"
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
struct NativeCareerScriptedExit::Impl {
    std::vector<NativeCareerScriptedTrigger> triggers;
    unsigned kill=0,bail=0,phone=0,phoneId=0,eventHash=0;
    float sabotage=0,backupPeriod=0,blownPeriod=0;
    EventTimer backup{},eblown{};
    std::string backupName,blownName,outro;
    bool ready=false,phoneArmed=true,sabotagePending=false,observedBlown=false,postrace=false,outroWaiting=false,done=false;
    bool physicalTriggers=false;
    std::vector<bool> touching;
    NativeCareerScriptedExitEvents events;
    void Start(EventTimer&timer,std::string_view name,float period){timer.Initialize();timer.period=period;std::copy_n(name.data(),std::min(name.size(),sizeof timer.name-1),timer.name);timer.active=1;}
    void Timer(const EventTimerNotification& notice){
        if(notice.name==backupName){backup.active=0;backup.elapsed=0;sabotagePending=true;}
        else if(notice.name==blownName){eblown.active=0;eblown.elapsed=0;postrace=true;events.fade=true;events.enterPostRace=true;}
    }
};
NativeCareerScriptedExit::NativeCareerScriptedExit():impl_(std::make_unique<Impl>()){}
NativeCareerScriptedExit::~NativeCareerScriptedExit()=default;
bool NativeCareerScriptedExit::Load(const std::filesystem::path&root,const NativeQuickRaceEvent&event,std::string&error,const NativeRaceRoute*route){
    attrib::NativeAttributeAccess attrs;
    if(!attrs.image.Load(root/"GLOBAL/gameplay.bin","gpcore",error))return false;
    attrib::NativeAttributeImage vault;if(!vault.Load(root/"GLOBAL/gameplay.bin",event.vault,error))return false;attrs.Append(std::move(vault));
    const auto* activity=attrs.image.Find(0x5cea9d46u,event.collectionKey);
    if(!activity||!attrs.Flag(*activity,0x8cb01abfu)||!attrs.Flag(*activity,0x40f9929fu)||attrs.Number(*activity,0x64273c71u)){
        error="scripted exit requires the final authored DDay activity";return false;
    }
    auto next=std::make_unique<Impl>();const auto name=attrs.Text(*activity,0x3e225ec1u);
    next->eventHash=HashString(attrs.Text(*activity,0xa78403ecu).c_str());
    next->outro=attrs.Text(*activity,HashString("OutroMovie"));
    // outro_message_stateenter compares the signed message ID with -1;
    // zero is a real message ID. The final authored activity uses -1.
    if(!attrs.Text(*activity,HashString("OutroNIS")).empty()||attrs.Number(*activity,HashString("OutroMessageID"))!=0xffffffffu){error="final DDay exit requires its authored outro NIS/message owner";return false;}
    std::vector<Prototype> scripts;std::unordered_set<std::size_t> loaded;
    for(const auto& c:attrs.image.collections){const auto blob=attrs.Value(c,0x9a4a020au);if(blob==attrib::NativeAttributeImage::Missing||!loaded.insert(blob).second)continue;
        Prototype p;std::string failure;if(!ReadScript(attrs,c,p,failure)){if(!failure.empty()){error=std::move(failure);return false;}continue;}
        if(p.nested.size()==1)scripts.push_back(std::move(p.nested.front()));
    }
    for(const auto&p:scripts)if(p.Has("Sender")&&p.Has("IsPlayer")&&p.Has("SabotageEngine")&&p.Has("NoNewPursuitsOrCops")){
        const auto kill=Method(p,"SabotageEngine"),bail=Method(p,"NoNewPursuitsOrCops"),timer=Method(p,"SetTimer"),call=Method(p,"ECellCall");
        if(!kill||!bail||!timer||!call)continue;
        const auto* delay=Argument(p,*kill,2);const auto* timerName=Argument(p,*timer,1);const auto* period=Argument(p,*timer,2);const auto* callId=Argument(p,*call,1);
        if(!delay||delay->kind!=3||!timerName||timerName->kind!=4||!period||period->kind!=3||!callId||callId->kind!=3||!std::isfinite(callId->number)||callId->number<0||callId->number>65535)continue;
        next->kill=ChildBefore(p,*kill,attrs,name);next->bail=ChildBefore(p,*bail,attrs,name);next->phone=ChildBefore(p,*timer,attrs,name);
        next->sabotage=delay->number;next->backupName=timerName->text;next->backupPeriod=period->number;next->phoneId=unsigned(callId->number);
    }
    bool jump=false;
    for(const auto&p:scripts){
        if(p.Has("JumpToCarLot"))jump=true;
        if(p.Has("Name")&&p.Has("Fade")&&p.Has("ChangeState")&&p.Has("SabotageEngine")){
            const auto method=Method(p,"ChangeState");if(!method)continue;
            // The preceding KillTimer argument is the timer selecting this
            // postrace branch, as in the original notifytimer_2 bytecode.
            const auto kill=Method(p,"KillTimer");if(!kill)continue;const auto* timer=Argument(p,*kill,1);if(timer&&timer->kind==4)next->blownName=timer->text;
        }
    }
    for(const auto&p:scripts)if(p.Has("SetTimer")&&p.constants.size()==4){const auto method=Method(p,"SetTimer");if(!method)continue;const auto*timer=Argument(p,*method,1);const auto*period=Argument(p,*method,2);
        if(timer&&timer->kind==4&&timer->text==next->blownName&&period&&period->kind==3)next->blownPeriod=period->number;}
    if(!next->kill||!next->bail||!next->phone||!jump||!(next->sabotage>0)||!(next->backupPeriod>0)||!(next->blownPeriod>0)||next->backupName.size()>19||next->blownName.size()>19){error="missing executable final DDay handler prerequisites";return false;}
    for(unsigned key:{next->kill,next->bail,next->phone}){const auto*c=attrs.image.Find(0x5cea9d46u,key);const auto at=attrs.Value(*c,0x9f743a0eu);if(!attrs.image.Range(at,12)){error="scripted-exit trigger has no authored placement";return false;}
        NativeCareerScriptedTrigger trigger;trigger.key=key;std::memcpy(trigger.position.data(),attrs.image.bytes.data()+at,12);
        trigger.rotation=std::bit_cast<float>(attrs.Number(*c,0x5a6a57c6u));trigger.width=std::bit_cast<float>(attrs.Number(*c,0x5816c1fcu));
        if(route&&!route->ReadPlacement(key,trigger.pose,error))return false;
        next->triggers.push_back(trigger);}
    next->physicalTriggers=route!=nullptr;next->touching.resize(next->triggers.size());
    next->backup.Initialize();next->eblown.Initialize();next->ready=true;impl_=std::move(next);error.clear();return true;
}
std::span<const NativeCareerScriptedTrigger> NativeCareerScriptedExit::Triggers()const{return impl_->triggers;}
void NativeCareerScriptedExit::TriggerEnter(unsigned key,bool player){
    auto&s=*impl_;if(!s.ready||!player||s.postrace)return;
    if(key==s.kill){s.backup.active=0;s.backup.elapsed=0;s.sabotagePending=true;}
    else if(key==s.phone&&s.phoneArmed){s.phoneArmed=false;s.Start(s.backup,s.backupName,s.backupPeriod);s.events.phoneCall=true;s.events.phoneCallId=s.phoneId;}
    else if(key==s.bail){s.events.bailPursuit=true;s.events.suppressNewPursuits=true;}
}
bool NativeCareerScriptedExit::Step(float seconds,car::NativeDrivingVehicle&player,std::string&error){
    auto&s=*impl_;if(!s.ready||!std::isfinite(seconds)||seconds<0){error="invalid final DDay scripted-exit step";return false;}
    if(s.physicalTriggers&&!s.postrace){
        for(unsigned n=0;n<s.triggers.size();++n){const auto& marker=s.triggers[n];
            const bool touches=NativeVehicleTouchesRaceTrigger(player,marker.pose,seconds);
            if(touches&&!s.touching[n])TriggerEnter(marker.key,true);
            s.touching[n]=touches;
        }
    }
    const EventTimerNotificationTarget target{&s,[](void*p,const EventTimerNotification&n){static_cast<Impl*>(p)->Timer(n);}};
    s.backup.Update(seconds,target);s.eblown.Update(seconds,target);
    if(s.sabotagePending){player.SabotageEngine(s.sabotage);s.sabotagePending=false;}
    if(!s.observedBlown&&player.EngineBlown()){s.observedBlown=true;s.Start(s.eblown,s.blownName,s.blownPeriod);}
    error.clear();return true;
}
bool NativeCareerScriptedExit::MarkPostRaceProfile(std::span<const std::uint8_t> profile,std::vector<std::uint8_t>&output,std::string&error)const{
    constexpr unsigned profileBytes=(48+0x825)*19+0x59f9,score=0x4289;
    const auto&s=*impl_;
    if(!s.postrace||!s.observedBlown||profile.size()!=profileBytes){error="DDay score requires the actual engine-blown postrace transition";return false;}
    const unsigned count=Word(profile,score);if(count>300){error="invalid DDay profile score count";return false;}
    unsigned row=0;for(unsigned i=0;i<count;++i){const unsigned at=score+4+i*16,key=Word(profile,at);if(key==s.eventHash||key==0){row=at;break;}}
    if(!row){error="no saved score row for final DDay activity";return false;}
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    // EnterPostRaceFlow611F20 -> PublishOutro: claim score bit2 even though
    // the scripted engine failure did not produce an ordinary winning result.
    const unsigned flags=Word(next,row+4)|2u;std::memcpy(next.data()+row,&s.eventHash,4);std::memcpy(next.data()+row+4,&flags,4);
    hash::Md5 digest{};digest.state[0]=0x67452301u;digest.state[1]=0xefcdab89u;digest.state[2]=0x98badcfeu;digest.state[3]=0x10325476u;
    hash::Md5Update(&digest,reinterpret_cast<const char*>(next.data()+16),int(next.size()-32));const auto* signature=hash::Md5Digest(&digest);
    if(!signature){error="cannot sign final DDay score profile";return false;}
    std::copy_n(signature,16,next.end()-16);output=std::move(next);error.clear();return true;
}
void NativeCareerScriptedExit::FlowReadyForOutro(){auto&s=*impl_;if(!s.postrace||s.outroWaiting||s.done)return;if(s.outro.empty()){s.events.carLot=true;s.done=true;}else{s.outroWaiting=true;s.events.playOutroMovie=true;s.events.movie=s.outro;}}
void NativeCareerScriptedExit::MovieFinished(std::string_view movie){auto&s=*impl_;if(s.outroWaiting&&!s.done&&movie==s.outro){s.done=true;s.events.carLot=true;}}
NativeCareerScriptedExitEvents NativeCareerScriptedExit::TakeEvents(){auto result=std::move(impl_->events);impl_->events={};return result;}
bool NativeCareerScriptedExit::PostRace()const{return impl_->postrace;}
bool NativeCareerSafehouseDrive::Load(const std::filesystem::path& root,std::string& error){
    std::ifstream manifest(platform::BundledAssetPath("manifests/career-intro.txt"));
    std::string line,name;
    while(std::getline(manifest,line)){
        std::istringstream row(line);std::string tag,value,extra;
        if(row>>tag>>value&&tag=="safehouse_activity"){
            if(!name.empty()||(row>>extra)){error="invalid safehouse activity manifest";return false;}
            name=std::move(value);
        }
    }
    if(name.empty()){error="missing authored safehouse activity manifest";return false;}
    attrib::NativeAttributeAccess attributes;
    if(!attributes.image.Load(root/"GLOBAL/gameplay.bin","gpcore",error))return false;
    const unsigned key=HashString(name.c_str());
    const auto* activity=attributes.image.Find(0x5cea9d46u,key);
    if(!activity||!attributes.Flag(*activity,HashString("AutoStart"))){error="safehouse drive is not an authored auto-start activity";return false;}
    const unsigned target=attributes.Number(*activity,HashString("target"));
    const unsigned respawn=attributes.Number(*activity,HashString("RespawnMarker"));
    if(!target||!respawn||!attributes.image.Find(0x5cea9d46u,respawn)){
        error="safehouse drive lacks its target or respawn marker";return false;
    }
    NativeRacePose pose;
    if(!ReadNativeRacePlacement(attributes,target,pose,error))return false;
    NativeRacePose mapItem;
    if(!ReadNativeRacePlacement(attributes,attributes.Number(*activity,HashString("MiniMapItem")),mapItem,error))
        return false;
    // Validate the actual executable owner, not just a marker near a house.
    bool ownsIntro=false;
    std::unordered_set<std::size_t> seen;
    for(const auto& c:attributes.image.collections){
        const auto at=attributes.Value(c,0x9a4a020au);
        if(at==attrib::NativeAttributeImage::Missing||!seen.insert(at).second)continue;
        Prototype script;std::string failure;
        if(!ReadScript(attributes,c,script,failure)){
            if(!failure.empty()){error=std::move(failure);return false;}
            continue;
        }
        const auto check=[&](auto&& self,const Prototype& p)->void{
            if(p.Has("DoSafeHouseIntro")&&p.Has("RespawnMarker"))ownsIntro=true;
            for(const auto& child:p.nested)self(self,child);
        };
        check(check,script);
    }
    if(!ownsIntro){error="safehouse drive requires its executable intro handler";return false;}
    activity_=key;respawn_=respawn;target_=pose;mapItem_=mapItem;arrived_=pending_=false;error.clear();return true;
}
void NativeCareerSafehouseDrive::Step(float seconds,const car::NativeDrivingVehicle& player){
    if(activity_&&!arrived_&&NativeVehicleTouchesRaceTrigger(player,target_,seconds))arrived_=pending_=true;
}
bool NativeCareerSafehouseDrive::TakeArrival(std::uint32_t& respawnKey){
    if(!pending_)return false;
    pending_=false;respawnKey=respawn_;return true;
}
}
