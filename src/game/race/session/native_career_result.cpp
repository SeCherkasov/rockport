#include "game/race/session/native_career_rival.h"
#include "game/attrib/images/native_driving_attributes.h"
#include "game/race/session/native_race_completion.h"
#include "game/race/routes/native_race_route.h"
#include "game/race/parameters/packed_race_number.h"
#include "game/race/session/native_pursuit_challenge.h"
#include "game/race/status/post_race_rating_runtime.h"
#include "game/race/racers/racer_gameplay.h"
#include "game/attrib/vaults/gameplay_saved_block.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/precision_arithmetic.h"
#include "game/math/scalar/random.h"
#include "game/ai/pursuit/native_pursuit_policy.h"
#include "game/hash/md5.h"
#include "core/hash.h"
#include "game/save/storage_file_format.h"
#include "game/frontend/engine/native_frontend_storage_flow.h"
#include "platform/game_directory.h"
#include <algorithm>
#include <bit>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <fstream>
#include <sstream>
#ifndef _WIN32
#include <unistd.h>
#else
#include <windows.h>
#endif

namespace nfs::race::native {
bool ApplyNativeCareerIntroRewards(const attrib::NativeAttributeAccess&,unsigned,
                                  std::vector<std::uint8_t>&,std::string&);
namespace {
constexpr std::size_t ScoreOffset=0x4289;
constexpr std::size_t CarOffset=0x10+0x59f9+4+0x20+0xf0+0x84;
class DrivingStatistics final:public RacerProgressServices {
public:
    DrivingStatistics(std::span<const float,3> velocity,float elapsed):velocity(velocity),elapsed(elapsed){}
    bool ResolveVehicle(RacerInfo&) override {return true;}
    bool EngineShare(math::Calculation&) override {return false;}
    bool OwnerActive() override {return true;}
    void Velocity(float* output) override {std::copy(velocity.begin(),velocity.end(),output);}
    float AwardTime(RacerInfo&) override {return elapsed;}
    // Stop before UpdateRacerProgress's route calculation. Its physical
    // distance/top-speed statistics are independent of checkpoint progress.
    float ProgressCap() override {return 0;}
    float FirstLapLength() override {return 0;}
    float LaterLapLength() override {return 0;}
    float Measure() override {return 0;}
    math::Calculation SectionLength(unsigned,int) override {return 0;}
    math::Calculation LapSpan(unsigned) override {return 0;}
private:
    std::span<const float,3> velocity;
    float elapsed;
};
unsigned Word(std::span<const std::uint8_t> bytes,std::size_t at) {
    unsigned value;std::memcpy(&value,bytes.data()+at,4);return value;
}
unsigned Half(std::span<const std::uint8_t> bytes,std::size_t at) {
    return unsigned(bytes[at])|unsigned(bytes[at+1])<<8;
}
void Store(std::span<std::uint8_t> bytes,std::size_t at,unsigned value) {std::memcpy(bytes.data()+at,&value,4);}
void StoreHalf(std::span<std::uint8_t> bytes,std::size_t at,unsigned value) {
    bytes[at]=std::uint8_t(value);bytes[at+1]=std::uint8_t(value>>8);
}
bool Sign(std::vector<std::uint8_t>& profile,std::string& error) {
    hash::Md5 digest{};
    digest.state[0]=0x67452301u;digest.state[1]=0xefcdab89u;
    digest.state[2]=0x98badcfeu;digest.state[3]=0x10325476u;
    hash::Md5Update(&digest,reinterpret_cast<const char*>(profile.data()+0x10),int(profile.size()-0x20));
    const auto* signature=hash::Md5Digest(&digest);
    if(!signature){error="cannot sign completed career profile";return false;}
    std::copy_n(signature,16,profile.end()-16);return true;
}
bool ReadSavedRaceBins(std::span<const std::uint8_t> profile,std::span<const std::uint8_t>& rows,std::string& error){
    if(profile.size()<0x4010){error="truncated saved gameplay block";return false;}
    const auto block=profile.subspan(0x10,0x4000);
    attrib::GameplaySavedHeader header;std::memcpy(&header,block.data(),sizeof header);
    if(header.magic!=0x656d6147u || header.version!=8){error="unsupported saved gameplay block";return false;}
    std::size_t cursor=sizeof header;
    const auto advance=[&](std::uint64_t bytes) {
        const auto span=(bytes+15u)&~std::uint64_t(15);
        if(cursor>block.size() || span>block.size()-cursor)return false;
        cursor+=std::size_t(span);return true;
    };
    for(unsigned i=0;i<header.states;++i) {
        if(cursor>block.size() || block.size()-cursor<8){error="truncated saved gameplay state";return false;}
        const unsigned size=Word(block,cursor+4);
        if(!advance(std::uint64_t(size)+8)){error="invalid saved gameplay state size";return false;}
    }
    if(!advance(header.timers*32ull)||!advance(header.milestoneInfo*16ull)||
       !advance(header.milestones*20ull)||!advance(header.speedTraps*20ull)||
       !advance((header.counterBits+7ull)/8)||header.binBytes<4||header.binBytes>block.size()-cursor) {
        error="invalid saved gameplay bin section";return false;
    }
    const auto section=block.subspan(cursor,header.binBytes);
    const auto count=Word(section,0);
    if(count>(section.size()-4)/8){error="truncated serialized race bins";return false;}
    rows=section.subspan(4,std::size_t(count)*8);
    for(std::size_t offset=0;offset<rows.size();offset+=8)
        if(Half(rows,offset+2)!=4){error="invalid serialized race-bin row";return false;}
    return true;
}
// TestOrClaim_5DCA70 claims the first free row while testing its flag.
// Serialized profiles reserve at most 300 rows, independent of host pointers.
std::size_t ClaimScore(std::span<std::uint8_t> profile,unsigned hash) {
    const auto count=Word(profile,ScoreOffset);
    for(unsigned i=0;i<count;++i){
        const auto offset=ScoreOffset+4+i*16;
        const unsigned key=Word(profile,offset);
        if(key==hash)return offset;
        if(key==0){Store(profile,offset,hash);return offset;}
    }
    return 0;
}
bool ApplyOpenRaceMusic(const std::filesystem::path& root,unsigned excluded,
                        std::vector<std::uint8_t>& profile,std::string& error) {
    if(Word(profile,0x401b)&0x10000u)return true;
    // ScriptRaceCompletion::ClaimOpenRaces 611D6A visits the ordinary
    // entries of bin 19. The first unclaimed race stops the traversal.
    constexpr unsigned gameplay=0x5cea9d46u;
    attrib::NativeAttributeAccess attrs;
    const auto file=root/"GLOBAL/gameplay.bin";
    if(!attrs.image.Load(file,"gpcore",error))return false;
    unsigned binKey=0;
    std::string vault;
    for(const auto& entry:attrs.image.collections){
        if(entry.owner!=gameplay || attrs.Number(entry,0x6ce23062u)!=19)continue;
        vault=attrs.Text(entry,0x93fd9fdau);
        if(!vault.empty()){binKey=entry.key;break;}
    }
    if(!binKey){error="missing challenge series bin for music progress";return false;}
    if(vault!="gpcore"){
        attrib::NativeAttributeImage image;
        if(!image.Load(file,vault,error))return false;
        attrs.Append(std::move(image));
    }
    const auto* bin=attrs.image.Find(gameplay,binKey);
    unsigned count=0;
    attrs.Value(*bin,0xa7ef40efu,0,&count);
    for(unsigned i=0;i<count;++i){
        const auto* race=attrs.image.Find(gameplay,attrs.Number(*bin,0xa7ef40efu,i));
        if(!race || attrs.Flag(*race,0x637584feu))continue;
        const auto name=attrs.Text(*race,0xa78403ecu);
        if(name.empty()){error="challenge series race lacks event identity";return false;}
        const unsigned event=HashString(name.c_str());
        if(event==excluded)continue;
        const auto row=ClaimScore(profile,event);
        if(!row){error="no free score row for challenge series progress";return false;}
        if(!(Word(profile,row+4)&1u))return true;
    }
    Store(profile,0x401b,Word(profile,0x401b)|0x10000u);
    return true;
}

bool RefreshSavedBin(const NativeQuickRaceCatalog& catalog,std::span<const std::uint8_t> original,
                    std::vector<std::uint8_t>& profile,const NativeRaceCompletion& result,std::string& error) {
    // RefreshRaceRow602320 -> RefreshBins -> RaceBin::RefreshProgress. Its
    // enabled count is serialized beside the unchanged milestone half-word.
    const auto block=original.subspan(0x10,0x4000);
    attrib::GameplaySavedHeader header;std::memcpy(&header,block.data(),sizeof header);
    if(header.magic!=0x656d6147u || header.version!=8){error="unsupported saved gameplay block";return false;}
    hash::Md5 originalDigest{};
    originalDigest.state[0]=0x67452301u;originalDigest.state[1]=0xefcdab89u;
    originalDigest.state[2]=0x98badcfeu;originalDigest.state[3]=0x10325476u;
    hash::Md5Update(&originalDigest,reinterpret_cast<const char*>(block.data()+0x10),0x3ff0);
    const auto* originalSignature=hash::Md5Digest(&originalDigest);
    if(!originalSignature || !std::equal(block.begin(),block.begin()+16,originalSignature)) {
        error="invalid original gameplay block signature";return false;
    }
    std::span<const std::uint8_t> rows;
    if(!ReadSavedRaceBins(original,rows,error))return false;
    std::vector<std::pair<unsigned,unsigned>> affected;
    for(const auto& event:catalog.Events())if(event.eventHash==result.event.eventHash && event.careerEvent) {
        const unsigned group=unsigned(event.group);
        if(std::none_of(affected.begin(),affected.end(),[&](const auto& row){return row.first==group;}))affected.push_back({group,0});
    }
    if(affected.empty()){error="completed race is absent from the career bin lists";return false;}
    for(auto& [group,completed]:affected)
        for(const auto& event:catalog.Events())if(event.group==int(group) && event.careerEvent) {
            for(unsigned i=0;i<Word(profile,ScoreOffset);++i) {
                const auto at=ScoreOffset+4+i*16;
                if(Word(profile,at)==event.eventHash) {
                    if(Word(profile,at+4)&2u)++completed;
                    break;
                }
            }
        }
    unsigned found=0;
    for(std::size_t offset=0;offset<rows.size();offset+=8) {
        for(const auto& [group,completed]:affected)if(Half(rows,offset)==group) {
            StoreHalf(profile,std::size_t(rows.data()-original.data())+offset+6,completed);++found;
        }
    }
    if(found!=affected.size()){error="completed race has no serialized blacklist bin";return false;}
    hash::Md5 digest{};
    digest.state[0]=0x67452301u;digest.state[1]=0xefcdab89u;
    digest.state[2]=0x98badcfeu;digest.state[3]=0x10325476u;
    // The gameplay block has its own MD5, independently of UserProfile's.
    hash::Md5Update(&digest,reinterpret_cast<const char*>(profile.data()+0x20),0x3ff0);
    const auto* signature=hash::Md5Digest(&digest);
    if(!signature){error="cannot sign updated gameplay bin progress";return false;}
    std::copy_n(signature,16,profile.begin()+0x10);
    return true;
}
bool DefaultCareerScale(const std::filesystem::path& root,float& scale,std::string& error) {
    std::ifstream manifest(platform::BundledAssetPath("manifests/initial-cars.txt"));
    std::string line;
    while(std::getline(manifest,line)) {
        std::istringstream fields(line);std::string tag,path,vault;
        if(!(fields>>tag>>path>>vault)||tag!="attributes")continue;
        attrib::NativeAttributeImage image;
        if(!image.Load(root/path,vault,error))return false;
        const auto* defaults=image.Find(0x85885722u,0xeec2271au);
        if(!defaults)continue;
        // ScaleByAttribute<84> 581F70, called once per live car table row by590260.
        if(!image.Range(defaults->base+0x84,4)){error="truncated default career scale";return false;}
        scale=std::bit_cast<float>(image.Word(defaults->base+0x84));
        if(!std::isfinite(scale)){error="nonfinite default career scale";return false;}
        return true;
    }
    error="missing default frontend career scale";return false;
}
unsigned SpeedCounter(unsigned stored,math::Calculation candidate,bool narrowFirst) {
    const int rate=int(PackedRaceNumber::RatioScale());
    return math::WithPrecision([&]<class Real>() {
        const math::Calculation quotient=math::RoundCalculation<Real>(math::Calculation(float(stored))/rate);
        const auto comparison=narrowFirst?math::Calculation(float(quotient)):quotient;
        const float chosen=candidate>comparison?float(candidate):float(quotient);
        return unsigned(math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(math::Calculation(rate)*chosen)))&0xffffu;
    });
}
bool UpdatedRating(std::span<const std::uint8_t> profile,const NativeRaceCompletion& result,
                   bool disabled,unsigned short& fraction,std::string& error) {
    struct RatingContext {
        const NativeRaceCompletion& result;
        std::vector<RacerInfo> racers;
        unsigned short fraction;
        bool disabled;
    } context{result,{},static_cast<unsigned short>(Half(profile,0x4019)),disabled};
    if(disabled){fraction=context.fraction;return true;}
    if(result.racers.empty() || result.racers.size()>16 || !(result.routeLength>0)) {
        error="career result has no complete post-race standings snapshot";return false;
    }
    context.racers.resize(result.racers.size());
    unsigned players=0;
    for(unsigned i=0;i<result.racers.size();++i) {
        const auto& entrant=result.racers[i];auto& racer=context.racers[i];
        if(!std::isfinite(entrant.progress)||entrant.progress<0 || entrant.progress>100 ||
           !entrant.position || entrant.position>result.racers.size()) {
            error="invalid post-race standings snapshot";return false;
        }
        racer.position=int(entrant.position);racer.finished=entrant.finished;
        racer.stopFlags[0]=entrant.eliminated;
        racer.distancePercent=entrant.progress;
        racer.standingsMetric=entrant.speedtrapScore;
        racer.driver=entrant.player?nullptr:&racer;
        if(entrant.player)++players;
    }
    if(players!=1){error="post-race standings must identify one player";return false;}
    const PostRaceRatingQueries queries{
        [](void* p,unsigned i){return &static_cast<RatingContext*>(p)->racers[i];},
        [](void*)->unsigned{return 0;},
        [](const void* p)->unsigned char{return static_cast<const RatingContext*>(p)->disabled;},
        [](void* p)->unsigned{return static_cast<RatingContext*>(p)->result.event.type;},
        [](void*,void*)->unsigned char{return 1;},
        [](const void* p){const auto& r=static_cast<const RatingContext*>(p)->result;
            return r.event.laps?int(r.event.laps):int(r.lapSeconds.size());},
        [](void* p){return &static_cast<RatingContext*>(p)->fraction;}
    };
    unsigned char adjusted=0;
    int mode=2,count=int(context.racers.size());unsigned phase=1;
    void* parameters=&context;
    float rating=DecodeNativeCareerRating(context.fraction);
    if(std::bit_cast<unsigned>(rating)!=std::bit_cast<unsigned>(result.initialRating)) {
        error="career rating changed after this race started";return false;
    }
    const PostRaceRatingRuntime runtime{&context,adjusted,mode,count,phase,parameters,result.routeLength,rating,queries};
    volatile PostRaceRatingArguments arguments{result.position!=1&&result.event.type==3?3u:4u,0};
    AdjustPostRaceRating(runtime,arguments);
    // AdjustPostRaceRating5FF2E0 returns void. A solo race or a Speedtrap
    // with an unfinished rival keeps its rating while the award still runs.
    fraction=context.fraction;return true;
}
}
bool PublishNativeOpponentFinishRating(std::vector<std::uint8_t>& profile,
        const NativeRaceCompletion& finish,float& rating,std::string& error) {
    constexpr std::size_t profileBytes=(48+0x825)*19+0x59f9;
    if(profile.size()!=profileBytes){error="invalid career profile at opponent finish";return false;}
    unsigned short fraction;
    if(!UpdatedRating(profile,finish,false,fraction,error))return false;
    if(fraction!=Half(profile,0x4019)){
        auto updated=profile;
        StoreHalf(updated,0x4019,fraction);
        if(!Sign(updated,error))return false;
        profile.swap(updated);
    }
    rating=DecodeNativeCareerRating(fraction);
    return true;
}
void NativeRaceMeasurements::Observe(std::span<const float,3> velocity,float seconds,float elapsed) {
    if(racer_.finished || racer_.stopFlags[0] || racer_.stopFlags[1] || racer_.stopFlags[2])return;
    DrivingStatistics services(velocity,elapsed);
    UpdateRacerProgress(racer_,seconds,services);
    racer_.raceTimer.accumulated=elapsed;
}
void NativeRaceMeasurements::ObserveProgress(unsigned position,float fraction,unsigned lap,bool finished,bool retired,unsigned failure) {
    if(racer_.finished || racer_.stopFlags[0] || racer_.stopFlags[1] || racer_.stopFlags[2])return;
    racer_.position=int(position);racer_.distancePercent=fraction*100.f;racer_.lapIndex=int(lap);
    // 5E3400 stamps only the highest as-yet-unset 20/40/60/80% threshold.
    struct Clock final:RacerClock {float Now()override{return 0;}} clock;
    RecordRacerProgressSplit(racer_,clock);
    if(failure==1 || failure==2)racer_.stopFlags[failure]=1;
    else if(finished)racer_.finished=1;
    if(retired)racer_.stopFlags[0]=1;
}
void NativeRaceMeasurements::PerfectShift() {++racer_.unk_114_words[0];} // EPerfectShift63A720.
void NativeRaceMeasurements::TrafficClaim() {++racer_.unk_114_words[1];} // RecordInsuranceClaim429DE3.
void NativeRaceMeasurements::Finalize(unsigned raceType,unsigned laps,unsigned failure) {
    if(failure==1 || failure==2)racer_.stopFlags[failure]=1;
    if(racer_.stopFlags[0])return;
    // FinalizeRaceStats6021B0 projects unfinished timers and fills missing
    // split/lap cells through the same shared owner as the i686 session.
    struct Services final:RacerFinishServices {
        unsigned type,count;std::vector<float>& times;
        Services(unsigned t,unsigned c,std::vector<float>& v):type(t),count(c),times(v){}
        float Now()override{return 0;}
        int RaceType()override{return int(type);}
        int ProjectedChargeCount()override{return 0;}
        bool HasLapGrid()override{return type==1 || type==3;}
        int LapCount()override{return int(count);}
        unsigned ReadLapCell(unsigned row,unsigned)override{return row<times.size()?std::bit_cast<unsigned>(times[row]):0;}
        void WriteLapCell(unsigned row,unsigned,unsigned value)override {
            if(times.size()<=row)times.resize(row+1);times[row]=std::bit_cast<float>(value);
        }
        bool FinishVelocity(unsigned,float*)override{return false;}
    } services(raceType,laps,laps_);
    // Native racers have a driver even when the frontend shows a scripted car.
    // FinalizeRacerStatistics tests this credit without dereferencing it.
    racer_.driver=this;
    FinalizeRacerStatistics(racer_,services);
}
void NativeRaceMeasurements::CompleteLap(float elapsed) {
    laps_.push_back(elapsed-lapStart_);lapStart_=elapsed;
}
void NativeRaceMeasurements::Publish(NativeRaceCompletion& result) const {
    result.lapSeconds=laps_;result.bestLapSeconds=0;
    for(float lap:laps_)if(lap>0 && (!result.bestLapSeconds || lap<result.bestLapSeconds))result.bestLapSeconds=lap;
    result.topSpeed=racer_.topSpeed;result.distanceTravelled=racer_.distanceTravelled;
    // CountLine596C50 reads RacerInfo+118 as a signed traffic-collision count.
    result.trafficCollisions=std::bit_cast<int>(racer_.unk_114_words[1]);
    result.averageSpeed=racer_.AverageSpeed();
}
bool ReadNativeCareerBinProgress(std::span<const std::uint8_t> profile,
                                 std::array<NativeCareerBinProgress,16>& bins,std::string& error){
    std::span<const std::uint8_t> rows;
    if(!ReadSavedRaceBins(profile,rows,error))return false;
    bins={};
    for(std::size_t offset=0;offset<rows.size();offset+=8){
        const auto rank=Half(rows,offset);
        if(rank<bins.size())bins[rank]={Half(rows,offset+4),Half(rows,offset+6),true};
    }
    return true;
}

