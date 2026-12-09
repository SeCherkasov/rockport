#include "game/race/session/native_career_rival.h"
#include "game/race/session/native_career_milestones.h"
#include "game/ai/pursuit/native_pursuit_policy.h"
#include "game/attrib/images/native_attribute_access.h"
#include "game/attrib/vaults/gameplay_saved_block.h"
#include "game/hash/md5.h"
#include "game/math/precision_arithmetic.h"
#include "core/hash.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
namespace nfs::race::native {
namespace {
constexpr unsigned ProfileBytes=(48+0x825)*19+0x59f9,Gameplay=0x5cea9d46u;
unsigned Word(std::span<const std::uint8_t>p,unsigned at){unsigned v;std::memcpy(&v,p.data()+at,4);return v;}
unsigned Half(std::span<const std::uint8_t>p,unsigned at){return p[at]|unsigned(p[at+1])<<8;}
void Store(std::span<std::uint8_t>p,unsigned at,unsigned v){std::memcpy(p.data()+at,&v,4);}
bool Digest(std::span<const std::uint8_t>p,std::span<std::uint8_t,16>out){
    hash::Md5 md5{};md5.state[0]=0x67452301u;md5.state[1]=0xefcdab89u;md5.state[2]=0x98badcfeu;md5.state[3]=0x10325476u;
    hash::Md5Update(&md5,reinterpret_cast<const char*>(p.data()),int(p.size()));
    const auto* bytes=hash::Md5Digest(&md5);if(!bytes)return false;std::copy_n(bytes,16,out.begin());return true;
}
struct Sections {unsigned info=0,milestones=0,traps=0,bins=0;attrib::GameplaySavedHeader header{};};
bool Locate(std::span<const std::uint8_t> p,Sections& s,std::string& error){
    if(p.size()!=ProfileBytes){error="milestones require a complete career profile";return false;}
    const auto b=p.subspan(16,0x4000);std::memcpy(&s.header,b.data(),sizeof s.header);const auto& h=s.header;
    std::uint8_t digest[16];
    if(h.magic!=0x656d6147u||h.version!=8||!Digest(b.subspan(16),digest)||!std::equal(std::begin(digest),std::end(digest),b.begin())){
        error="invalid signed gameplay block for milestone outcome";return false;
    }
    unsigned at=sizeof h;
    const auto advance=[&](std::uint64_t size){size=(size+15)&~std::uint64_t(15);if(size>b.size()-at)return false;at+=unsigned(size);return true;};
    for(unsigned i=0;i<h.states;++i)if(at>b.size()-8||!advance(std::uint64_t(Word(b,at+4))+8)){error="invalid saved gameplay state span";return false;}
    if(!advance(h.timers*32ull)){error="invalid saved gameplay timers";return false;}
    s.info=at;
    if(!advance(h.milestoneInfo*16ull)){error="invalid saved milestone tracking span";return false;}
    s.milestones=at;
    if(!advance(h.milestones*20ull)){error="invalid saved milestone record span";return false;}
    s.traps=at;
    if(!advance(h.speedTraps*20ull)||!advance((h.counterBits+7ull)/8)){error="invalid saved speed-trap span";return false;}
    s.bins=at;
    if(h.binBytes<4||h.binBytes>b.size()-at||Word(b,at)>(h.binBytes-4)/8){error="invalid saved race-bin span";return false;}
    return true;
}
bool Attributes(const std::filesystem::path& root,unsigned bin,attrib::NativeAttributeAccess& a,std::string& error){
    if(!a.image.Load(root/"GLOBAL/gameplay.bin","gpcore",error))return false;
    std::vector<std::string> vaults;
    for(const auto& c:a.image.collections)if(c.owner==Gameplay&&a.Number(c,0x6ce23062u)==bin){const auto v=a.Text(c,0x93fd9fdau);
        if(!v.empty()&&v!="gpcore"&&std::find(vaults.begin(),vaults.end(),v)==vaults.end())vaults.push_back(v);}
    for(const auto& v:vaults){attrib::NativeAttributeImage im;if(!im.Load(root/"GLOBAL/gameplay.bin",v,error))return false;a.Append(std::move(im));}
    return true;
}
bool FinishMilestoneResult(const std::filesystem::path& root,std::vector<std::uint8_t>& next,
    const Sections& s,unsigned recordKey,unsigned award,std::vector<std::uint8_t>& output,std::string& error){
    auto b=std::span(next).subspan(16,0x4000);
    // RaceBin::RefreshProgress5FD710 counts Reached milestones and triggered
    // speed traps, independently of its ordinary win half-word.
    for(unsigned i=0;i<Word(b,s.bins);++i){const unsigned at=s.bins+4+i*8,bin=Half(b,at);unsigned count=0;
        for(unsigned j=0;j<s.header.milestones;++j){const auto p=s.milestones+j*20;count+=Half(b,p+10)==bin&&b[p+8]==4;}
        for(unsigned j=0;j<s.header.speedTraps;++j){const auto p=s.traps+j*20;count+=Half(b,p+2)==bin&&(b[p]&4u);}
        b[at+4]=count;b[at+5]=count>>8;
    }
    constexpr unsigned cars=0x10+0x59f9+4+0x20+0xf0+0x84;unsigned career=0;
    for(unsigned i=0;i<200;++i)if(Word(next,cars+i*20)==recordKey&&next[cars+i*20+17]<25){career=cars+0x8728+next[cars+i*20+17]*0x38;break;}
    if(!career||next[career]==0xff){error="milestone reward has no live player career car";return false;}
    Store(next,career+0x10,Word(next,career+0x10)+award);
    if(!Digest(b.subspan(16),std::span<std::uint8_t,16>(b.data(),16))||!Digest(std::span(next).subspan(16,next.size()-32),
        std::span<std::uint8_t,16>(next.data()+next.size()-16,16))){error="cannot sign earned milestone outcome";return false;}
    NativeQuickRaceCatalog catalog;if(!catalog.Load(root,error))return false;
    return UnlockNativeCareerRival(root,next,catalog,output,error);
}
}
bool ReadNativeCareerMilestones(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
    unsigned bin,std::vector<NativeCareerMilestone>& output,std::string& error){
    Sections s;if(!Locate(profile,s,error))return false;
    attrib::NativeAttributeAccess a;if(!Attributes(root,bin,a,error))return false;
    attrib::NativeAttributeAccess db;if(!db.image.Load(root/"GLOBAL/attributes.bin","db",error))return false;
    const auto b=profile.subspan(16,0x4000);std::vector<NativeCareerMilestone> rows;
    for(unsigned i=0;i<s.header.milestones;++i){const unsigned at=s.milestones+i*20;if(Half(b,at+10)!=bin)continue;
        NativeCareerMilestone row;row.nameHash=Word(b,at);row.key=Word(b,at+4);row.bin=bin;row.phase=b[at+8];row.flags=b[at+9];
        row.threshold=std::bit_cast<float>(Word(b,at+12));row.reached=std::bit_cast<float>(Word(b,at+16));
        for(unsigned j=0;j<s.header.milestoneInfo;++j)if(Word(b,s.info+j*16)==row.nameHash)row.value=std::bit_cast<float>(Word(b,s.info+j*16+8));
        const auto* c=a.image.Find(Gameplay,row.key);if(!c){error="milestone collection is missing from its bin vault";return false;}
        row.bounty=a.Number(*c,0x8e1904c7u);row.placement=a.Number(*c,0xddf411f5u);
        if(const auto* kind=db.image.Find(0xe4c3d904u,row.nameHash))row.localization=db.Number(*kind,0xdb89ab5cu);
        rows.push_back(row);
    }
    // RapSheetMilestones::BuildRows appends the bin's speed traps after its
    // pursuit milestones. Saved SpeedTrapRecord is also 20 bytes, but its
    // flags/bin prefix differs from MilestoneRecord (5E5890 / 5E5810).
    for(unsigned i=0;i<s.header.speedTraps;++i){const unsigned at=s.traps+i*20;if(Half(b,at+2)!=bin)continue;
        NativeCareerMilestone row;row.speedTrap=true;row.key=Word(b,at+4);row.bin=bin;row.flags=Half(b,at);
        row.phase=!(row.flags&1u)?1u:(row.flags&4u)?4u:2u;
        // LoadAttributes already converted the authored km/h threshold to m/s
        // before serialization. NotifyTriggered stores the reached speed.
        row.threshold=std::bit_cast<float>(Word(b,at+12));row.reached=std::bit_cast<float>(Word(b,at+16));row.value=row.reached;
        const auto* c=a.image.Find(Gameplay,row.key);if(!c){error="speed-trap collection is missing from its bin vault";return false;}
        row.bounty=a.Number(*c,0x8e1904c7u);row.placement=a.Number(*c,0xddf411f5u);row.localization=a.Number(*c,0xdb89ab5cu);
        rows.push_back(row);
    }
    output=std::move(rows);error.clear();return true;
}
bool LoadNativeCareerSpeedCameras(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
        std::vector<NativeCareerSpeedCamera>& output,std::string& error) {
    Sections s;if(!Locate(profile,s,error))return false;
    const auto b=profile.subspan(16,0x4000);
    attrib::NativeAttributeAccess a;
    if(!a.image.Load(root/"GLOBAL/gameplay.bin","gpcore",error))return false;
    std::vector<std::pair<unsigned,unsigned>> enabled;
    for(unsigned i=0;i<s.header.speedTraps;++i){
        const unsigned at=s.traps+i*20;
        if(Half(b,at)&2u)enabled.emplace_back(Word(b,at+4),Half(b,at));
    }
    const auto* group=a.image.Find(Gameplay,HashString("speedtraps"));
    if(!group){error="missing open-world speed trap group";return false;}
    unsigned count=0;a.Value(*group,0x822179d1u,0,&count);
    std::vector<NativeCareerSpeedCamera> cameras;
    for(unsigned i=0;i<count;++i){
        const unsigned key=a.Number(*group,0x822179d1u,i);
        const auto record=std::find_if(enabled.begin(),enabled.end(),[key](const auto& entry){return entry.first==key;});
        if(record==enabled.end())continue;
        const auto* item=a.image.Find(Gameplay,key);
        if(!item){error="missing active speed camera placement";return false;}
        NativeCareerSpeedCamera camera;camera.key=key;camera.completesOnHit=(record->second&1u)!=0;
        camera.thresholdKmh=std::bit_cast<float>(a.Number(*item,0xc3710777u));
        camera.bounty=std::bit_cast<int>(a.Number(*item,0x8e1904c7u));
        camera.radius=std::bit_cast<float>(a.Number(*item,0x39bf8002u));
        if(!std::isfinite(camera.thresholdKmh)||!std::isfinite(camera.radius)||camera.radius<0) {
            error="invalid open-world speed camera attributes";return false;
        }
        if(!ReadNativeRacePlacement(a,key,camera.placement,error))return false;
        cameras.push_back(camera);
    }
    output=std::move(cameras);error.clear();return true;
}
bool ApplyNativeSpeedCameraResult(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
        unsigned recordKey,const NativeCareerSpeedCamera& camera,float speedKmh,
        std::vector<std::uint8_t>& output,std::string& error) {
    Sections s;if(!Locate(profile,s,error))return false;
    if(!std::isfinite(speedKmh)||!(speedKmh>camera.thresholdKmh)){error="speed camera threshold was not exceeded";return false;}
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    auto b=std::span(next).subspan(16,0x4000);
    for(unsigned i=0;i<s.header.speedTraps;++i){
        const unsigned at=s.traps+i*20,flags=Half(b,at);
        if(Word(b,at+4)!=camera.key)continue;
        if(!(flags&2u)){error="speed camera is no longer active";return false;}
        // NotifyTriggered601730 marks the enabled record once. Script
        // TrackValue sees raw km/h; the trap record stores the separate m/s conversion.
        if(flags&1u){
            b[at]=(b[at]&~2u)|4u;
            const float metres=math::WithPrecision([&]<class Real>(){
                return math::StoreCalculation32(Real(speedKmh)*Real(.27778f));
            });
            Store(b,at+16,std::bit_cast<unsigned>(metres));
        }
        const unsigned speedName=HashString("speedtrap_speed");
        for(unsigned j=0;j<s.header.milestoneInfo;++j){
            const unsigned p=s.info+j*16;if(Word(b,p)!=speedName)continue;
            const float best=std::bit_cast<float>(Word(b,p+8));
            Store(b,p+4,std::bit_cast<unsigned>(speedKmh));
            if(best==-1.f||((Word(b,p+12)&1u)?speedKmh>best:speedKmh<best))
                Store(b,p+8,std::bit_cast<unsigned>(speedKmh));
            break;
        }
        return FinishMilestoneResult(root,next,s,recordKey,unsigned(camera.bounty),output,error);
    }
    error="speed camera has no saved record";return false;
}
bool ApplyNativeCareerMilestoneOutcome(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
    unsigned recordKey,const ai::NativePursuitSnapshot& result,std::vector<std::uint8_t>& output,std::string& error){
    Sections s;if(!Locate(profile,s,error))return false;
    const bool evaded=result.phase==ai::NativePursuitPhase::Evaded;
    if(!result.resultReady||(!evaded&&result.phase!=ai::NativePursuitPhase::Busted)||!std::isfinite(result.duration)||result.duration<0){error="milestone outcome requires a terminal pursuit";return false;}
    std::vector<NativeCareerMilestone> rows;
    if(!ReadNativeCareerMilestones(root,profile,profile[0x4014],rows,error))return false;
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());auto b=std::span(next).subspan(16,0x4000);
    // NotifyPursuitStarted5EDD10 resets both values for per-pursuit tracks.
    // An outcome summarizes the same monotonic stream, without manufacturing
    // time, collision or threshold crossings from the race-bin requirement.
    for(unsigned i=0;i<s.header.milestoneInfo;++i){const unsigned at=s.info+i*16;
        if(Word(b,at+12)&2u){Store(b,at+4,0xbf800000u);Store(b,at+8,0xbf800000u);}}
    const auto track=[&](unsigned name,float value){
        for(unsigned i=0;i<s.header.milestoneInfo;++i){const unsigned at=s.info+i*16;if(Word(b,at)!=name)continue;
            const float previous=std::bit_cast<float>(Word(b,at+8));Store(b,at+4,std::bit_cast<unsigned>(value));
            if(previous==-1 || ((Word(b,at+12)&1u)?value>previous:value<previous))Store(b,at+8,std::bit_cast<unsigned>(value));
        }
        for(unsigned i=0;i<s.header.milestones;++i){const unsigned at=s.milestones+i*20;
            if(Word(b,at)!=name||b[at+8]!=2)continue;
            const float threshold=std::bit_cast<float>(Word(b,at+12));
            if((b[at+9]&1u)?value>=threshold:value<=threshold)b[at+8]=3;
        }
    };
    track(0x033fa23au,result.duration);
    track(0x850a64bcu,float(result.copsDamaged));
    track(HashString("roadblocks_dodged"),float(result.roadblocksDodged));
    track(HashString("tire_spikes_dodged"),float(result.spikeStripsDodged));
    if(evaded)track(0x5392e4fdu,result.duration); // CopManager4110AB, before Reach.
    unsigned award=0;
    for(unsigned i=0;i<s.header.milestones;++i){const unsigned at=s.milestones+i*20;if(b[at+8]!=3)continue;
        if(!evaded){b[at+8]=2;continue;}
        const auto row=std::find_if(rows.begin(),rows.end(),[&](const auto& r){return !r.speedTrap&&r.key==Word(b,at+4);});
        if(row==rows.end()){error="reached milestone is outside the active authored bin";return false;}
        unsigned value=Word(b,at+12);
        if(!(b[at+9]&2u))for(unsigned j=0;j<s.header.milestoneInfo;++j)if(Word(b,s.info+j*16)==Word(b,at))value=Word(b,s.info+j*16+4);
        Store(b,at+16,value);b[at+8]=4;award+=row->bounty;
    }
    return FinishMilestoneResult(root,next,s,recordKey,award,output,error);
}
}
#include "game/race/routes/native_race_route.h"
namespace nfs::race::native {
bool PrepareNativeCareerMilestoneLaunch(const std::filesystem::path& root,
    std::span<const std::uint8_t> profile,const frontend::native::NativePlayerCarCatalog& cars,
    const NativeQuickRaceCatalog& catalog,unsigned key,NativeRaceLaunch& output,std::string& error){
    if(profile.size()!=ProfileBytes){error="milestone start requires a loaded career";return false;}
    std::vector<NativeCareerMilestone> rows;
    if(!ReadNativeCareerMilestones(root,profile,profile[0x4014],rows,error))return false;
    const auto row=std::find_if(rows.begin(),rows.end(),[&](const auto& r){return r.key==key;});
    if(row==rows.end()||row->phase<2||!row->placement){error="milestone is not available in the current career bin";return false;}
    NativeRaceLaunch launch;
    if(!PrepareCareerLaunch(root,profile,cars,catalog,NativeDriveMode::FreeRoam,launch,error))return false;
    attrib::NativeAttributeAccess a;if(!Attributes(root,row->bin,a,error))return false;
    NativeRacePose pose;if(!ReadNativeRacePlacement(a,row->placement,pose,error))return false;
    auto& spawn=launch.spawn.emplace();std::copy(pose.position.begin(),pose.position.end(),spawn.transform.begin()+12);
    spawn.transform[0]=spawn.transform[10]=pose.forward[2];spawn.transform[2]=-pose.forward[0];spawn.transform[8]=pose.forward[0];
    output=std::move(launch);error.clear();return true;
}
}