float DecodeNativeCareerRating(unsigned short fraction) {
    // ReadCatchUpInput5DC1A0: FILD signed WORD profile+B8, FMUL896AB8,
    // FSTP32, then the native ordered clamp to [-1,1].
    const auto value=std::bit_cast<short>(fraction);
    const float reading=math::WithPrecision([&]<class Real>() {
        return float(math::RoundCalculation<Real>(math::Calculation(value)*0.00003051851f));
    });
    return !(reading>-1.f)?-1.f:reading>1.f?1.f:reading;
}
static bool ApplyCareerResult(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
        const NativeRaceCompletion& result,std::vector<std::uint8_t>& output,std::string& error,bool intro,bool rival=false) {
    constexpr std::size_t ProfileBytes=(48+0x825)*19+0x59f9;
    const bool knockout=result.event.type==3;
    const bool epic=rival&&result.event.type==8&&result.epicEndingComplete&&result.position==1;
    if(profile.size()!=ProfileBytes || result.mode!=NativeDriveMode::CareerRace || !result.position || result.timeExpired || result.vehicleFailed ||
       (!knockout && !rival && result.position!=1) || (result.event.type<0 || (result.event.type>5&&!epic))) {
        error="career result requires a winning race or a completed lap knockout outcome";return false;
    }
    for(auto value:{math::Calculation(result.elapsedSeconds),math::Calculation(result.bestLapSeconds),
                   math::Calculation(result.topSpeed),result.averageSpeed,math::Calculation(result.distanceTravelled)})
        if(!std::isfinite(value)||value<0){error="invalid completed race statistics";return false;}
    if(!(result.elapsedSeconds>0) || (result.position==1 && (result.event.type==1 || knockout) && !(result.bestLapSeconds>0))) {
        error="race result has no measured elapsed time or lap";return false;
    }
    NativeRaceRoute route;
    if(!route.LoadGeometry(root,result.event,error))return false;
    const auto& attributes=route.Attributes();
    const auto* event=attributes.image.Find(0x5cea9d46u,result.event.collectionKey);
    if(!event){error="result event has no gameplay record";return false;}
    if(intro && (result.event.group!=16 || !attributes.Flag(*event,0x8cb01abfu))) {
        error="career intro score requires an active authored DDay race";return false;
    }
    if(knockout){
        const auto player=std::find_if(result.racers.begin(),result.racers.end(),[](const auto& row){return row.player;});
        if(player==result.racers.end() || player->position!=result.position ||
           (result.position==1 ? (!player->finished || player->eliminated) : (!player->eliminated || player->finished)) ||
           (result.position==1 && std::any_of(result.racers.begin(),result.racers.end(),
               [](const auto& row){return !row.player && !row.eliminated;}))) {
            error="lap knockout result is missing its actual elimination outcome";return false;
        }
        if(result.position!=1){
            // KnockoutRacer611440 calls rating reason3, without the winner's
            // NotifyFinished6119F0 cash, score, heat or bin-progress effects.
            unsigned short rating;
            if(!UpdatedRating(profile,result,attributes.Flag(*event,0x40f9929fu),rating,error))return false;
            auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
            StoreHalf(next,0x4019,rating);
            if(!Sign(next,error))return false;
            output=std::move(next);error.clear();return true;
        }
    }
if(rival && result.position!=1){
    unsigned short rating;
    if(!attributes.Flag(*event,0xff5ee5d6u) ||
       !UpdatedRating(profile,result,attributes.Flag(*event,0x40f9929fu),rating,error))return false;
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    StoreHalf(next,0x4019,rating);
    if(!Sign(next,error))return false;
    output=std::move(next);error.clear();return true;
}
    const auto count=Word(profile,ScoreOffset);
    if(count>300){error="invalid completed profile score count";return false;}
    std::size_t row=0;
    for(unsigned i=0;i<count;++i) {
        const auto at=ScoreOffset+4+i*16;
        if(Word(profile,at)==result.event.eventHash){row=at;break;}
        if(!Word(profile,at)){row=at;break;}
    }
    if(!row){error="career score table has no available result row";return false;}
    const auto flags=Word(profile,row+4);
    unsigned rewards=0,links=0;
    attributes.Value(*event,0x50104d90u,0,&rewards);
    attributes.Value(*event,0xfc8995c8u,0,&links);
    if(!(flags&2u) && rewards && !intro && !rival) {
        error="career victory requires its first-win gameplay event dispatcher";return false;
    }
    if((attributes.Flag(*event,0x2b1f54f6u)||attributes.Flag(*event,0x4393f69bu)) &&
       !(epic&&profile[0x4014]==1&&attributes.Flag(*event,0x4393f69bu)&&
         attributes.Flag(*event,0xff5ee5d6u)&&result.event.eventId=="1.8.1"&&
         result.racers.size()==1&&result.racers[0].player&&result.racers[0].finished)) {
        error="career victory requires its pursuit or special-race script effects";return false;
    }
    unsigned short ratingFraction;
    // Eligible5FF2E0 exits on racerCount<2 before examining course length.
    // The epic solo activity has no point-to-point route length.
    if(epic)ratingFraction=Half(profile,0x4019);
    else if(!UpdatedRating(profile,result,attributes.Flag(*event,0x40f9929fu),ratingFraction,error))return false;
    NativeQuickRaceCatalog catalog;
    if(!catalog.Load(root,error))return false;
    float scale;
    if(!DefaultCareerScale(root,scale,error))return false;
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    if(intro && !(flags&2u) && !ApplyNativeCareerIntroRewards(attributes,result.event.collectionKey,next,error))return false;
    // NotifyFinished6119F0: cash is paid on a replay as well as a first win.
    const float cash=std::bit_cast<float>(attributes.Number(*event,0xd8baa07bu));
    if(!std::isfinite(cash)){error="nonfinite career cash award";return false;}
    Store(next,0x4015,Word(next,0x4015)+unsigned(math::IntegerConversion::ToInt32(cash)));
    // SweepSlots590260 visits all200 records, including repeated references.
    for(unsigned i=0;i<200;++i) {
        const unsigned index=next[CarOffset+i*20+0x11];
        if(index>25)continue;
        const auto career=CarOffset+0x8728+index*0x38;
        if(next[career]==0xff)continue;
        const float value=std::bit_cast<float>(Word(next,career+0xc));
        const float adjusted=math::WithPrecision([&]<class Real>() {
            return float(math::RoundCalculation<Real>(math::Calculation(scale)*value));
        });
        Store(next,career+0xc,std::bit_cast<unsigned>(adjusted));
    }
    // Sweep580990 publishes state4 before QueueMessage5F5120(0x78).
    bool impoundNotice=false;
    for(unsigned i=0;i<200;++i) {
        const unsigned index=next[CarOffset+i*20+0x11];
        if(index>25)continue;
        const auto career=CarOffset+0x8728+index*0x38;
        if(next[career]==0xff || !next[career+4])continue;
        if(next[career+5])--next[career+5];
        if(!next[career+5] && next[career+4]!=4) {
            next[career+4]=4;impoundNotice=true;
        }
    }
    // The race activity inhibits CanPlaySMS5EC040, so expiry queues its SMS;
    // it does not mark the inbox delivered or allocate a frontend popup here.
    constexpr unsigned notice=0x78,SmsRecords=0x401f;
    if(impoundNotice && !next[SmsRecords+notice*4+1]) {
        std::span<const std::uint8_t> bins;
        if(!ReadSavedRaceBins(next,bins,error))return false;
        attrib::GameplaySavedHeader header;std::memcpy(&header,next.data()+0x10,sizeof header);
        const auto queue=(std::size_t(bins.data()-next.data())-4+header.binBytes+15)&~std::size_t(15);
        constexpr std::size_t end=0x4010;
        if(queue>end || header.words>(end-queue)/4) {
            error="invalid saved gameplay SMS queue";return false;
        }
        bool pending=false;
        for(unsigned i=0;i<header.words;++i)pending=pending||Word(next,queue+i*4)==notice;
        if(!pending) {
            const auto previous=(queue+std::size_t(header.words)*4+15)&~std::size_t(15);
            const auto following=(queue+(std::size_t(header.words)+1)*4+15)&~std::size_t(15);
            if(previous>end-20 || following>end-20) {
                error="saved gameplay SMS queue has no notification space";return false;
            }
            // SaveGameplayData5F7410/LoadSMSInfo5F50C0 place the pending IDs
            // before two separately aligned gameplay selection words.
            const auto primary=Word(next,previous),secondary=Word(next,previous+16);
            Store(next,queue+std::size_t(header.words)*4,notice);
            Store(next,0x10+offsetof(attrib::GameplaySavedHeader,words),header.words+1);
            Store(next,following,primary);Store(next,following+16,secondary);
            hash::Md5 digest{};
            digest.state[0]=0x67452301u;digest.state[1]=0xefcdab89u;
            digest.state[2]=0x98badcfeu;digest.state[3]=0x10325476u;
            hash::Md5Update(&digest,reinterpret_cast<const char*>(next.data()+0x20),0x3ff0);
            const auto* signature=hash::Md5Digest(&digest);
            if(!signature){error="cannot sign pending impound notification";return false;}
            std::copy_n(signature,16,next.begin()+0x10);
        }
    }
    // RefreshRaceRow602320 cases1/3: best positive lap for circuit/knockout;
    // speed records retain their separate quotient-rounding points.
    const float value=result.event.type==5?result.speedtrapScore:
        (result.event.type==1 || knockout)?result.bestLapSeconds:result.elapsedSeconds;
    const float previous=std::bit_cast<float>(Word(next,row+8));
    if(result.event.type!=8&&(!(flags&3u) || (result.event.type==5?value>previous:value<previous)))Store(next,row+8,std::bit_cast<unsigned>(value));
    StoreHalf(next,row+12,SpeedCounter(Half(next,row+12),result.topSpeed,false));
    StoreHalf(next,row+14,SpeedCounter(Half(next,row+14),result.averageSpeed,true));
    Store(next,row,result.event.eventHash);Store(next,row+4,flags|2u);
    if(!(flags&2u)){
        // UnlockLinkedRaces (6119F0): the source list stores collection keys;
        // the score table stores event hashes. The race flag at bit 14 suppresses score bit 3.
        for(unsigned i=0;i<links;++i){
            const unsigned key=attributes.Number(*event,0xfc8995c8u,i);
            if(!key)continue;
            const auto events=catalog.Events();
            const auto linked=std::find_if(events.begin(),events.end(),[key](const auto& candidate){return candidate.collectionKey==key;});
            if(linked==events.end()){error="linked race is absent from the native catalog";return false;}
            const auto linkedRow=ClaimScore(next,linked->eventHash);
            if(!linkedRow){error="no free score row for linked career race";return false;}
            const unsigned bits=(linked->catalogFlags&2u)?4u:12u;
            Store(next,linkedRow+4,Word(next,linkedRow+4)|bits);
        }
    }
    StoreHalf(next,0x4019,ratingFraction);
    // DDay events are outside the ordinary blacklist race lists. Their score
    // and PostRaceActivity drive progression, not the bin15..1 win counters.
    if((!intro && !rival && !RefreshSavedBin(catalog,profile,next,result,error)) ||
       !ApplyOpenRaceMusic(root,catalog.BurgerKingEventHash(),next,error))return false;
    if(!Sign(next,error))return false;
    if(!intro&&!rival)return UnlockNativeCareerRival(root,next,catalog,output,error);
    output=std::move(next);error.clear();return true;
}
bool ApplyNativeCareerResult(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
        const NativeRaceCompletion& result,std::vector<std::uint8_t>& output,std::string& error) {
    return ApplyCareerResult(root,profile,result,output,error,false);
}
bool ApplyNativeChallengeResult(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
        const NativeRaceCompletion& result,std::vector<std::uint8_t>& output,std::string& error) {
    constexpr std::size_t ProfileBytes=(48+0x825)*19+0x59f9;
    const bool sprint=result.event.type==0 && result.event.awardsChallengeParts;
    const auto player=std::find_if(result.racers.begin(),result.racers.end(),[](const auto& racer){return racer.player;});
    if(profile.size()!=ProfileBytes || result.mode!=NativeDriveMode::ChallengeSeries ||
       result.event.group!=19 || (!sprint && result.event.type!=4 && result.event.type!=8) ||
       result.timeExpired || result.vehicleFailed || result.position!=1 ||
       !std::isfinite(result.elapsedSeconds) || !(result.elapsedSeconds>0) ||
       (!sprint && result.racers.size()!=1) || result.racers.size()>16 ||
       player==result.racers.end() || player->position!=1 || !player->finished || player->eliminated) {
        error="challenge result requires a completed player victory";return false;
    }
    NativeRaceRoute route;
    if(!route.LoadGeometry(root,result.event,error))return false;
    if(sprint) {
        if(result.racers.size()!=route.Opponents().size()+1 ||
           std::count_if(result.racers.begin(),result.racers.end(),[](const auto& racer){return racer.player;})!=1) {
            error="challenge sprint field differs from its authored grid";return false;
        }
    }
    if(result.event.type==8){
        NativePursuitChallenge challenge;
        if(!result.challengePursuit||!challenge.Load(route,result.event,error)){
            if(error.empty())error="challenge result has no physical pursuit outcome";return false;
        }
        challenge.Observe(0,*result.challengePursuit);
        if(!challenge.Won()){error="challenge victory requires the actual goal and completed evasion";return false;}
    }
    auto attributes=route.Attributes();
    const auto* event=attributes.image.Find(0x5cea9d46u,result.event.collectionKey);
    if(!event||attributes.Text(*event,0xa78403ecu)!=result.event.eventId || HashString(result.event.eventId.c_str())!=result.event.eventHash){error="challenge result has no matching gameplay event";return false;}
    unsigned links=0;attributes.Value(*event,0xfc8995c8u,0,&links);
    std::vector<unsigned> keys;
    for(unsigned i=0;i<links;++i)keys.push_back(attributes.Number(*event,0xfc8995c8u,i));
    // Linked Challenge Series races live in the tollbooth and pursuit bin
    // vaults. Read the vaults named by gpcore, rather than a resource list.
    std::vector<std::string> vaults;
    for(const auto& collection:attributes.image.collections)if(collection.owner==0x5cea9d46u) {
        const unsigned bin=attributes.Number(collection,0x6ce23062u);
        const auto vault=attributes.Text(collection,0x93fd9fdau);
        if(bin>=1&&bin<=21&&!vault.empty()&&vault!="gpcore"&&
           std::find(vaults.begin(),vaults.end(),vault)==vaults.end())vaults.push_back(vault);
    }
    for(const auto& vault:vaults) {
        if(std::all_of(keys.begin(),keys.end(),[&](unsigned key){return !key||attributes.image.Find(0x5cea9d46u,key);}))break;
        attrib::NativeAttributeImage image;
        if(!image.Load(root/"GLOBAL/gameplay.bin",vault,error))return false;
        attributes.Append(std::move(image));
    }
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    const auto row=ClaimScore(next,result.event.eventHash);
    if(!row){error="no free score row for challenge result";return false;}
    const unsigned flags=Word(next,row+4);
    const float previous=std::bit_cast<float>(Word(next,row+8));
    // RefreshRaceRow602320's type8 branch leaves value+8 untouched.
    if(result.event.type!=8&&(!(flags&3u)||result.elapsedSeconds<previous))Store(next,row+8,std::bit_cast<unsigned>(result.elapsedSeconds));
    StoreHalf(next,row+12,SpeedCounter(Half(next,row+12),result.topSpeed,false));
    StoreHalf(next,row+14,SpeedCounter(Half(next,row+14),result.averageSpeed,true));
    // SelectCurrentRace(...,0) in ChallengeSeriesScreen7AE680 uses score
    // bit0, and NotifyFinished6119F0 awards career cash/heat only in mode2.
    Store(next,row+4,flags|1u);
    if(!(flags&2u))for(unsigned key:keys)if(key) {
        const auto* linked=attributes.image.Find(0x5cea9d46u,key);
        if(!linked){error="linked challenge collection is absent";return false;}
        const auto id=attributes.Text(*linked,0xa78403ecu);
        if(id.empty()){error="linked challenge has no event identity";return false;}
        const auto target=ClaimScore(next,HashString(id.c_str()));
        if(!target){error="no free score row for linked challenge";return false;}
        Store(next,target+4,Word(next,target+4)|(attributes.Flag(*linked,0xa4e6fcfdu)?4u:12u));
    }
    NativeQuickRaceCatalog catalog;
    if(!catalog.Load(root,error))return false;
    if(sprint && result.event.eventHash!=catalog.BurgerKingEventHash()){error="unexpected challenge sprint";return false;}
    if(!ApplyOpenRaceMusic(root,catalog.BurgerKingEventHash(),next,error)||!Sign(next,error))return false;
    output=std::move(next);error.clear();return true;
}
bool ApplyNativeChallengePartsAward(std::span<const std::uint8_t> profile,
        std::vector<std::uint8_t>& output,std::string& error) {
    constexpr std::size_t ProfileBytes=(48+0x825)*19+0x59f9;
    if(profile.size()!=ProfileBytes){error="challenge reward requires a complete profile";return false;}
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    // PhotoFinishScreen::PublishSummary sets career flags+AC bit 13 after posting the notice.
    Store(next,0x401b,Word(next,0x401b)|0x2000u);
    if(!Sign(next,error))return false;
    output=std::move(next);error.clear();return true;
}
bool ApplyNativeCareerRivalScore(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
        const NativeRaceCompletion& result,std::vector<std::uint8_t>& output,std::string& error) {
    return ApplyCareerResult(root,profile,result,output,error,false,true);
}
bool ApplyNativeCareerIntroScore(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
        const NativeRaceCompletion& result,std::vector<std::uint8_t>& output,std::string& error) {
    return ApplyCareerResult(root,profile,result,output,error,true);
}
static bool CreateStockCar(std::span<const std::uint8_t> profile,const frontend::native::NativePlayerCar& choice,
        bool custom,unsigned& created,std::vector<std::uint8_t>& output,std::string& error) {
    constexpr std::size_t profileBytes=(48+0x825)*19+0x59f9;
    if(profile.size()!=profileBytes || (custom ? choice.locked : (profile[0x4014]!=16 || !choice.careerAvailable || choice.tier<16)) ||
       !(choice.flags&1u) || !(choice.flags&0xf0000u)) {
        error="first car purchase requires a stock car in the prologue car lot";return false;
    }
    const auto balance=Word(profile,0x4015);
    if(!custom && choice.price>balance){error="insufficient career cash";return false;}
    unsigned source=200,record=200,wide=75,career=25,owned=0;
    for(unsigned i=0;i<200;++i) {
        const auto at=CarOffset+20*i;
        const unsigned key=Word(profile,at), mask=Word(profile,at+12);
        if(key==0xffffffffu) {if(record==200)record=i;continue;}
        if(source==200 && key==choice.recordKey && Word(profile,at+4)==choice.frontendKey &&
           Word(profile,at+8)==choice.physicsKey && (mask&1u) && (mask&0xf0000u) && profile[at+16]==0xff)source=i;
        if((mask&0xf0000u) && (mask&(custom?4u:2u)) && (custom || !(mask&0x40u)))++owned;
    }
    for(unsigned i=0;i<75;++i)if(profile[CarOffset+0xfa0+i*0x198+0x194]==0xff){wide=i;break;}
    for(unsigned i=0;i<25;++i)if(profile[CarOffset+0x8728+i*0x38]==0xff){career=i;break;}
    if(source==200 || record==200 || wide==75 || (!custom && career==25) || owned>=(custom?20u:10u)) {
        error="career garage cannot allocate the purchased car";return false;
    }
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    const auto slot=CarOffset+20*record, original=CarOffset+20*source;
    const auto customization=CarOffset+0xfa0+0x198*wide, history=CarOffset+0x8728+0x38*career;
    // CreateCar 590BD0 allocates an index key, then claims a private wide row and career row.
    Store(next,slot,record);
    Store(next,slot+4,Word(next,original+4));Store(next,slot+8,Word(next,original+8));
    Store(next,slot+12,(Word(next,original+12)&0xffff0000u)|(custom?0xf0004u:0xf0002u));
    next[slot+16]=wide;next[slot+17]=custom?0xff:career;
    // CreateCar's RideInfo::ApplyDefaultParts (7594A0) leaves these slots
    // empty. Stock purchase never clones a displayed vinyl/decal or upgrade.
    for(unsigned i=0;i<choice.parts.size();++i) {
        const bool skipped=i==0x4d || (i>=0x53&&i<=0x82) || (i==0x3a&&choice.modelIndex==4);
        StoreHalf(next,customization+2*i,skipped?0xffffu:static_cast<unsigned short>(choice.parts[i]));
    }
    std::fill(next.begin()+customization+0x118,next.begin()+customization+0x194,0);
    next[customization+0x194]=wide;
    // CreateCareerRecord 580D60 retains the padding at +1 and +A..B.
    if(!custom) {
    next[history]=career;next[history+2]=3;
    std::fill(next.begin()+history+3,next.begin()+history+10,0);
    std::fill(next.begin()+history+0xc,next.begin()+history+0x38,0);
    Store(next,0x4015,balance-choice.price);
    Store(next,0x4010,record);
    }
    created=record;
    if(!Sign(next,error))return false;
    output=std::move(next);error.clear();return true;
}
bool SellNativeCareerCar(std::vector<std::uint8_t>& profile,const frontend::native::NativePlayerCar& car,
        std::string& error) {
    if(profile.size()<CarOffset+0x8cc8){error="truncated career garage";return false;}
    unsigned target=200,replacement=0xffffffffu;
    for(unsigned i=0;i<200;++i) {
        const auto at=CarOffset+i*20;
        const unsigned key=Word(profile,at),mask=Word(profile,at+12),history=profile[at+17];
        if(key==0xffffffffu || !(mask&2u) || !(mask&0xf0000u) || history>=25)continue;
        const auto row=CarOffset+0x8728+history*0x38;
        if(profile[row]==0xff || profile[row+4])continue;
        if(key==car.recordKey)target=i;
        else if(replacement==0xffffffffu)replacement=key;
    }
    if(target==200 || replacement==0xffffffffu){error="career car cannot be sold";return false;}
    const auto at=CarOffset+target*20;
    const auto wide=profile[at+16];
    if(wide!=0xff && wide>=75){error="invalid customization record";return false;}
    const auto row=CarOffset+0x8728+profile[at+17]*0x38;
    // FoldHistory and Retire (590D20) preserve sold-car pursuit statistics.
    auto next=profile;
    Store(next,CarOffset+0x8ca0,Word(next,CarOffset+0x8ca0)+Word(next,row+0x10));
    for(unsigned i=0;i<18;++i) {
        const auto dst=CarOffset+0x8ca4+2*i;
        StoreHalf(next,dst,Half(next,dst)+Half(next,row+0x14+2*i));
    }
    next[row]=0xff;
    if(wide!=0xff)next[CarOffset+0xfa0+wide*0x198+0x194]=0xff;
    Store(next,at,0xffffffffu);
    Store(next,0x4015,Word(next,0x4015)+(car.price>>1));
    if(Word(next,0x4010)==car.recordKey)Store(next,0x4010,replacement);
    if(!Sign(next,error))return false;
    profile.swap(next);
    return true;
}
bool ApplyNativeFirstCarPurchase(std::span<const std::uint8_t> profile,const frontend::native::NativePlayerCar& choice,
        std::vector<std::uint8_t>& output,std::string& error) {
    unsigned created=0;
    return CreateStockCar(profile,choice,false,created,output,error);
}
bool ApplyNativeCustomCar(std::span<const std::uint8_t> profile,const frontend::native::NativePlayerCar& choice,
        unsigned& created,std::vector<std::uint8_t>& output,std::string& error) {
    return CreateStockCar(profile,choice,true,created,output,error);
}
bool DeleteNativeCustomCar(std::span<const std::uint8_t> profile,unsigned key,std::vector<std::uint8_t>& output,std::string& error) {
    if(profile.size()==(48+0x825)*19+0x59f9)for(unsigned i=0;i<200;++i) {
        const auto at=CarOffset+i*20;
        if(Word(profile,at)!=key || !(Word(profile,at+12)&4u))continue;
        auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
        const auto wide=next[at+16];
        if(wide<75)next[CarOffset+0xfa0+wide*0x198+0x194]=0xff;
        Store(next,at,0xffffffffu);
        // Serialized UserProfile includes eleven selected race record keys after the high-score table.
        constexpr auto raceSettings=CarOffset+0x8cc8+1+0xbd8;
        for(unsigned j=0;j<11;++j)if(Word(next,raceSettings+j*4)==key)
            Store(next,raceSettings+j*4,Word(next,0x4010));
        if(!Sign(next,error))return false;
        output=std::move(next);return true;
    }
    error="custom car record unavailable";return false;
}
bool ApplyNativeCustomPaint(std::span<const std::uint8_t> profile,unsigned key,std::int16_t part,
        std::vector<std::uint8_t>& output,std::string& error) {
    constexpr std::size_t profileBytes=(48+0x825)*19+0x59f9;
    if(profile.size()!=profileBytes||part<0){error="invalid custom paint transaction";return false;}
    // FEPlayerCarDB's private wide record holds RideInfo's signed part index
    // at slot 76. MyCars installs the pending part without career cash debit.
    for(unsigned i=0;i<200;++i) {
        const auto at=CarOffset+i*20;
        if(Word(profile,at)!=key)continue;
        const auto flags=Word(profile,at+12);const unsigned wide=profile[at+16];
        if(!(flags&4u)||!(flags&0xf0000u)||wide>=75||profile[CarOffset+0xfa0+wide*0x198+0x194]!=wide)break;
        auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
        StoreHalf(next,CarOffset+0xfa0+wide*0x198+76*2,static_cast<unsigned short>(part));
        if(!Sign(next,error))return false;
        output=std::move(next);error.clear();return true;
    }
    error="custom paint requires an allocated custom car record";return false;
}
bool ApplyNativeCustomPerformance(const std::filesystem::path& root,std::span<const std::uint8_t> profile,
        unsigned key,std::span<const unsigned> levels,std::vector<std::uint8_t>& output,std::string& error) {
    constexpr std::size_t profileBytes=(48+0x825)*19+0x59f9;
    if(profile.size()!=profileBytes || levels.size()!=8){error="invalid custom performance transaction";return false;}
    frontend::native::NativePlayerCarCatalog catalog;
    if(!catalog.Load(root,profile,error))return false;
    const auto* car=catalog.FindRecord(key);
    if(!car){error="custom performance car is unavailable";return false;}
    attrib::NativeDrivingAttributes attributes;
    if(!attributes.Load(root,car->physicsKey,error) || !attributes.ApplyUpgradeLevels(levels,error))return false;
    const unsigned flags=Word(profile,0x401b);
    constexpr unsigned unlocks=0x4289+0x12c4;
    constexpr unsigned afterCars=0x10+0x59f9+4+0x20+0xf0+0x84+0x8cc8;
    const bool override=profile[afterCars]!=0;
    const auto maxima=attributes.MaximumUpgradeLevels();
    constexpr unsigned base[]{3,4,3,4,4,3,3};
    for(unsigned kind=0;kind<7;++kind)if(levels[kind]!=car->upgrades[kind] &&
        !override && !(flags&(1u<<14)) && int(base[kind])+int(levels[kind])-int(maxima[kind])>
            static_cast<std::int8_t>(profile[unlocks+(kind+4)*8+4])) {
        error="custom performance upgrade is locked";return false;
    }
    if((levels[7]&~car->upgrades[7]) &&
        (car->modelIndex==0x29u || (!override && !(flags&(1u<<13))))) {
        error="custom Junkman upgrade is locked";return false;
    }
    // FEPlayerCarDB wide record +118 contains seven authored levels followed
    // by the existing Junkman mask. MyCars has no career cash transaction.
    for(unsigned i=0;i<200;++i) {
        const auto at=CarOffset+i*20;
        if(Word(profile,at)!=key)continue;
        const auto flags=Word(profile,at+12);const unsigned wide=profile[at+16];
        if(!(flags&4u)||!(flags&0xf0000u)||wide>=75||profile[CarOffset+0xfa0+wide*0x198+0x194]!=wide)break;
        auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
        for(unsigned n=0;n<8;++n)Store(next,CarOffset+0xfa0+wide*0x198+0x118+n*4,levels[n]);
        if(!Sign(next,error))return false;
        output=std::move(next);error.clear();return true;
    }
    error="custom performance requires an allocated custom car record";return false;
}
bool ApplyNativePursuitResult(std::span<const std::uint8_t> profile,unsigned recordKey,
        const ai::NativePursuitSnapshot& result,std::vector<std::uint8_t>& output,std::string& error) {
    constexpr std::size_t ProfileBytes=(48+0x825)*19+0x59f9;
    // UserProfile::WriteProfileFields writes one byte after FEPlayerCarDB,
    // then copies the complete native BD8-byte HighScoresDatabase image.
    constexpr auto history=CarOffset+0x8cc8+1;
    const bool busted=result.phase==ai::NativePursuitPhase::Busted;
    if(profile.size()!=ProfileBytes || !result.resultReady ||
       (!busted&&result.phase!=ai::NativePursuitPhase::Evaded)) {
        error="pursuit result requires a complete terminal career profile";return false;
    }
    if(!std::isfinite(result.duration)||result.duration<0||!std::isfinite(result.heat)) {
        error="invalid completed pursuit statistics";return false;
    }
    std::size_t career=0;
    for(unsigned i=0;i<200;++i){
        const auto record=CarOffset+i*20;
        if(Word(profile,record)!=recordKey)continue;
        const unsigned index=profile[record+0x11];
        if(index<=25){const auto row=CarOffset+0x8728+index*0x38;if(profile[row]!=0xff)career=row;}
        break;
    }
    if(!career){error="pursuit vehicle has no live saved career record";return false;}
    auto next=std::vector<std::uint8_t>(profile.begin(),profile.end());
    // The saved cell read by ReadVehicleHeat56F7B0 retains the live final heat.
    Store(next,career+0xc,std::bit_cast<unsigned>(result.heat));
    // 411345 -> 58FD00 -> 580170 writes the car key before ReadPerpBusted
    // (433890) refuses all history sums, bests and top rows for a bust.
    Store(next,history+0xbd4,recordKey);
    if(!busted){
        const int ticks=math::WithPrecision([&]<class Real>() {
            const auto scaled=math::RoundCalculation<Real>(math::Calculation(result.duration)*4000.f);
            return math::IntegerConversion::ToInt32(math::RoundCalculation<Real>(scaled+.5f));
        });
        const unsigned infractions=std::popcount(result.infractions);
        Store(next,history+0xb44,Word(next,history+0xb44)+unsigned(ticks));
        Store(next,history+0xb4c,Word(next,history+0xb4c)+result.copsDamaged);
        Store(next,history+0xb50,Word(next,history+0xb50)+result.copsDestroyed);
        Store(next,history+0xb54,Word(next,history+0xb54)+result.spikeStripsDodged);
        Store(next,history+0xb58,Word(next,history+0xb58)+result.roadblocksDodged);
        Store(next,history+0xbb8,Word(next,history+0xbb8)+result.trafficCarsHit);
        Store(next,history+0xbcc,Word(next,history+0xbcc)+result.propertyDamageTotal);
        Store(next,history+0xbd0,Word(next,history+0xbd0)+result.propertyDamageCount);
        Store(next,history+0xb60,Word(next,history+0xb60)+result.CostToState());
        const auto best=[&](unsigned at,int value){
            if(value>std::bit_cast<int>(Word(next,history+at))){Store(next,history+at,unsigned(value));Store(next,history+at-4,recordKey);}
        };
        best(0xb78,std::bit_cast<int>(result.copsDamaged));best(0xb80,std::bit_cast<int>(result.copsDestroyed));
        best(0xb88,std::bit_cast<int>(result.spikeStripsDodged));best(0xb90,std::bit_cast<int>(result.roadblocksDodged));
        best(0xba0,std::bit_cast<int>(result.CostToState()));
        best(0xb68,ticks);best(0xba8,int(infractions));best(0xbb0,std::bit_cast<int>(result.bounty));
        unsigned found=5;
        for(unsigned i=0;i<5;++i)if(std::bit_cast<int>(result.bounty)>
                std::bit_cast<int>(Word(next,history+0xa2c+i*0x38+0x10))){found=i;break;}
        if(found<5){
            for(unsigned i=4;i>found;--i)std::memmove(next.data()+history+0xa2c+i*0x38,next.data()+history+0xa2c+(i-1)*0x38,0x38);
            const auto row=history+0xa2c+found*0x38;
            std::fill_n(next.begin()+row,0x38,0);
            next[row]='M';next[row+1]='W';next[row+2]='-';
            for(unsigned i=0;i<11;++i)next[row+3+i]=std::uint8_t(math::RandomBelow(i&1?26:10)+(i&1?'A':'0'));
            next[row+0xb]=0; // GeneratePursuitID56E840's native terminator.
            Store(next,row+0xc,recordKey);Store(next,row+0x10,result.bounty);
            Store(next,row+0x1c,result.copsDamaged);Store(next,row+0x20,result.copsDestroyed);
            Store(next,row+0x24,result.spikeStripsDodged);Store(next,row+0x28,result.roadblocksDodged);
            Store(next,row+0x2c,result.CostToState());
            Store(next,row+0x14,unsigned(ticks));Store(next,row+0x30,infractions);
        }
    }
    // 56F7C0 expands the low mask byte into eight WORD counters for either
    // outcome; only an evasion contributes bounty and the evaded tally.
    for(unsigned bit=0;bit<8;++bit)if(result.infractions&(1u<<bit))StoreHalf(next,career+0x18+bit*2,Half(next,career+0x18+bit*2)+1);
    if(busted)StoreHalf(next,career+0x16,Half(next,career+0x16)+1);
    else {Store(next,career+0x10,Word(next,career+0x10)+result.bounty);StoreHalf(next,career+0x14,Half(next,career+0x14)+1);}
    if(!Sign(next,error))return false;
    output=std::move(next);error.clear();return true;
}
namespace {
bool WriteResult(const std::filesystem::path& source,const std::filesystem::path& destination,
        std::span<const std::uint8_t> profile,std::span<const std::uint8_t> expectedContainer,
        std::vector<std::uint8_t>* publishedContainer,std::string& error) {
    constexpr std::size_t ProfileBytes=(48+0x825)*19+0x59f9;
    constexpr std::size_t ProfileAt=sizeof(save::SaveFileHeader)+8;
    if(profile.size()!=ProfileBytes){error="invalid result profile size";return false;}
    const auto checksum=Word(profile,0x10+0x59f9);
    frontend::native::NativeProfileImage old;
    if(!old.Read(source,checksum,error))return false;
    std::error_code ec;
    const bool replacing=publishedContainer!=nullptr;
    if(!replacing && (std::filesystem::exists(destination,ec)||ec)){error="career result copy destination already exists or is inaccessible";return false;}
    std::ifstream input(source,std::ios::binary);
    std::vector<std::uint8_t> file(ProfileAt+ProfileBytes);
    if(!input.read(reinterpret_cast<char*>(file.data()),file.size())){error="cannot read source MC02 container";return false;}
    input.close();
    if(replacing && (expectedContainer.size()!=file.size() || !std::equal(file.begin(),file.end(),expectedContainer.begin()))) {
        error="saved profile changed on disk after it was loaded";return false;
    }
    std::copy(profile.begin(),profile.end(),file.begin()+ProfileAt);
    save::SaveFileHeader header;std::memcpy(&header,file.data(),sizeof header);
    header.secondChecksum=save::SaveFileChecksum(file.data()+ProfileAt,ProfileBytes);
    header.headerChecksum=save::SaveFileChecksum(&header,offsetof(save::SaveFileHeader,headerChecksum));
    std::memcpy(file.data(),&header,sizeof header);
    auto scratch=destination;scratch+=".pending";
    if(!std::filesystem::create_directory(scratch,ec)||ec){error="cannot reserve career result copy workspace";return false;}
    const auto temporary=scratch/"profile";
    const auto cleanup=[&] {std::error_code ignored;std::filesystem::remove(temporary,ignored);std::filesystem::remove(scratch,ignored);};
    {
        std::ofstream output(temporary,std::ios::binary|std::ios::trunc);
        output.write(reinterpret_cast<const char*>(file.data()),file.size());output.close();
        if(!output){cleanup();error="cannot write complete MC02 result copy";return false;}
    }
    frontend::native::NativeProfileImage verified;
    if(!verified.Read(temporary,checksum,error)) {cleanup();return false;}
    if(verified.bytes.size()!=profile.size() || !std::equal(verified.bytes.begin(),verified.bytes.end(),profile.begin())) {
        cleanup();error="verified MC02 copy differs from the completed profile";return false;
    }
    if(replacing) {
        // Recheck after writing and validating the sibling file. The source
        // witness is the loaded MC02 image, not the edited options buffer.
        std::ifstream current(source,std::ios::binary);
        std::vector<std::uint8_t> observed(expectedContainer.size());
        if(!current.read(reinterpret_cast<char*>(observed.data()),observed.size()) ||
           current.peek()!=std::char_traits<char>::eof() ||
           !std::equal(observed.begin(),observed.end(),expectedContainer.begin())) {
            cleanup();error="saved profile changed while the race result was being written";return false;
        }
        current.close();
#ifndef _WIN32
        if(::rename(temporary.c_str(),destination.c_str())!=0) {
#else
        if(!MoveFileExW(temporary.c_str(),destination.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)) {
#endif
            cleanup();error="cannot replace the saved profile with the verified race result";return false;
        }
        *publishedContainer=std::move(file);
        cleanup();error.clear();return true;
    }
#ifndef _WIN32
    // link is atomic and refuses an existing destination, including a file
    // created after the initial check. Source and destination share a folder.
    if(::link(temporary.c_str(),destination.c_str())!=0){cleanup();error="cannot publish MC02 result copy without replacing an existing file";return false;}
#else
    if(!MoveFileW(temporary.c_str(),destination.c_str())){cleanup();error="cannot publish MC02 result copy without replacing an existing file";return false;}
#endif
    cleanup();error.clear();return true;
}
}
bool WriteNativeCareerResultCopy(const std::filesystem::path& source,const std::filesystem::path& destination,
        std::span<const std::uint8_t> profile,std::string& error) {
    return WriteResult(source,destination,profile,{},nullptr,error);
}
bool CommitNativeCareerResult(const std::filesystem::path& source,
        std::span<const std::uint8_t> expectedContainer,std::span<const std::uint8_t> profile,
        std::vector<std::uint8_t>& publishedContainer,std::string& error) {
    return WriteResult(source,source,profile,expectedContainer,&publishedContainer,error);
}
}
